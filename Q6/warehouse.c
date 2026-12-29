/* Q6 B and F: 40 robots for 8 hours, simulated second by second, averages of 20 days.
   A job needs one aisle section, one lift place and one charging dock, in a random order.
   ./warehouse [sections] [lift places] [docks]
   Driving to the next place takes 5 to 15 s, the work itself 20 to 40 s. Then everything is released.
   Assumptions: a supervisor needs 10 minutes to notice and solve a deadlock; an aborted robot
   loses its work and is away for 60 s. Vino Aldrin E, 192511481 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define N 40
#define M 3
#define DAY 28800
enum { OSTRICH, ORDER, BANKER, DET_REQ, DET_MIN, DET_10 };
static int total[M];
static int hold[N][M], ord[N][M], step[N], until[N], waiting[N], begin[N], av[M];
static long jobs, dead, lost, stopped, runs, idle;
static int between(int a, int b) { return a + rand() % (b - a + 1); }
static void start(int i, int alg, int t)
{
	for (int k = 0; k < M; k++) ord[i][k] = k;
	if (alg != ORDER) for (int k = M - 1; k > 0; k--) { int j = rand() % (k + 1), x = ord[i][k]; ord[i][k] = ord[i][j]; ord[i][j] = x; }
	step[i] = 0; until[i] = t + between(5, 15); waiting[i] = 0; begin[i] = t;
}
static int safe(int banker, int left[N])       /* detection (request) or safety test (maximum - held) */
{
	int w[M], fin[N], found = 1, n = 0;
	memcpy(w, av, sizeof w);
	for (int i = 0; i < N; i++) fin[i] = !(hold[i][0] || hold[i][1] || hold[i][2]);
	while (found) {
		found = 0;
		for (int i = 0; i < N; i++) {
			if (fin[i]) continue;
			int can = 1;
			for (int r = 0; r < M; r++) { int need = banker ? 1 - hold[i][r] : (waiting[i] && ord[i][step[i]] == r); if (need > w[r]) can = 0; }
			if (can) { for (int r = 0; r < M; r++) w[r] += hold[i][r]; fin[i] = found = 1; }
		}
	}
	for (int i = 0; i < N; i++) { if (left) left[i] = !fin[i]; n += !fin[i]; }
	return n;
}
static void release(int i) { for (int r = 0; r < M; r++) { av[r] += hold[i][r]; hold[i][r] = 0; } }
static void day(int alg)
{
	int since = -1, left[N];
	memcpy(av, total, sizeof av); memset(hold, 0, sizeof hold);
	for (int i = 0; i < N; i++) start(i, alg, 0);
	for (int t = 0; t < DAY; t++) {
		int asked = 0, s0 = rand() % N;
		for (int k = 0; k < N; k++) {
			int i = (s0 + k) % N;
			if (!waiting[i] && until[i] > t) continue;
			if (step[i] == M) { release(i); jobs++; start(i, alg, t); continue; }
			int r = ord[i][step[i]], ok = av[r] > 0;
			if (!waiting[i]) asked = 1;
			if (ok && alg == BANKER) { av[r]--; hold[i][r]++; runs++; ok = !safe(1, NULL); av[r]++; hold[i][r]--; }
			if (ok) { av[r]--; hold[i][r] = 1; waiting[i] = 0; step[i]++; until[i] = t + (step[i] == M ? between(20, 40) : between(5, 15)); }
			else { waiting[i] = 1; for (int q = 0; q < M; q++) idle += hold[i][q]; }
		}
		if (alg == ORDER || alg == BANKER) continue;
		int n = safe(0, left);                    /* the simulation knows the truth in every second */
		if (n) { if (since < 0) { since = t; dead++; } stopped++; } else since = -1;
		int look = alg == OSTRICH ? (n && t - since >= 600) : alg == DET_REQ ? asked : t % (alg == DET_MIN ? 60 : 600) == 0;
		if (alg != OSTRICH && look) runs++;
		if (look) while (n) {
			int v = -1;
			for (int i = 0; i < N; i++) if (left[i] && (v < 0 || begin[i] > begin[v])) v = i;   /* victim: the youngest job */
			lost += t - begin[v]; release(v); start(v, alg, t + 60); begin[v] = t; n = safe(0, left);
		}
	}
}
int main(int argc, char **argv)
{
	for (int r = 0; r < M; r++) total[r] = argc > r + 1 ? atoi(argv[r + 1]) : (int[]){20, 14, 16}[r];
	int all = total[0] + total[1] + total[2];
	printf("%d robots, %d aisle sections, %d lift places, %d charging docks\n", N, total[0], total[1], total[2]);
	const char *name[] = {"ignore (supervisor)", "prevention: fixed order", "avoidance: Banker", "detection: every request", "detection: every minute", "detection: every 10 min"};
	printf("strategy                    pallets/h  deadlocks/day  robots blocked %%  lost work min/day  held while waiting %%  algorithm runs/day\n");
	for (int a = 0; a < 6; a++) {
		srand(192511481); jobs = dead = lost = stopped = runs = idle = 0;
		for (int d = 0; d < 20; d++) day(a);
		printf("%-26s %10.0f %14.1f %17.1f %18.0f %21.1f %19.0f\n", name[a], jobs / 160.0, dead / 20.0, 100.0 * stopped / (20.0 * DAY), lost / 60.0 / 20, 100.0 * idle / (20.0 * DAY * all), runs / 20.0);
	}
	return 0;
}
