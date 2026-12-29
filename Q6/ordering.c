/* Q6 alternative concept: 8 threads (robots) take an aisle section, a lift place and a dock.
   ./ordering free     every robot in its own order
   ./ordering ordered  only in increasing order of the resource number */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#define ROBOTS 8
#define JOBS 100
static pthread_mutex_t res[3];
static const char *name[] = {"aisle section", "lift place", "charging dock"};
static volatile int done[ROBOTS], holds[ROBOTS], waits[ROBOTS];
static int ordered;
static void nap(long us) { struct timespec t = {0, us * 1000}; nanosleep(&t, NULL); }
static void *robot(void *a)
{
	int me = (int)(long)a, o[3] = {me % 3, (me + 1) % 3, (me + 2) % 3};
	if (ordered) for (int i = 0; i < 3; i++) o[i] = i;
	for (int j = 0; j < JOBS; j++) {
		for (int i = 0; i < 3; i++) { waits[me] = o[i]; pthread_mutex_lock(&res[o[i]]); waits[me] = -1; holds[me] |= 1 << o[i]; nap(20); }
		for (int i = 0; i < 3; i++) { holds[me] &= ~(1 << o[i]); pthread_mutex_unlock(&res[o[i]]); }
		done[me]++;
	}
	return NULL;
}
int main(int argc, char **argv)
{
	pthread_t t[ROBOTS];
	ordered = argc > 1 && !strcmp(argv[1], "ordered");
	for (int i = 0; i < 3; i++) pthread_mutex_init(&res[i], NULL);
	for (long i = 0; i < ROBOTS; i++) { waits[i] = -1; pthread_create(&t[i], NULL, robot, (void *)i); }
	int old = -1, s;
	for (;;) { nap(400000); s = 0; for (int i = 0; i < ROBOTS; i++) s += done[i]; if (s == old || s == ROBOTS * JOBS) break; old = s; }
	printf("%s: %d of %d pallets moved%s\n", ordered ? "increasing order" : "free order", s, ROBOTS * JOBS, s == ROBOTS * JOBS ? ", no deadlock" : ", then DEADLOCK");
	if (s < ROBOTS * JOBS) for (int i = 0; i < ROBOTS; i++) if (holds[i]) for (int r = 0; r < 3; r++) if (holds[i] >> r & 1) printf("  robot %d holds the %s and waits for the %s\n", i, name[r], name[waits[i]]);
	exit(0);
}
