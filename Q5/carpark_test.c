/* Q5: test of the car park. ./carpark_test cars bays runs full|nosem|nomutex
   Vino Aldrin E, 192511481 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sched.h>
#include <pthread.h>
#include <semaphore.h>
static sem_t slots;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_barrier_t gate;
static volatile int inside, peak, served;
static int use_sem = 1, use_mutex = 1;
static void enter(void) { if (use_mutex) pthread_mutex_lock(&lock); }
static void leave(void) { if (use_mutex) pthread_mutex_unlock(&lock); }
static void *car(void *arg)
{
	struct timespec t = {0, 1000000L};
	pthread_barrier_wait(&gate);           /* all cars arrive together */
	for (int k = 0; k < (use_mutex ? 1 : 2000); k++) {
		if (use_sem) sem_wait(&slots);
		enter(); inside++; if (inside > peak) peak = inside; served++; leave();
		if (use_mutex) nanosleep(&t, NULL);
		enter(); inside--; leave();
		if (use_sem) sem_post(&slots);
	}
	return arg;
}
int main(int argc, char **argv)
{
	int cars = argc > 1 ? atoi(argv[1]) : 8, bays = argc > 2 ? atoi(argv[2]) : 3, runs = argc > 3 ? atoi(argv[3]) : 1;
	const char *m = argc > 4 ? argv[4] : "full";
	if (!strcmp(m, "nosem")) use_sem = 0;
	if (!strcmp(m, "nomutex")) use_mutex = 0;
	int most = 0, bad = 0, lost = 0, left = 0, want = cars * (use_mutex ? 1 : 2000);
	pthread_t *t = malloc(cars * sizeof *t);
	for (int r = 0; r < runs; r++) {
		sem_init(&slots, 0, bays);
		pthread_barrier_init(&gate, NULL, cars);
		inside = peak = served = 0;
		for (int i = 0; i < cars; i++) pthread_create(&t[i], NULL, car, NULL);
		for (int i = 0; i < cars; i++) pthread_join(t[i], NULL);
		if (peak > most) most = peak;
		if (peak > bays) bad++;
		if (served != want) lost++;
		if (inside != 0) left++;
	}
	printf("%-8s %2d cars, %d bays, %3d runs: largest number inside %2d, limit broken in %3d runs, served wrong in %3d runs, inside not 0 at the end in %3d runs\n", m, cars, bays, runs, most, bad, lost, left);
	return 0;
}
