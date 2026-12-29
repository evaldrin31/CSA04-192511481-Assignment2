/* Q2: time for one scheduling decision (take the job with the least remaining time and put it
   back with a new value): scan of an array O(n) against a binary heap O(log n) */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e9 + t.tv_nsec; }
static void down(int *h, int n, int i)
{
	int v = h[i];
	for (int c; (c = 2 * i + 1) < n; i = c) {
		if (c + 1 < n && h[c + 1] < h[c]) c++;
		if (h[c] >= v) break;
		h[i] = h[c];
	}
	h[i] = v;
}
int main(void)
{
	printf("ready jobs  scan ns  heap ns  scan / heap\n");
	for (int n = 10; n <= 100000; n *= 10) {
		int *a = malloc(n * sizeof *a), *h = malloc(n * sizeof *h), r = n > 1000 ? 2000 : 200000;
		srand(1);
		for (int i = 0; i < n; i++) a[i] = h[i] = rand() % 1000000;
		for (int i = n / 2 - 1; i >= 0; i--) down(h, n, i);
		volatile long sink = 0;
		double t = now();
		for (int k = 0; k < r; k++) { int m = 0; for (int i = 1; i < n; i++) if (a[i] < a[m]) m = i; sink += a[m]; a[m] = (a[m] * 7 + k * 131 + 11) % 1000000; }
		double s = (now() - t) / r;
		t = now();
		for (int k = 0; k < r; k++) { sink += h[0]; h[0] = (h[0] * 7 + k * 131 + 11) % 1000000; down(h, n, 0); }
		double p = (now() - t) / r;
		printf("%10d %8.0f %8.0f %12.1f\n", n, s, p, s / p);
		free(a); free(h);
	}
	return 0;
}
