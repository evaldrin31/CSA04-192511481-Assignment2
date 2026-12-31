# CSA0402 Operating Systems - Assignment 2 (CO2)

**Vino Aldrin E, Reg. No. 192511481**, B.Tech CSE, SIMATS School of Engineering, Chennai. Slot D, faculty Vasavi J.

Processes, scheduling, threads, IPC, synchronisation and deadlocks.

| | |
|---|---|
| Computer | Acer Aspire 7, Intel Core 5 210H, 12 logical processors |
| Linux | Ubuntu 26.04 LTS on WSL 2, kernel 6.18 |
| Compiler | gcc 15.2.0 |
| Command | `gcc -std=gnu11 -Wall -Wextra -O2 -pthread -o NAME NAME.c -lm -lrt` |

## Tasks and results

| Folder | Task | Completed program | Result |
|---|---|---|---|
| Q1 | Processes, zombies, cost of 5,000 requests | - | a pool of workers with one event loop each: 5,000 requests in 154 ms, 1.3 KB per request |
| Q2 | CPU scheduling | `srtf.c` (TODO 1) | SRTF waits 5.8 ms, FCFS 11.0 ms. I recommend a multilevel feedback queue with ageing |
| Q3 | Threads | `sum.c` | speed-up 7.6 with 8 and 10.7 with 16 threads on 12 processors |
| Q4 | Pipes, shared memory, message queue | `orders.c` (TODO 1 and 2) | 100 MB: pipe 36 ms, shared memory 4.6 ms |
| Q5 | Car park with a semaphore | `carpark.c` (TODO 1) | the limit was respected in 100 of 100 runs |
| Q6 | Deadlock detection | `detect.c` (TODO 1) | state 1: no deadlock, state 2: P1 P2 P3 P4 |

`Q2/classwork.c` solves the four scheduling problems of the class (FCFS, SJF, SRTF). The results are the same as in my notes.

## How to run

    bash run_laptop.sh        # compiles and runs all tasks
    bash run_laptop.sh 5      # only Q5

One program, for example:

    cd Q5
    gcc -std=gnu11 -Wall -Wextra -O2 -pthread -o carpark carpark.c && ./carpark

The outputs of my laptop are in `output_laptop.txt` and in the folder `screenshots` of every task. The report is in `report`.
The times change a little in every run.
