# SPCorLib Limitations

## Implementation Approach

This library uses a **recursive stack-building technique** combined with `setjmp/longjmp` for context switching. During initialization, the library recursively calls a function to build N stack frames (where N is the pool capacity). Each frame reserves `stack_size` bytes via `alloca`, giving each coroutine its own per-frame stack budget without requiring platform-specific assembly or deprecated APIs.

On **MSVC Win64** (x64 and ARM64) the `setjmp`/`longjmp` primitive is replaced by Win32's `RtlCaptureContext`/`RtlRestoreContext` because MSVC's `longjmp` on those targets invokes `RtlUnwindEx`, which only walks the stack upward — incompatible with this library's design (which longjmps in both directions). The substitution is confined to a single ~30-line block at the top of `sp_coroutine.c`; the recursive-frame design is unchanged. All other targets (Linux, macOS, MSVC x86, mingw-w64) use standard `setjmp`/`longjmp` directly.

## How It Works

The key insight is that recursive function calls create persistent stack frames:

```c
void recursive_stack_builder(pool, depth) {
    if (setjmp(frame_contexts[depth]) == 0) {
        // First time: reserve this frame's stack region, then build deeper
        // frames. alloca AFTER setjmp so the saved SP sits above this frame's
        // region; the coroutine activated on this frame then grows down into
        // its own alloca region rather than the next frame's.
        char* stack_space = alloca(stack_size);
        if (depth < capacity - 1)
            recursive_stack_builder(pool, depth + 1);
        else
            execute_main_coroutine();
    } else {
        // Longjmp brought us back: execute assigned coroutine
        execute_coroutine_at_depth(depth);
    }
}
```

When a coroutine is activated, it is assigned to a free frame and the implementation jumps to that frame. The coroutine executes in that frame's stack space. When it yields, the implementation saves its context and jumps back to the caller. This describes the intended behavior on tested ABIs; the saved context's storage remaining allocated does not make re-entry into an ended C function invocation valid.

## Language-level correctness limitation

On targets using `setjmp`/`longjmp`, the first `sp_co_go()` saves the caller's context inside `sp_co_go()` and then jumps to an earlier frame context. That jump terminates the intervening `sp_co_go()` invocation in the ISO C execution model. When the worker yields or finishes, it jumps back to the context saved inside that terminated invocation. ISO C defines this use of `longjmp` as undefined behavior; the rule explicitly covers a function invocation terminated by an earlier `longjmp` to an enclosing call. The same issue recurs when a suspended worker is resumed after yielding. See [ISO C, 7.13.2.1](https://www.open-std.org/jtc1/sc22/wg14/www/docs/n3220.pdf) and `sp_co_go()` / `sp_co_yield()` in `sp_coroutine.c`.

The context buffer may still contain the saved registers, and the old stack bytes may still be present on a particular compiler and ABI. Successful tests on that configuration do not establish ISO C correctness or behavior on another configuration. Compiler optimization settings can change observed behavior but cannot remove the undefined behavior.

The MSVC Win64 branch uses `RtlCaptureContext`/`RtlRestoreContext` instead of `setjmp`/`longjmp`, so this specific ISO C rule does not directly assess that branch. Its context switching must be justified and tested against the Windows API and target ABI separately. `alloca`/`_alloca` is also not an ISO C99 facility. This implementation must not be described as a portable C99 coroutine implementation.

## Other limitations

### 1. Fixed Stack Size Per Coroutine, Best-Effort Overflow Detection

Each coroutine gets a fixed stack allocation determined at pool creation (between 16KB and 8MB). Stacks cannot grow dynamically.

All coroutine stacks share one contiguous process-stack region; each frame's `alloca` reserves `stack_size` bytes between consecutive frames' saved SPs. A magic sentinel is placed at the boundary between consecutive frames' regions; if a coroutine exceeds its `stack_size` budget by ~`stack_size` bytes, it corrupts the sentinel and `sp_co_go` returns `SP_CO_ERR_STACK_OVERFLOW` when the coroutine next yields or completes.

The detection threshold is approximate (within a small prologue overhead) and only catches overflow that *densely* writes across the SP range — normal function calls do, but code that allocates a large local array and writes to it sparsely can skip the sentinel. Once `SP_CO_ERR_STACK_OVERFLOW` is returned, the pool must be considered unusable and should be destroyed.

### 2. Maximum Coroutine Count Limited by Stack Depth

The recursive approach builds N stack frames where N is the pool capacity. Very large N (thousands of coroutines) could exhaust the process's stack space during initialization. Practical limits depend on the platform's stack size limits.

### 3. Pool is Single-Use

Once `sp_co_start()` returns, the recursive stack frames unwind and the `alloca()`-allocated memory is deallocated. The pool cannot be restarted or reused.

### 4. Hierarchical Execution Model

This is an asymmetric coroutine model by design. Each `sp_co_go()` call records the activating coroutine as the callee's caller, so the activation graph forms a tree rooted at the main coroutine:

- ✅ Main scheduler coroutine can call `sp_co_go()` to activate workers
- ✅ Workers can yield back to their caller
- ✅ Workers can call `sp_co_go()` to activate other coroutines, extending the tree (A → B → C)
- ❌ Main coroutine cannot yield (it has no caller)
- ❌ Re-activating a suspended coroutine from a different caller is rejected with `SP_CO_ERR_BAD_RESUMER`. Only the original caller may resume a SUSPENDED coroutine.

If you need symmetric coroutines (where any coroutine can transfer control to any other without tree constraints), a different library design is required.

### 5. Frame Reuse

When a coroutine completes, its frame becomes available for reuse. However, you cannot have more **simultaneously active** coroutines than the pool capacity. Dead coroutines free their frames automatically.

### 6. No Dynamic Growth

Both stack sizes and pool capacity are fixed at pool creation time and cannot be changed or grown dynamically.

### 7. Single-Threaded

The library is not thread-safe. A pool, and all coroutines in it, must be created and used from a single thread. Multiple threads may each run their own independent pool.

### 8. SEH / C++ EH Does Not Unwind Across Coroutine Boundaries

The library's context-switch primitive does not invoke stack unwinding. This is true on every supported platform:

- **MSVC Win64** uses `RtlCaptureContext`/`RtlRestoreContext`, which are pure register save/restore.
- **MSVC x86, mingw-w64, Linux, macOS** use `setjmp`/`longjmp` implementations that do not walk DWARF or chain-based unwind data for ordinary C code.

Consequences:

- `__try`/`__except`/`__finally` blocks and C++ destructors that span a `sp_co_yield` or `sp_co_go` boundary will **not** run when control transfers between coroutines. Cleanup that relies on unwinding (RAII, `__finally`) must complete within a single coroutine activation.
- Throwing a C++ exception or raising an SEH exception from inside a coroutine is undefined behavior unless caught before the coroutine yields or returns.
- Plain C avoids C++ destructor and SEH cleanup concerns, but remains subject to the context validity limitation above.

Note for MSVC users: from VS 2015 onward, MSVC's standard `longjmp` on x64/ARM64 *does* invoke `RtlUnwindEx`, so this library substitutes `RtlRestoreContext` (see Implementation Approach). This is a separate platform-specific switching path, not evidence that behavior is consistent across all toolchains.

## Intended behavior exercised by tests

- **Multiple yields and resumes** - Tests exercise repeated suspension and resumption.
- **Round-robin scheduling** - Tests exercise cooperative scheduling of multiple coroutines.
- **Platform-dependent** - The source has no assembly, but uses nonstandard stack allocation and context switching that is not defined by ISO C for the `setjmp`/`longjmp` path. Document compiler, architecture, operating system, build flags, and test results for each claimed configuration.
- **Per-coroutine stack budgets** - Recursive frames reserve a `stack_size`-byte region per slot on the process stack.
- **Best-effort overflow detection** - Sentinels can detect some overflows (see limitation #1).

## Recommended Usage Pattern

```c
void worker(void* arg) {
    for (int i = 0; i < 10; i++) {
        // do work
        sp_co_yield(pool);  // yield back to main
    }
}

void main_scheduler(void* arg) {
    // Create workers
    sp_co_handle_t w1 = sp_co_add(pool, worker, data1);
    sp_co_handle_t w2 = sp_co_add(pool, worker, data2);
    
    // Run workers in round-robin
    for (int round = 0; round < 10; round++) {
        sp_co_go(pool, w1);  // w1 executes, yields back
        sp_co_go(pool, w2);  // w2 executes, yields back
    }
}

// Start the scheduler
sp_co_start(pool, scheduler_co);
```

This is the intended usage pattern. Its behavior depends on the platform-specific context-switching assumptions described above.
