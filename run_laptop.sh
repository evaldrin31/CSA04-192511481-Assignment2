#!/bin/bash
# Assignment 2, all programs on my laptop (WSL 2). Compiles and runs every program,
# saves the output in output_laptop.txt of every folder and a picture of every page.
# Vino Aldrin E, 192511481
SRC=$(cd "$(dirname "$0")" && pwd); W=~/CSA04-192511481-Assignment2; mkdir -p $W "$SRC/screenshots"; cp -r "$SRC"/Q? $W/
CC="gcc -std=gnu11 -Wall -Wextra -O2 -pthread"
page() { clear; printf '\e[1;36mCSA0402 Operating Systems, Assignment 2, %s   Vino Aldrin E, 192511481\e[0m\n' "$1"; }
run() { printf '\e[1;32m%s@%s\e[0m:\e[1;34m%s\e[0m$ %s\n' "$USER" "$HOSTNAME" "${PWD/#$HOME/\~}" "$*"; echo "\$ $*" >> output_laptop.txt; eval "$*" 2>&1 | tee -a output_laptop.txt; }
snap() { sleep 0.4; powershell.exe -NoProfile -ExecutionPolicy Bypass -File "$(wslpath -w "$SRC/snap.ps1")" "$1" >> "$SRC/log.txt" 2>&1; }
q() { cd $W/$1; { echo "$(. /etc/os-release; echo $PRETTY_NAME), Linux $(uname -r), $(gcc --version | head -1), $(nproc) processors, $(TZ=Asia/Kolkata date '+%d-%m-%Y %H:%M')"; } > output_laptop.txt; }
build() { for f in "$@"; do echo "$CC -o $f $f.c -lm -lrt" >> output_laptop.txt; $CC -o $f $f.c -lm -lrt || echo "$f: ERROR"; done; }
echo started > "$SRC/log.txt"
T=${*:-1 2 3 4 5 6}
for t in $T; do case $t in
1) q Q1; build fork50 limit switch_cost dispatch
   page "Q1: processes and zombies"; run bash observe.sh 30 60; snap q1a
   page "Q1: limits, cost of a switch, five ways to handle 5,000 requests"; run ulimit -u; run ./limit; run ./switch_cost
   for m in process thread pool event eventpool; do run ./dispatch $m 5000 64; done; run ./dispatch crash; run ./dispatch slow; snap q1b;;
2) q Q2; build srtf srtf_phone schedule ageing realtime decision classwork
   page "Q2: the problems of the class"; run ./classwork; snap classwork
   page "Q2: SRTF, completed program"; run ./srtf; run ./srtf_phone; run ./schedule quantum; run ./ageing; run ./decision; snap q2a
   page "Q2: all algorithms for the phone jobs"; run "./schedule | head -32"; snap q2b
   page "Q2: all algorithms for the phone jobs"; run "./schedule | tail -34"; snap q2c
   page "Q2: rate-monotonic and EDF"; run ./realtime; snap q2d;;
3) q Q3; build sum counter tiles shared create; gcc -std=c11 -Wall -Wextra -O0 -pthread -o sum_race sum_race.c; gcc -std=c11 -Wall -Wextra -O2 -pthread -o sum_race_O2 sum_race.c
   page "Q3: sum with four threads, completed program"; run ./sum; run ./sum_race; run "./sum_race_O2 | tail -1"; run ./counter; run ./create; run "./shared | cut -c1-150"; snap q3a
   page "Q3: 256 radar tiles"; run nproc; run ./tiles; run ./tiles fork; snap q3b;;
4) q Q4; build orders orders_noclose pipeline sigpipe mq_demo transfer
   page "Q4: pipes, shared memory and message queue"; run ./orders; run "timeout 5 ./orders_noclose; echo exit code \$?   \# 124 = still waiting after 5 s"
   for m in pipe shm mq shm-nosync; do run ./pipeline $m; done; run ./sigpipe; run ./mq_demo; run ./transfer; snap q4a;;
5) q Q5; build carpark carpark_test peterson spin board philosophers monitor locks
   page "Q5: car park with a semaphore"; run ./carpark; run "for i in \$(seq 100); do ./carpark; done | sort | uniq -c"
   run ./carpark_test 8 3 20 full; run ./carpark_test 40 3 20 full; run ./carpark_test 8 3 100 nosem; run ./carpark_test 40 3 20 nosem; run ./carpark_test 8 3 20 nomutex
   run ./peterson; run ./spin; run ./board; run ./philosophers bad; run ./philosophers good; snap q5a
   page "Q5: monitor, and one lock, four locks or an atomic counter"; run ./monitor; run ./locks; snap q5b;;
6) q Q6; build detect trace detect_time ordering warehouse
   page "Q6: deadlock detection"; run ./detect; run ./trace; snap q6a
   page "Q6: time of the detection, ordering and the warehouse"; run ./detect_time; run ./ordering free; run ./ordering ordered; run ./warehouse; run ./warehouse 26 20 24; snap q6b;;
esac; mkdir -p "$SRC/outputs"; cp output_laptop.txt "$SRC/outputs/Q$t.txt"; done
clear; echo "Finished. The pictures are in the folder screenshots."; echo finished >> "$SRC/log.txt"
