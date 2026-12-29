/* Q4: time to move 1, 10 and 100 MB from one process to another.
   pipe: 64 KB writes. shared memory: the receiver works on the same pages (0 copies by the kernel);
   the sender fills, the receiver adds up the bytes, two semaphores say who may work.
   message queue: messages of 8 KB. Median of 9 runs. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <mqueue.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <sys/wait.h>
#define BLOCK 65536
#define MSG 8192
struct area { sem_t empty, full; char b[4][BLOCK]; } *a;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static unsigned long add(const char *p, size_t n) { unsigned long s = 0, w; for (size_t i = 0; i + 8 <= n; i += 8) { memcpy(&w, p + i, 8); s += w; } return s; }
static int cmp(const void *x, const void *y) { double d = *(double *)x - *(double *)y; return d < 0 ? -1 : d > 0; }

static double once(int way, size_t bytes)
{
	static char buf[BLOCK];
	int fd[2]; mqd_t q = 0; unsigned long s = 0; size_t got = 0;
	if (way == 0 && pipe(fd)) exit(1);
	if (way == 1) { sem_init(&a->empty, 1, 4); sem_init(&a->full, 1, 0); }
	if (way == 2) { struct mq_attr at = {.mq_maxmsg = 10, .mq_msgsize = MSG}; mq_unlink("/t_192511481"); q = mq_open("/t_192511481", O_CREAT | O_RDWR, 0600, &at); if (q == (mqd_t)-1) { perror("mq_open"); exit(1); } }
	double t = now();
	pid_t p = fork();
	if (p == 0) {
		if (way == 0) for (size_t n = 0; n < bytes; n += BLOCK) { memset(buf, (int)n | 1, BLOCK); if (write(fd[1], buf, BLOCK) < 0) _exit(1); }
		if (way == 1) for (size_t n = 0, i = 0; n < bytes; n += BLOCK, i++) { sem_wait(&a->empty); memset(a->b[i % 4], (int)n | 1, BLOCK); sem_post(&a->full); }
		if (way == 2) for (size_t n = 0; n < bytes; n += MSG) { memset(buf, (int)n | 1, MSG); mq_send(q, buf, MSG, 0); }
		_exit(0);
	}
	if (way == 0) { close(fd[1]); ssize_t k; while ((k = read(fd[0], buf, BLOCK)) > 0) { s += add(buf, k); got += k; } close(fd[0]); }
	if (way == 1) for (size_t i = 0; got < bytes; got += BLOCK, i++) { sem_wait(&a->full); s += add(a->b[i % 4], BLOCK); sem_post(&a->empty); }
	if (way == 2) { while (got < bytes) { s += add(buf, mq_receive(q, buf, MSG, NULL)); got += MSG; } mq_close(q); mq_unlink("/t_192511481"); }
	t = now() - t;
	waitpid(p, NULL, 0);
	if (got < bytes || !s) printf("data missing\n");
	return t;
}
int main(void)
{
	const char *name[] = {"pipe", "shared memory", "message queue"};
	int calls[] = {2 * BLOCK, 4 * BLOCK, 2 * MSG};
	a = mmap(NULL, sizeof *a, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	memset(a, 0, sizeof *a);
	(void)calls;
	printf("method             1 MB ms   10 MB ms   100 MB ms   MB per second (100 MB)\n");
	for (int w = 0; w < 3; w++) {
		double m[3];
		for (int k = 0, mb = 1; k < 3; k++, mb *= 10) {
			double t[9];
			for (int i = 0; i < 9; i++) t[i] = once(w, (size_t)mb << 20);
			qsort(t, 9, sizeof *t, cmp); m[k] = t[4];
		}
		printf("%-15s %10.2f %10.2f %11.1f %15.0f\n", name[w], m[0], m[1], m[2], 100e3 / m[2]);
	}
	return 0;
}
