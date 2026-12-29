/* Q3: shared counter of processed tiles, 1,000,000 increments per thread:
   without protection, with a mutex, with an atomic operation, with one counter per thread */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <time.h>
#include <stdatomic.h>
#include <pthread.h>
#define LOOPS 1000000
static volatile long plain;
static long locked, sum;
static atomic_long atom;
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static int mode;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static void *work(void *a)
{
	volatile long own = 0;
	for (int i = 0; i < LOOPS; i++)
		if (mode == 0) plain++;
		else if (mode == 1) { pthread_mutex_lock(&m); locked++; pthread_mutex_unlock(&m); }
		else if (mode == 2) atomic_fetch_add(&atom, 1);
		else own++;
	if (mode == 3) { pthread_mutex_lock(&m); sum += own; pthread_mutex_unlock(&m); }
	return a;
}
int main(void)
{
	const char *name[] = {"no protection", "mutex", "atomic_fetch_add", "own counter, added once"};
	for (int n = 2; n <= 8; n *= 2)
		for (mode = 0; mode < 4; mode++) {
			pthread_t t[8];
			plain = locked = sum = 0; atom = 0;
			double s = now();
			for (int i = 0; i < n; i++) pthread_create(&t[i], NULL, work, NULL);
			for (int i = 0; i < n; i++) pthread_join(t[i], NULL);
			long got = mode == 0 ? plain : mode == 1 ? locked : mode == 2 ? atomic_load(&atom) : sum, want = (long)n * LOOPS;
			printf("%d threads  %-24s %8ld of %8ld  lost %5.1f %%  %7.1f ms\n", n, name[mode], got, want, 100.0 * (want - got) / want, now() - s);
		}
	return 0;
}
