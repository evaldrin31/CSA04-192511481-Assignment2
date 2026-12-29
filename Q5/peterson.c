/* Q5: Peterson's solution for two threads, without and with a memory barrier.
   Both threads add 1 to a counter 3,000,000 times inside the critical section. */
#define _GNU_SOURCE
#include <stdio.h>
#include <sched.h>
#include <stdatomic.h>
#include <pthread.h>
#define LOOPS 3000000
static atomic_int want[2], turn;
static int fence;
static volatile long counter;
static void *work(void *a)
{
	int me = (int)(long)a, other = 1 - me;
	cpu_set_t s; CPU_ZERO(&s); CPU_SET(me * 2, &s); if (sched_setaffinity(0, sizeof s, &s)) { CPU_ZERO(&s); CPU_SET(me, &s); sched_setaffinity(0, sizeof s, &s); }
	for (int i = 0; i < LOOPS; i++) {
		atomic_store_explicit(&want[me], 1, memory_order_release);
		atomic_store_explicit(&turn, other, memory_order_release);
		if (fence) atomic_thread_fence(memory_order_seq_cst);
		while (atomic_load_explicit(&want[other], memory_order_acquire) && atomic_load_explicit(&turn, memory_order_acquire) == other) ;
		counter++;
		atomic_store_explicit(&want[me], 0, memory_order_release);
	}
	return NULL;
}
int main(void)
{
	for (fence = 0; fence < 2; fence++) {
		pthread_t t[2];
		int wrong = 0;
		long lost = 0;
		for (int r = 0; r < 10; r++) {
			counter = 0; want[0] = want[1] = 0;
			for (long i = 0; i < 2; i++) pthread_create(&t[i], NULL, work, (void *)i);
			for (int i = 0; i < 2; i++) pthread_join(t[i], NULL);
			if (counter != 2 * LOOPS) wrong++;
			lost += 2 * LOOPS - counter;
		}
		printf("%-15s wrong result in %2d of 10 runs, %5ld of %d additions lost\n", fence ? "with barrier:" : "no barrier:", wrong, lost, 20 * LOOPS);
	}
	return 0;
}
