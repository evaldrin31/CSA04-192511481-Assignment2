/* Q5: test-and-set and compare-and-swap spin locks against a mutex.
   Short section: about 50 ns. Long section: 1 ms of waiting for the gate motor. */
#define _GNU_SOURCE
#include <stdio.h>
#include <time.h>
#include <stdatomic.h>
#include <pthread.h>
#include <sys/resource.h>
static atomic_flag tas = ATOMIC_FLAG_INIT;
static atomic_int cas;
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static int kind, lng, loops;
static volatile long counter;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static double cpu(void) { struct rusage r; getrusage(RUSAGE_SELF, &r); return (r.ru_utime.tv_sec + r.ru_stime.tv_sec) * 1e3 + (r.ru_utime.tv_usec + r.ru_stime.tv_usec) / 1e3; }
static void *work(void *a)
{
	struct timespec ms = {0, 1000000L};
	for (int i = 0; i < loops; i++) {
		if (kind == 0) while (atomic_flag_test_and_set(&tas)) ;
		else if (kind == 1) { int z = 0; while (!atomic_compare_exchange_weak(&cas, &z, 1)) z = 0; }
		else pthread_mutex_lock(&m);
		for (int k = 0; k < 20; k++) counter++;
		if (lng) nanosleep(&ms, NULL);
		if (kind == 0) atomic_flag_clear(&tas); else if (kind == 1) atomic_store(&cas, 0); else pthread_mutex_unlock(&m);
	}
	return a;
}
int main(void)
{
	const char *n[] = {"test-and-set", "compare-and-swap", "mutex"};
	for (lng = 0; lng < 2; lng++)
		for (kind = 0; kind < 3; kind++) {
			pthread_t t[4];
			loops = lng ? 50 : 200000; counter = 0;
			double s = now(), c = cpu();
			for (int i = 0; i < 4; i++) pthread_create(&t[i], NULL, work, NULL);
			for (int i = 0; i < 4; i++) pthread_join(t[i], NULL);
			printf("%-14s %-17s 4 threads: %7.1f ms, processor time %7.1f ms, counter %s\n", lng ? "long section" : "short section", n[kind], now() - s, cpu() - c, counter == 80L * loops ? "correct" : "WRONG");
		}
	return 0;
}
