# CSE325 Group 6 — Mobile Banking Transfer Engine

C11/POSIX multi-process IPC project for Linux/WSL2. Three executables: `bank_server`, `teller`, `auditor`.

## Build
```bash
make clean
make
```

## Demo
```bash
make run
# or choose a mode:
bash scripts/run_demo.sh ordered
```

## Modes
`nosync`, `global`, `naive`, `ordered`, `trylock`, `monitor`.

## Important implementation notes
- Shared account state is a POSIX named shared-memory object (`shm_open` + `mmap`).
- Account locks and the global lock are POSIX named semaphores.
- The monitor state and condition semaphores are process-shared and stored inside shared memory.
- The auditor locks all account semaphores in increasing order (or the global/monitor lock) to take a stable snapshot.
- `nosync` and `naive` are intentionally unsafe demonstration modes.

## Experiments
```bash
bash scripts/run_experiments.sh
```
The supplied harness produces the E1 CSV. Complete E2–E5 by extending the parameter loops according to Sections 4.1–4.5 of the assignment. Do not report fabricated results; repeat each configuration at least five times and report median and min–max.

## Cleanup
```bash
make clean
```

## Caveats to verify before submission
This is a reference implementation scaffold, not a substitute for your group's validation. In particular, test the monitor timeout race and the naive deadlock watchdog on your target Linux/WSL2 system, add complete E2–E5 automation, and review every line for your viva. The project brief requires every CHECK invariant to be implemented and demonstrated; add/verify those checks before final submission.
