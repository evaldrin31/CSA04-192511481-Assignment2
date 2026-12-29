/* Q2 alternative concept: rate-monotonic (RM) and earliest deadline first (EDF).
   Task = execution time C and period T (deadline = end of the period), times in ms.
   Vino Aldrin E, 192511481 */
#include <stdio.h>
#include <math.h>
#define MAX 4
struct set { const char *name; int n, c[MAX], t[MAX]; const char *task[MAX]; };

static int simulate(const struct set *s, int edf, int misses[MAX])
{
	int left[MAX] = {0}, dl[MAX] = {0}, total = 0;
	for (int i = 0; i < s->n; i++) misses[i] = 0;
	for (int t = 0; t < 12000; t++) {
		for (int i = 0; i < s->n; i++) if (t % s->t[i] == 0) {
			if (left[i] > 0) { misses[i]++; total++; }        /* old job was not ready: it is dropped */
			left[i] = s->c[i]; dl[i] = t + s->t[i];
		}
		int p = -1;
		for (int i = 0; i < s->n; i++) if (left[i] && (p < 0 || (edf ? dl[i] < dl[p] : s->t[i] < s->t[p]))) p = i;
		if (p >= 0) left[p]--;
	}
	return total;
}
int main(void)
{
	struct set a[] = {
		{"A: light load", 3, {2, 6, 10}, {20, 40, 100}, {"music", "touch", "sync", ""}},
		{"B: between the two limits", 3, {8, 12, 20}, {20, 40, 80}, {"music", "touch", "sync", ""}},
		{"C: not harmonic", 3, {10, 12, 14}, {25, 35, 60}, {"music", "touch", "sync", ""}},
		{"D: overload", 3, {8, 14, 32}, {20, 30, 80}, {"music", "touch", "sync", ""}}};
	for (int k = 0; k < 4; k++) {
		double u = 0, rm = a[k].n * (pow(2, 1.0 / a[k].n) - 1);
		int m[MAX];
		for (int i = 0; i < a[k].n; i++) u += (double)a[k].c[i] / a[k].t[i];
		printf("%-26s U = %.3f  RM test U <= %.3f: %-7s EDF test U <= 1: %s\n", a[k].name, u, rm, u <= rm ? "passed" : "open", u <= 1 ? "passed" : "failed");
		for (int e = 0; e < 2; e++) {
			int s = simulate(&a[k], e, m);
			printf("   %-4s missed deadlines in 12 s: %4d  (", e ? "EDF" : "RM", s);
			for (int i = 0; i < a[k].n; i++) printf("%s %d%s", a[k].task[i], m[i], i < a[k].n - 1 ? ", " : ")\n");
		}
	}
	return 0;
}
