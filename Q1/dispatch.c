/* Q1: the same ride requests handled in five ways.
   Every request waits WAIT ms for the map service and calculates for about 0.1 ms.
   ./dispatch process|thread|pool|event|eventpool [requests] [workers]
   ./dispatch crash          one request crashes: who else is lost?
   ./dispatch slow           one request calculates for 500 ms: who has to wait?
   Vino Aldrin E, 192511481 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <sys/epoll.h>
#include <sys/timerfd.h>
#include <sys/resource.h>
#define WAIT 100

struct shared { int done, next, late; double worst; } *sh;
struct request { int fd, id; double start; };          /* everything the event loop keeps */
static int bad = -1, slow = -1;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static void nap(void) { struct timespec t = {0, WAIT * 1000000L}; nanosleep(&t, NULL); }
static void fare(int id)
{
	double end = now() + (id == slow ? 500 : 0.1);
	if (id == bad) raise(SIGSEGV);
	while (now() < end) ;
}
static void finish(double start)
{
	double d = now() - start, w;
	__atomic_load(&sh->worst, &w, __ATOMIC_RELAXED);
	while (d > w && !__atomic_compare_exchange(&sh->worst, &w, &d, 0, __ATOMIC_RELAXED, __ATOMIC_RELAXED)) ;
	if (d > 300) __atomic_fetch_add(&sh->late, 1, __ATOMIC_RELAXED);
	__atomic_fetch_add(&sh->done, 1, __ATOMIC_RELAXED);
}
static void handle(int id) { double s = now(); nap(); fare(id); finish(s); }
static void *thr(void *a) { handle((int)(long)a); return NULL; }
static long memfree(void)
{
	char l[128]; long v = 0; FILE *f = fopen("/proc/meminfo", "r");
	while (fgets(l, sizeof l, f)) if (sscanf(l, "MemFree: %ld", &v) == 1) break;
	fclose(f); return v;
}
/* one process, many requests: epoll tells which request has its answer from the map service */
static void event_loop(int first, int step, int n, long *least)
{
	int left = 0, ep = epoll_create1(0);
	struct rlimit r = {n + 20, n + 20};
	setrlimit(RLIMIT_NOFILE, &r);
	struct request *q = malloc((n / step + 1) * sizeof *q);
	for (int id = first; id < n; id += step, left++) {
		struct request *x = &q[left];
		struct itimerspec it = {{0, 0}, {0, WAIT * 1000000L}};
		x->id = id; x->start = now(); x->fd = timerfd_create(CLOCK_MONOTONIC, 0);
		if (x->fd < 0) { perror("timerfd"); exit(1); }
		timerfd_settime(x->fd, 0, &it, NULL);
		struct epoll_event e = {.events = EPOLLIN, .data.ptr = x};
		epoll_ctl(ep, EPOLL_CTL_ADD, x->fd, &e);
	}
	long f = memfree();
	*least = f;
	struct epoll_event ev[256];
	while (left > 0) {
		int k = epoll_wait(ep, ev, 256, -1);
		for (int i = 0; i < k; i++) { struct request *x = ev[i].data.ptr; fare(x->id); finish(x->start); close(x->fd); left--; }
	}
	close(ep); free(q);
}
static double run(const char *m, int n, int w, long *kb)
{
	sync(); usleep(300000); long before = memfree(), least = before; double t = now(); sh->done = sh->next = sh->late = 0; sh->worst = 0;
	if (!strcmp(m, "process")) {
		int made = 0;
		for (; made < n; made++) {
			pid_t p = fork();
			if (p < 0) { perror("fork"); break; }
			if (p == 0) { handle(made); _exit(0); }
			if (made % 250 == 0 || made == n - 1) { long f = memfree(); if (f < least) least = f; }
		}
		while (wait(NULL) > 0) ;
	} else if (!strcmp(m, "thread")) {
		pthread_t *tid = malloc(n * sizeof *tid); pthread_attr_t at; int made = 0;
		pthread_attr_init(&at); pthread_attr_setstacksize(&at, 65536);
		for (; made < n; made++) {
			if (pthread_create(&tid[made], &at, thr, (void *)(long)made)) { printf("thread %d refused\n", made); break; }
			if (made % 250 == 0 || made == n - 1) { long f = memfree(); if (f < least) least = f; }
		}
		for (int i = 0; i < made; i++) pthread_join(tid[i], NULL);
		free(tid);
	} else if (!strcmp(m, "pool")) {
		for (int i = 0; i < w; i++)
			if (fork() == 0) { int k; while ((k = __atomic_fetch_add(&sh->next, 1, __ATOMIC_RELAXED)) < n) handle(k); _exit(0); }
		long f = memfree(); if (f < least) least = f;
		while (wait(NULL) > 0) ;
	} else if (!strcmp(m, "event")) event_loop(0, 1, n, &least);
	else {                                          /* pool of event loops, one process per processor */
		int c = sysconf(_SC_NPROCESSORS_ONLN);
		for (int i = 0; i < c; i++) if (fork() == 0) { long x; event_loop(i, c, n, &x); _exit(0); }
		usleep(50000); long f = memfree(); if (f < least) least = f;
		while (wait(NULL) > 0) ;
	}
	*kb = before - least;
	return now() - t;
}
int main(int argc, char **argv)
{
	const char *m = argc > 1 ? argv[1] : "event", *all[] = {"process", "thread", "pool", "event", "eventpool"};
	long kb;
	sh = mmap(NULL, sizeof *sh, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	if (!strcmp(m, "crash") || !strcmp(m, "slow")) {
		int n = 200;
		if (*m == 'c') bad = 100; else slow = 0;
		for (int i = 0; i < 5; i++) {
			pid_t p = fork();
			if (p == 0) { run(all[i], n, 64, &kb); _exit(0); }
			waitpid(p, NULL, 0);
			if (*m == 'c') printf("%-9s one request crashes: %3d of %d answered, %d lost\n", all[i], sh->done, n, n - sh->done);
			else printf("%-9s one request needs 500 ms: %d answered, %3d of them later than 300 ms\n", all[i], sh->done, sh->late);
		}
		return 0;
	}
	int n = argc > 2 ? atoi(argv[2]) : 5000, w = argc > 3 ? atoi(argv[3]) : 64;
	double t = run(m, n, w, &kb);
	printf("%-9s %5d requests: %5d answered in %7.0f ms, slowest %6.0f ms, extra memory %6ld KB = %5.1f KB per request\n", m, n, sh->done, t, sh->worst, kb, (double)kb / n);
	return 0;
}
