# CURE Project: Unix Shell and System Performance

Individual project by Azaera Toussaint, COSC430 System Programming II.
Everything was run on CoCalc (Ubuntu Linux, Google Cloud VM), not VirtualBox.

## Phase 1: Shell
- `smallsh.c`, `smallsh.h`: a small Unix shell in C.
- Runs commands with fork/execvp, has cd, exit, and status, background jobs with &, and keeps running on Ctrl+C.
- Not implemented: jobs, bg, fg, kill, process groups.
- Build and run: `gcc smallsh.c -o smallsh` then `./smallsh`

## Phase 2: Benchmarks
- `bench_io.c`: file copy timing (read/write, fread/fwrite, mmap, sendfile).
- `bench_proc.c`: process creation timing (fork+exec, vfork+exec, posix_spawn).
- `analyze.py`: statistics and graphs.
- Run everything: `make run`

## Results
- `io_results.csv`, `proc_results.csv`: raw timing data.
- `io_summary.csv`, `proc_summary.csv`: mean, median, std dev, min, max.
- `io_plot.png`, `proc_plot.png`: graphs.
- `run.log`: output from the final run.
