/* Q3: the same sum without a mutex. Every element is added directly to total.
   N = 4,000,000, all elements are 1, so the correct total is 4,000,000. 20 runs. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <pthread.h>
#define N 4000000
#define THREADS 4
int data[N];
long total;

void *worker(void *arg)
{
	long id = (long)arg;
	for (long i = id * N / THREADS; i < (id + 1) * N / THREADS; i++) total += data[i];
	return NULL;
}
int main(void)
{
	pthread_t tid[THREADS];
	int right = 0;
	long least = N, most = 0;
	for (int i = 0; i < N; i++) data[i] = 1;
	for (int r = 1; r <= 20; r++) {
		total = 0;
		for (long i = 0; i < THREADS; i++) pthread_create(&tid[i], NULL, worker, (void *)i);
		for (int i = 0; i < THREADS; i++) pthread_join(tid[i], NULL);
		printf("%8ld%s", total, r % 5 ? "  " : "\n");
		if (total == N) right++;
		if (total < least) least = total;
		if (total > most) most = total;
	}
	printf("correct runs: %d of 20, smallest %ld, largest %ld, expected %d\n", right, least, most, N);
	return 0;
}
