/* Q5 deployment decision: free places with one lock for the whole park, one lock per level
   and an atomic counter per level (atomic_fetch_add). 4 levels, 1, 4 and 16 threads, 300 ms each.
   Every operation: a car enters a level and leaves it again. Vino Aldrin E, 192511481 */
#define _GNU_SOURCE
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <stdatomic.h>
#include <pthread.h>
#define LEVELS 4
#define BAYS 100
static struct { _Alignas(64) pthread_mutex_t m; int places; } level[LEVELS];
static struct { _Alignas(64) atomic_int places; } at[LEVELS];
static pthread_mutex_t whole = PTHREAD_MUTEX_INITIALIZER;
static volatile int stop;
static int kind;
static atomic_long ops, refused;
static void log_car(volatile int *x) { for (int i = 0; i < 60; i++) (*x)++; }   /* gate record, about 50 ns */
static void *gate(void *a)
{
	unsigned seed = (unsigned)(long)a + 1; long n = 0, no = 0; volatile int x = 0;
	while (!stop) {
		int l = rand_r(&seed) % LEVELS;
		if (kind == 0) {
			pthread_mutex_lock(&whole); if (level[l].places > 0) { level[l].places--; log_car(&x); } pthread_mutex_unlock(&whole);
			pthread_mutex_lock(&whole); level[l].places++; pthread_mutex_unlock(&whole);
		} else if (kind == 1) {
			pthread_mutex_lock(&level[l].m); if (level[l].places > 0) { level[l].places--; log_car(&x); } pthread_mutex_unlock(&level[l].m);
			pthread_mutex_lock(&level[l].m); level[l].places++; pthread_mutex_unlock(&level[l].m);
		} else {
			if (atomic_fetch_add(&at[l].places, -1) <= 0) { atomic_fetch_add(&at[l].places, 1); no++; continue; }   /* full: give the place back */
			log_car(&x);
			atomic_fetch_add(&at[l].places, 1);
		}
		n++;
	}
	ops += n; refused += no;
	return NULL;
}
int main(void)
{
	const char *name[] = {"one lock for the whole park", "one lock per level", "atomic counter"};
	struct timespec t = {0, 300000000L};
	printf("million cars per second        1 thread   4 threads  16 threads   free places at the end\n");
	for (kind = 0; kind < 3; kind++) {
		printf("%-28s", name[kind]);
		for (int n = 1; n <= 16; n *= 4) {
			pthread_t h[16];
			for (int i = 0; i < LEVELS; i++) { pthread_mutex_init(&level[i].m, NULL); level[i].places = BAYS; at[i].places = BAYS; }
			stop = 0; ops = 0;
			for (long i = 0; i < n; i++) pthread_create(&h[i], NULL, gate, (void *)i);
			nanosleep(&t, NULL); stop = 1;
			for (int i = 0; i < n; i++) pthread_join(h[i], NULL);
			printf(" %11.2f", ops / 0.3 / 1e6);
		}
		int s = 0;
		for (int i = 0; i < LEVELS; i++) s += kind == 2 ? atomic_load(&at[i].places) : level[i].places;
		printf("   %d of %d\n", s, LEVELS * BAYS);
	}
	return 0;
}
