/* Q3 alternative: cost to create and end a thread and a process, with 0 and 200 MB in use */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/wait.h>
#define R 2000
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e6 + t.tv_nsec / 1e3; }
static void *none(void *a) { return a; }
int main(void)
{
	for (int mb = 0; mb <= 200; mb += 200) {
		char *p = NULL;
		if (mb) { p = malloc((size_t)mb << 20); memset(p, 1, (size_t)mb << 20); }
		double t = now();
		for (int i = 0; i < R; i++) { pthread_t h; pthread_create(&h, NULL, none, NULL); pthread_join(h, NULL); }
		double th = (now() - t) / R;
		int r = mb ? 200 : R;
		t = now();
		for (int i = 0; i < r; i++) { pid_t c = fork(); if (c == 0) _exit(0); waitpid(c, NULL, 0); }
		double pr = (now() - t) / r;
		printf("%3d MB in use: thread %6.1f us, process %7.1f us, ratio %.1f\n", mb, th, pr, pr / th);
		free(p);
	}
	return 0;
}
