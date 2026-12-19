# CampusCompute - OS Level-3 Mini-Project

**Course:** Operating Systems (UE25CS242A)  
**Language:** C  
**Target environment:** Linux / Ubuntu / WSL Ubuntu

CampusCompute is a command-line demonstration of the eight functional requirements in the project specification: job management, CPU scheduling, a concurrent producer-consumer logger, POSIX shared-memory IPC, Banker's safety algorithm, worker-process failure detection, process resource limits, and a command-line interface.

## Prerequisites

- GCC with C11 support
- GNU Make
- Linux, Ubuntu, or WSL Ubuntu
- POSIX threads, shared memory, and named semaphores (provided by standard Ubuntu environments)

## Build

From the project directory:

```bash
make clean
make
```

The build creates `./campuscompute`.

## Run

```bash
./campuscompute
```

Type a menu command and press Enter. Type `h` at the main prompt to display the command reference, or `0` to exit.

## Main menu

| Command | Feature | Requirement |
|---|---|---|
| `1` | CPU scheduler submenu | FR1, FR2 |
| `2` | Concurrent producer-consumer logger | FR3 |
| `3` | POSIX shared-memory IPC | FR4 |
| `4` | Banker's algorithm safe/unsafe tests | FR5 |
| `5` | Worker process lifecycle and simulated failure | FR6 |
| `6` | `RLIMIT_NOFILE` resource-limit demonstration | FR7 |
| `7` | Integrated demonstration | FR1-FR7 |
| `h` | Help | FR8 |
| `0` | Exit | - |

## Scheduler input

Choose `1` at the main menu, then choose `1` in the scheduler submenu. Enter the number of jobs, followed by one line per job in this format:

```text
arrival_time cpu_burst priority
```

Example:

```text
4
0 5 2
1 3 1
2 8 3
4 2 2
```

Arrival time must be non-negative, CPU burst must be positive, and priority must be non-negative. Lower numeric priority means higher priority. FCFS ties are resolved by lower job ID. Priority scheduling ties are resolved by lower job ID. Round Robin uses the configured positive time quantum; jobs arriving during a time slice are enqueued before the preempted job is re-enqueued.

## Log file

The logger appends producer messages to `campuscompute.log` in the current directory:

```bash
cat campuscompute.log
```

## Cleanup

```bash
make clean
```

The program closes and joins threads, waits for child processes, removes only temporary files it created, and unlinks the shared-memory/semaphore objects that it successfully created. The IPC demo uses exclusive creation and will not unlink pre-existing objects belonging to another process.

## Screenshot and submission evidence

Follow the screenshot checklist in the supplied project specification. Before capturing screenshots, configure your terminal prompt with your **own complete SRN** (do not use the example SRN):

```bash
export SRN='YOUR_ACTUAL_FULL_SRN'
export PS1='[$SRN] \w\$ '
```

Capture genuine terminal screenshots yourself. Number them S01 onward and place one short explanatory sentence under each screenshot. Combine the screenshots and explanations into the single SRN-named PDF required by the specification. Do not fabricate or edit terminal output, and do not include a separate project report if the specification prohibits it.

## Files

- `main.c` - main menu and integrated run
- `scheduler.c`, `scheduler.h` - job management and scheduling algorithms
- `logger.c`, `logger.h` - bounded producer-consumer logger
- `ipc.c`, `ipc.h` - POSIX shared memory and named semaphore demonstration
- `banker.c`, `banker.h` - Banker's safety algorithm
- `worker.c`, `worker.h` - worker processes and resource-limit demonstration
- `Makefile` - build and clean rules
