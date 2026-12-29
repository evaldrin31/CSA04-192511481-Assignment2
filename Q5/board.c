/* Q5: display board as a readers-writers problem. 15 readers and 1 writer for 300 ms.
   One mutex for all, or readers-writers with two semaphores (first reader locks the writer out,
   a turnstile stops new readers when the writer waits, so the writer cannot starve). */
#define _GNU_SOURCE
#include <stdio.h>
#include <time.h>
#include <stdatomic.h>
#include <pthread.h>
#include <semaphore.h>
static sem_t wrt, turnstile;
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER, all = PTHREAD_MUTEX_INITIALIZER;
static int readers, rw;
static volatile int stop, board[2];          /* free places on two levels: both must have the same version */
static atomic_long reads, writes, torn, together;
static void nap(long us) { struct timespec t = {0, us * 1000}; nanosleep(&t, NULL); }
static void *reader(void *a)
{
	while (!stop) {
		if (rw) { sem_wait(&turnstile); sem_post(&turnstile); pthread_mutex_lock(&m); if (++readers == 1) sem_wait(&wrt); if (readers > together) together = readers; pthread_mutex_unlock(&m); }
		else pthread_mutex_lock(&all);
		int x = board[0]; nap(50); if (x != board[1]) torn++;
		reads++;
		if (rw) { pthread_mutex_lock(&m); if (--readers == 0) sem_post(&wrt); pthread_mutex_unlock(&m); } else pthread_mutex_unlock(&all);
	}
	return a;
}
static void *writer(void *a)
{
	while (!stop) {
		if (rw) { sem_wait(&turnstile); sem_wait(&wrt); } else pthread_mutex_lock(&all);
		board[0]++; nap(50); board[1]++;
		writes++;
		if (rw) { sem_post(&wrt); sem_post(&turnstile); } else pthread_mutex_unlock(&all);
		nap(1000);
	}
	return a;
}
int main(void)
{
	for (rw = 0; rw < 2; rw++) {
		pthread_t t[16];
		sem_init(&wrt, 0, 1); sem_init(&turnstile, 0, 1);
		stop = 0; reads = writes = torn = together = 0; readers = 0; board[0] = board[1] = 0;
		for (int i = 0; i < 16; i++) pthread_create(&t[i], NULL, i ? reader : writer, NULL);
		nap(300000); stop = 1;
		for (int i = 0; i < 16; i++) pthread_join(t[i], NULL);
		printf("%-32s reads %6ld, updates %4ld, wrong readings %ld, readers at the same time %ld\n", rw ? "readers-writers (semaphores)" : "one mutex for readers and writer", (long)reads, (long)writes, (long)torn, rw ? (long)together : 1);
	}
	return 0;
}
