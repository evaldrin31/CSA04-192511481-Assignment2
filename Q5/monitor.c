/* Q5 alternative concept: the car-park limit with a monitor (mutex + condition variable) instead of a
   counting semaphore. Time per entry with 1, 4 and 16 threads, wake-ups and wake-ups without a free bay.
   Vino Aldrin E, 192511481 */
#define _GNU_SOURCE
#include <stdio.h>
#include <time.h>
#include <pthread.h>
#include <semaphore.h>
#define BAYS 3
#define TOTAL 160000
static struct { pthread_mutex_t m; pthread_cond_t free_bay; int inside, peak; long wakes, useless; } park = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER, 0, 0, 0, 0};
static sem_t bays;
static int kind, n;
static void enter_park(void)
{
	pthread_mutex_lock(&park.m);
	while (park.inside == BAYS) {              /* while, not if: check again after every wake-up */
		pthread_cond_wait(&park.free_bay, &park.m);
		park.wakes++;
		if (park.inside == BAYS) park.useless++;
	}
	if (++park.inside > park.peak) park.peak = park.inside;
	pthread_mutex_unlock(&park.m);
}
static void leave_park(void)
{
	pthread_mutex_lock(&park.m);
	park.inside--;
	if (kind == 1) pthread_cond_signal(&park.free_bay); else pthread_cond_broadcast(&park.free_bay);
	pthread_mutex_unlock(&park.m);
}
static void *car(void *a)
{
	volatile int x = 0;
	for (int i = 0; i < TOTAL / n; i++) {
		if (kind == 0) sem_wait(&bays); else enter_park();
		for (int k = 0; k < 100; k++) x++;
		if (kind == 0) sem_post(&bays); else leave_park();
	}
	return a;
}
int main(void)
{
	const char *name[] = {"semaphore", "monitor, signal", "monitor, broadcast"};
	printf("method              threads  ns per entry  largest inside   wake-ups  without a free bay\n");
	for (kind = 0; kind < 3; kind++)
		for (n = 1; n <= 16; n *= 4) {
			pthread_t t[16]; struct timespec a, b;
			sem_init(&bays, 0, BAYS); park.inside = park.peak = 0; park.wakes = park.useless = 0;
			clock_gettime(CLOCK_MONOTONIC, &a);
			for (int i = 0; i < n; i++) pthread_create(&t[i], NULL, car, NULL);
			for (int i = 0; i < n; i++) pthread_join(t[i], NULL);
			clock_gettime(CLOCK_MONOTONIC, &b);
			double ns = ((b.tv_sec - a.tv_sec) * 1e9 + b.tv_nsec - a.tv_nsec) / TOTAL;
			if (kind) printf("%-19s %7d %13.0f %15d %10ld %19ld\n", name[kind], n, ns, park.peak, park.wakes, park.useless);
			else printf("%-19s %7d %13.0f %15s %10s %19s\n", name[kind], n, ns, "-", "-", "-");
		}
	return 0;
}
