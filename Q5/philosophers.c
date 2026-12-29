/* Q5: dining philosophers. ./philosophers bad   everyone takes the left fork first
                            ./philosophers good  the fork with the smaller number first */
#define _GNU_SOURCE
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include <pthread.h>
#define N 5
static pthread_mutex_t fork_[N];
static volatile int meals[N];
static int good;
static void nap(long us) { struct timespec t = {0, us * 1000}; nanosleep(&t, NULL); }
static void *eat(void *a)
{
	int i = (int)(long)a, l = i, r = (i + 1) % N, f = l, s = r;
	if (good && f > s) { f = r; s = l; }
	for (int k = 0; k < 200; k++) {
		pthread_mutex_lock(&fork_[f]); nap(100);
		pthread_mutex_lock(&fork_[s]); meals[i]++; nap(50);
		pthread_mutex_unlock(&fork_[s]); pthread_mutex_unlock(&fork_[f]);
	}
	return NULL;
}
int main(int argc, char **argv)
{
	pthread_t t[N];
	good = argc > 1 && !strcmp(argv[1], "good");
	for (int i = 0; i < N; i++) pthread_mutex_init(&fork_[i], NULL);
	for (long i = 0; i < N; i++) pthread_create(&t[i], NULL, eat, (void *)i);
	int old = -1, sum = 0;
	for (;;) {                               /* watchdog: no meal in 300 ms = deadlock */
		nap(300000);
		sum = 0;
		for (int i = 0; i < N; i++) sum += meals[i];
		if (sum == 200 * N || sum == old) break;
		old = sum;
	}
	printf("%-28s %4d of %d meals: %s\n", good ? "smaller fork number first:" : "left fork first:", sum, 200 * N, sum == 200 * N ? "all finished" : "DEADLOCK, everyone holds one fork");
	exit(0);
}
