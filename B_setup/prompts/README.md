# DG-G and DG-Q generation inputs

Each directory below contains the prompt and every attachment listed in its Attachments table, with the original relative paths preserved:

| Variant | Generation package | Packaged implementation |
|---------|--------------------|-------------------------|
| DG-G | [reproduction_packages/DG-G/](reproduction_packages/DG-G/) | [DG-G](../../C_implementations/DG-G/) |
| DG-Q | [reproduction_packages/DG-Q/](reproduction_packages/DG-Q/) | [DG-Q](../../C_implementations/DG-Q/) |

For a fresh generation session, use `prompt.txt` from the chosen package and attach the following files from that same directory:

- `Case_Requirements.md`
- `CODE_STYLE.md`
- `docs/template/Blinker.md`
- `CMakeLists.txt`
- `examples/CMakeLists.txt`
- `CMakePresets.json`
- the entire `third_party/sp_coroutine/` directory, including its license
- `tests/test_common.h`, `tests/test_common.c`, and `tests/test_runner.c`
- `scripts/metrics.py`

Use one variant's package at a time; the two prompts currently match, but some attachments differ between the projects.
The source benchmark dataset and prompting experiments are documented in [`21_Prompt_25_case_experiments.docx`](../benchmark_specifications/21_Prompt_25_case_experiments.docx).

These packages contain the retained generation inputs. No separate immutable archive of the original session attachments is asserted here.

## Supplementary style examples

Both packages also include these files under `docs/template/`:

- `conveyor_coroutine.lua` and `conveyor_statemachine.lua`: Lua conveyor examples.
- `SequenceCtrl_CR.c` and `SequenceCtrl_SM.c`: generic C control-flow examples.

These supplement the attachments explicitly listed in the retained prompts; the prompt text is unchanged. The examples are retained with the packaged IG-Q and DG-Q implementations. They are also supplied with the DG-G input package for reference; this does not assert they were attached in its original generation session.

The SequenceCtrl files are abstract teaching examples of the essential constructs. They use an invented three-phase request/acknowledgment process; machine-specific code, signals, logs, APIs, and metadata are omitted. Reconstruct their structs from field usage and adapt the runtime using the C comments and the generation prompt. These examples are not verbatim historical attachments.

The common library, case implementations, and case tests are generation outputs, as specified by the prompts; they are not input attachments. The completed projects are in `../../C_implementations/DG-G/` and `../../C_implementations/DG-Q/`. These input packages are therefore not expected to build before generation. The retained build files may also reference files added during development (for example DG-G's `tests/case01_main.c`).

Runtime and memory-overhead measurement requirements have been removed from the packaged prompts and test runners. The remaining prompt text retains its conflicting references to `cr_pool_reset.{c,h}` and scheduler/scan behavior. Those references are not missing attachments: the prompts describe that code as generated. Reproducing an LLM session does not guarantee identical generated code.

Generation requires a C11 toolchain and CMake; the presets name Visual Studio 2022 and MinGW. The metrics script uses Python, `scc`, and Lizard; see `../../E_metrics/tool_versions.md` for the recorded measurement environment.

Use the packaged inputs directly. The appendix collector and builder are maintainer tools; they are not required to use the generation packages.
