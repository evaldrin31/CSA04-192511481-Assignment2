/* Q2: starvation and ageing. One photo back-up (burst 10, priority 9) competes with a
   touch or sync event (burst 2, priority 1) that arrives every 2 ms, for 600 ms.
   Ageing: every 20 ms of waiting the priority number becomes smaller by 1. */
#include <stdio.h>
#define MAX 400

static int run(int ageing, int *events)
{
	int arrival[MAX], left[MAX], prio[MAX], wait[MAX] = {0}, n = 1, backup = -1;
	arrival[0] = 0; left[0] = 10; prio[0] = 9;
	*events = 0;
	for (int t = 0; t < 600; t++) {
		if (t % 2 == 0) { arrival[n] = t; left[n] = 2; prio[n++] = 1; }
		int p = -1;
		for (int i = 0; i < n; i++) if (left[i] && (p < 0 || prio[i] < prio[p] || (prio[i] == prio[p] && arrival[i] < arrival[p]))) p = i;
		for (int i = 0; i < n; i++) if (left[i] && i != p) { wait[i]++; if (ageing && wait[i] % 20 == 0 && prio[i] > 0) prio[i]--; }
		if (!--left[p]) { if (p == 0) backup = t + 1; else (*events)++; }
	}
	return backup;
}
int main(void)
{
	int e, f = run(0, &e);
	printf("without ageing: events finished %d, photo back-up %s\n", e, f < 0 ? "NEVER finished in 600 ms (starvation)" : "finished");
	f = run(1, &e);
	printf("with ageing   : events finished %d, photo back-up finished at %d ms\n", e, f);
	return 0;
}
