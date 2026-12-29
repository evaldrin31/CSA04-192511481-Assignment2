/* Q3: what do threads share, what has each thread of its own? */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <sys/wait.h>
static int global = 1;
static __thread int tls = 1;
static int *heap;
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static pthread_barrier_t both;
static void show(const char *who)
{
	int local = 0;
	printf("%-9s pid %d tid %d  global %p  heap %p  own: stack %p  errno %p  TLS %p\n", who, getpid(), gettid(), (void *)&global, (void *)heap, (void *)&local, (void *)&errno, (void *)&tls);
}
static void *thr(void *a)
{
	pthread_mutex_lock(&m);
	global++; (*heap)++; tls++;
	show((char *)a);
	pthread_mutex_unlock(&m);
	pthread_barrier_wait(&both);      /* both threads are alive at the same time */
	return NULL;
}
int main(void)
{
	heap = malloc(sizeof *heap); *heap = 1;
	setbuf(stdout, NULL);
	show("main");
	pthread_t a, b;
	pthread_barrier_init(&both, NULL, 2);
	pthread_create(&a, NULL, thr, "thread 1");
	pthread_create(&b, NULL, thr, "thread 2");
	pthread_join(a, NULL);
	pthread_join(b, NULL);
	printf("after two threads : global %d, heap %d, TLS of main %d\n", global, *heap, tls);
	pid_t p = fork();
	if (p == 0) { global++; (*heap)++; _exit(0); }
	waitpid(p, NULL, 0);
	printf("after one fork()  : global %d, heap %d (the child changed only its copy)\n", global, *heap);
	char buf[64];
	confstr(_CS_GNU_LIBPTHREAD_VERSION, buf, sizeof buf);
	printf("thread library    : %s, every thread has its own tid in the kernel = one-to-one model\n", buf);
	return 0;
}
