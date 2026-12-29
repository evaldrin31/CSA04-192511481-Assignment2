/* Q6: work vector after every step, the circular wait, and the choice of the victim.
   Vino Aldrin E, 192511481 */
#include <stdio.h>
#include <string.h>
#define P 5
#define R 3
static int alloc[P][R] = {{0, 1, 0}, {2, 0, 0}, {3, 0, 3}, {2, 1, 1}, {0, 0, 2}};
static int request[P][R] = {{0, 0, 0}, {2, 0, 2}, {0, 0, 0}, {1, 0, 0}, {0, 0, 2}};

static int detect(int show, int victim, int dead[P])
{
	int work[R] = {0, 0, 0}, fin[P] = {0}, found = 1, nd = 0;
	if (victim >= 0) { fin[victim] = 1; for (int r = 0; r < R; r++) work[r] += alloc[victim][r]; }
	if (show) printf("  start            work = (%d, %d, %d)\n", work[0], work[1], work[2]);
	while (found) {
		found = 0;
		for (int p = 0; p < P; p++) {
			if (fin[p]) continue;
			int can = 1;
			for (int r = 0; r < R; r++) if (request[p][r] > work[r]) can = 0;
			if (show) printf("  P%d asks (%d, %d, %d)  %-7s", p, request[p][0], request[p][1], request[p][2], can ? "yes" : "no");
			if (can) { for (int r = 0; r < R; r++) work[r] += alloc[p][r]; fin[p] = 1; found = 1; if (show) printf(" work = (%d, %d, %d)", work[0], work[1], work[2]); }
			if (show) printf("\n");
		}
	}
	for (int p = 0; p < P; p++) if (!fin[p]) dead[nd++] = p;
	return nd;
}
static int dead_[P], ndead, path[P], on[P];
static int cycle(int p, int depth, int start)
{
	path[depth] = p; on[p] = 1;
	for (int r = 0; r < R; r++) if (request[p][r])
		for (int i = 0; i < ndead; i++) {
			int q = dead_[i];
			if (!alloc[q][r]) continue;
			if (q == start && depth > 0) { for (int k = 0; k <= depth; k++) printf("P%d -> ", path[k]); printf("P%d\n", start); on[p] = 0; return 1; }
			if (!on[q] && depth < 1 && cycle(q, depth + 1, start)) { on[p] = 0; return 1; }
		}
	on[p] = 0;
	return 0;
}
int main(void)
{
	printf("state 1\n"); ndead = detect(1, -1, dead_); printf("  deadlocked: %d\n", ndead);
	request[2][2] = 1;
	printf("state 2 (P2 also asks for one unit of R2)\n"); ndead = detect(1, -1, dead_); printf("  deadlocked: %d (P1 P2 P3 P4)\n", ndead);
	printf("circular wait (Pi waits for a resource that Pj holds):\n");
	for (int i = 0; i < ndead; i++) { printf("  "); if (!cycle(dead_[i], 0, dead_[i])) printf("P%d: no cycle of two processes\n", dead_[i]); }
	printf("abort one process: units that are taken away, processes still deadlocked\n");
	for (int p = 1; p < P; p++) { int d[P], n = detect(0, p, d); printf("  abort P%d: %d units lost, %d still deadlocked\n", p, alloc[p][0] + alloc[p][1] + alloc[p][2], n); }
	return 0;
}
