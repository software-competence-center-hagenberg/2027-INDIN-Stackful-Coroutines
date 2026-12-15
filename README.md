# Online Appendix: Toward Simpler Machine Control Programming with Stackful Coroutines

This repository is the online appendix for the paper "Toward Simpler Machine Control Programming with Stackful Coroutines." It contains:

* The full sourcecode of the proposed coroutine library
* The generated source code used for the complexity analysis
* Detailed material on used metrics, analysis and results of the complexity analysis

## Abstract

Cyclic machine control programs commonly express sequential processes as step-chain state machines, requiring explicit states and transitions to preserve progress across scans. Coroutines offer an alternative, allowing actions and waits to be expressed as sequential code that suspends and resumes.

This paper investigates when this representation reduces application-code complexity, using a lightweight stackful coroutine library in C. We compare paired implementations of 25 PLC benchmark cases across three LLM-generated code variants, checking behavioral agreement through functional and trace-matching tests.
Coroutines show statistically significant reductions in the custom cognitive-complexity metric across all three variants. Benefits are strongest for sequential tasks with ordered waits; reactive tasks show smaller benefits or increased complexity. These results support the task-dependent use of coroutines.

## Repository Structure

```text
.
├── A_coroutine_library      Source code of the coroutine library
├── 
├── 
├── 
├── 
└── 
```
