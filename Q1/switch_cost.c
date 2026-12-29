/* Q1: cost of one switch between two processes, two threads and two coroutines.
   Both sides run on the same processor, so every message forces a switch. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <sched.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <ucontext.h>
#include <sys/wait.h>
#define ROUNDS 200000

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static void pin(void) { cpu_set_t s; CPU_ZERO(&s); CPU_SET(1, &s); sched_setaffinity(0, sizeof s, &s); }
static int a[2], b[2];
static void echo(void) { char c; for (int i = 0; i < ROUNDS; i++) if (read(a[0], &c, 1) != 1 || write(b[1], &c, 1) != 1) exit(1); }
static void *thr(void *x) { pin(); echo(); return x; }
static double ping(void)
{
	char c = 'x';
	double t = now();
	for (int i = 0; i < ROUNDS; i++) if (write(a[1], &c, 1) != 1 || read(b[0], &c, 1) != 1) exit(1);
	return (now() - t) / ROUNDS / 2 * 1e9;
}
static ucontext_t mainc, co;
static void body(void) { for (;;) swapcontext(&co, &mainc); }

int main(void)
{
	pin();
	if (pipe(a) || pipe(b)) return 1;
	/* the pipe calls alone, without a switch */
	char c = 'x';
	double t = now();
	for (int i = 0; i < ROUNDS; i++) if (write(a[1], &c, 1) != 1 || read(a[0], &c, 1) != 1) return 1;
	double io = (now() - t) / ROUNDS * 1e9;
	pid_t p = fork();
	if (p == 0) { echo(); _exit(0); }
	double pr = ping();
	waitpid(p, NULL, 0);
	pthread_t th;
	pthread_create(&th, NULL, thr, NULL);
	double tr = ping();
	pthread_join(th, NULL);
	static char stack[65536];
	getcontext(&co);
	co.uc_stack.ss_sp = stack; co.uc_stack.ss_size = sizeof stack; co.uc_link = NULL;
	makecontext(&co, body, 0);
	t = now();
	for (int i = 0; i < ROUNDS; i++) swapcontext(&mainc, &co);
	double cr = (now() - t) / ROUNDS / 2 * 1e9;
	printf("write + read on a pipe, no switch : %6.0f ns\n", io);
	printf("switch between two processes      : %6.0f ns (with the pipe calls)\n", pr);
	printf("switch between two threads        : %6.0f ns (with the pipe calls)\n", tr);
	printf("switch between two coroutines     : %6.0f ns\n", cr);
	printf("5,000 processes, 2 switches each: %.1f ms of processor time\n", pr * 10000 / 1e6);
	return 0;
}
