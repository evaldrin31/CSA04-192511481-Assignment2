#!/bin/bash
# Q1: watch the 50 children with ps and /proc, then the zombies
S=${1:-30}; W=${2:-60}
echo "== 1. children alive (each sleeps $S s), parent waits"
./fork50 $S > out1.txt & P=$!; sleep 1
ps -o pid,ppid,stat,cmd --ppid $P | head -5; echo "... $(ps -o pid= --ppid $P | wc -l) children"
C=$(ps -o pid= --ppid $P | head -1 | tr -d ' ')
echo "/proc/$C/status:"; grep -E '^(Name|State|PPid|VmSize|VmRSS|Threads|voluntary)' /proc/$C/status
wait $P; cat out1.txt
echo; echo "== 2. parent does not call wait() for $W s"
./fork50 2 $W > out2.txt & P=$!; sleep 4
ps -o pid,ppid,stat,cmd --ppid $P | head -5; echo "zombies: $(ps -o stat= --ppid $P | grep -c Z) of 50"
C=$(ps -o pid= --ppid $P | head -1 | tr -d ' ')
echo "/proc/$C/status:"; grep -E '^(Name|State|PPid|VmSize|VmRSS)' /proc/$C/status; echo "(no VmSize and VmRSS: the memory is already free)"
wait $P; cat out2.txt; echo "zombies now: $(ps -o stat= --ppid $P 2>/dev/null | grep -c Z)"
rm -f out1.txt out2.txt
