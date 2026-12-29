/* Q6 E: time of the detection algorithm for n processes and m = 5 resource types,
   random matrices and the worst case, and the cost of the check for ordered requests.
   Vino Aldrin E, 192511481 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define M 5
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e6 + t.tv_nsec / 1e3; }
static int *al, *rq, *fin;
static long steps;
static int detect(int n, const int *av)
{
	int w[M], found = 1, passes = 0;
	memcpy(w, av, sizeof w);
	memset(fin, 0, n * sizeof *fin);
	while (found) {
		found = 0; passes++;
		for (int p = 0; p < n; p++) {
			if (fin[p]) continue;
			int can = 1;
			for (int r = 0; r < M; r++) { steps++; if (rq[p * M + r] > w[r]) can = 0; }
			if (!can) continue;
			for (int r = 0; r < M; r++) w[r] += al[p * M + r];
			fin[p] = 1; found = 1;
		}
	}
	return passes;
}
static int cmp(const void *a, const void *b) { double d = *(double *)a - *(double *)b; return d < 0 ? -1 : d > 0; }
int main(void)
{
	int max = 10000;
	al = malloc(max * M * sizeof *al); rq = malloc(max * M * sizeof *rq); fin = malloc(max * sizeof *fin);
	srand(481);
	printf("      n   random us  passes   comparisons |  worst us  passes   comparisons  factor\n");
	double before = 0;
	for (int n = 10; n <= 1000; n *= 10) {
		int av[M]; double t[31]; int ps = 0; long st = 0;
		for (int k = 0; k < 31; k++) {
			for (int i = 0; i < n * M; i++) { al[i] = rand() % 4; rq[i] = rand() % (n / 2 + 4); }
			for (int r = 0; r < M; r++) av[r] = n / 4 + 3;
			steps = 0; double s = now(); ps = detect(n, av); t[k] = now() - s; st = steps;
		}
		qsort(t, 31, sizeof *t, cmp);
		double med = t[15];
		int rep = n < 1000 ? 31 : 11;
		for (int p = 0; p < n; p++) for (int r = 0; r < M; r++) { al[p * M + r] = 1; rq[p * M + r] = n - p; }   /* only the last one can finish, then the one before */
		for (int r = 0; r < M; r++) av[r] = 1;
		int wp = 0;
		for (int k = 0; k < rep; k++) { steps = 0; double s = now(); wp = detect(n, av); t[k] = now() - s; }
		qsort(t, rep, sizeof *t, cmp);
		printf("%7d %11.2f %7d %13ld | %9.1f %7d %13ld", n, med, ps, st, t[rep / 2], wp, steps);
		if (before > 0) printf(" %7.0f", t[rep / 2] / before);
		printf("\n");
		before = t[rep / 2];
	}
	volatile int highest = 2, ok = 0;
	double s = now();
	for (int i = 0; i < 100000000; i++) if (i % 5 > highest) ok++;
	printf("ordered requests: one check \"number > highest number held\" takes %.2f ns\n", (now() - s) * 1000 / 1e8);
	return 0;
}
