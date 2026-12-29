/* Q2: the five phone jobs under FCFS, SJF, SRTF, preemptive priority, Round Robin
   and a multilevel feedback queue: Gantt chart, waiting, turnaround and response time.
   ./schedule          all algorithms
   ./schedule quantum  Round Robin with quantum 1, 2, 4 and 10
   Vino Aldrin E, 192511481 */
#include <stdio.h>
#include <string.h>
#define N 5
enum { FCFS, SJF, SRTF, PRIO, RR, MLFQ };
static const char *label[] = {"FCFS", "SJF (non-preemptive)", "SRTF", "Preemptive priority", "Round Robin", "Multilevel feedback queue"};
static const int arrival[N] = {0, 1, 2, 3, 4}, burst[N] = {10, 3, 7, 2, 5}, prio[N] = {3, 1, 4, 2, 5};
static const int slice[3] = {3, 6, 1000};        /* MLFQ: quantum of the three levels */

static double run(int alg, int q, int show, int *sw)
{
	int left[N], first[N], finish[N], level[N] = {0}, in[N] = {0};
	int queue[1000], head = 0, tail = 0, t = 0, done = 0, cur = -1, used = 0, last = -1, start = 0, seg = 0;
	memcpy(left, burst, sizeof left);
	for (int i = 0; i < N; i++) first[i] = -1;
	if (show) printf("%s%s\n  ", label[alg], alg == RR ? (q == 4 ? " (quantum 4)" : "") : "");
	while (done < N) {
		for (int i = 0; i < N; i++) if (arrival[i] == t && !in[i]) { queue[tail++] = i; in[i] = 1; }
		int p = -1;
		if (alg == RR) {
			if (cur >= 0 && (left[cur] == 0 || used == q)) { if (left[cur]) queue[tail++] = cur; cur = -1; }
			if (cur < 0 && head < tail) { cur = queue[head++]; used = 0; }
			p = cur;
		} else if (alg == MLFQ) {
			if (cur >= 0 && left[cur] && used == slice[level[cur]]) { if (level[cur] < 2) level[cur]++; queue[tail++] = cur; cur = -1; }
			if (cur >= 0 && left[cur] == 0) cur = -1;
			int b = -1;
			for (int i = head; i < tail; i++) if (queue[i] >= 0 && (b < 0 || level[queue[i]] < level[queue[b]])) b = i;
			if (b >= 0 && (cur < 0 || level[queue[b]] < level[cur])) { int n = queue[b]; queue[b] = -1; if (cur >= 0) queue[tail++] = cur; cur = n; used = 0; }
			p = cur;
		} else {
			if ((alg == FCFS || alg == SJF) && cur >= 0 && left[cur]) p = cur;
			else for (int i = 0; i < N; i++) {
				if (!in[i] || !left[i]) continue;
				if (p < 0 || (alg == SJF && burst[i] < burst[p]) || (alg == SRTF && left[i] < left[p]) || (alg == PRIO && prio[i] < prio[p])) p = i;
			}
			cur = p;
		}
		if (p < 0) { t++; continue; }
		if (p != last) {
			if (last >= 0 && show) printf("P%d(%d-%d) ", last + 1, start, t);
			last = p; start = t; seg++;
		}
		if (first[p] < 0) first[p] = t;
		left[p]--; t++; used++;
		if (!left[p]) { finish[p] = t; done++; }
	}
	double w = 0, ta = 0, r = 0;
	if (show) printf("P%d(%d-%d)\n  job  waiting  turnaround  response\n", last + 1, start, t);
	for (int i = 0; i < N; i++) {
		int tat = finish[i] - arrival[i], wt = tat - burst[i], rs = first[i] - arrival[i];
		w += wt; ta += tat; r += rs;
		if (show) printf("  P%d   %7d  %10d  %8d\n", i + 1, wt, tat, rs);
	}
	*sw = seg - 1;
	if (show) printf("  average %.1f       %5.1f     %5.1f   context switches %d\n\n", w / N, ta / N, r / N, *sw);
	else printf("%7d %15.1f %12.1f %10.1f %10d %9d ms %13.1f %%\n", q, w / N, ta / N, r / N, *sw, first[1] - arrival[1], 100.0 * *sw * 0.1 / (27 + *sw * 0.1));
	return w / N;
}
int main(int argc, char **argv)
{
	int sw;
	if (argc > 1 && !strcmp(argv[1], "quantum")) {
		int q[] = {1, 2, 4, 10};
		printf("quantum  avg waiting  avg turnaround  avg response  switches  P2 responds  switching cost*\n");
		for (int i = 0; i < 4; i++) run(RR, q[i], 0, &sw);
		printf("* share of the time if one switch costs 0.1 ms\n");
		return 0;
	}
	for (int a = FCFS; a <= MLFQ; a++) run(a, 4, 1, &sw);
	return 0;
}
