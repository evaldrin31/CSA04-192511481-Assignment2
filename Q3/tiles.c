/* Q3: 256 radar tiles, about 20 ms of calculation each.
   ./tiles        one thread, pools of 2, 4, 8 and 16 threads, one thread per tile
   ./tiles fork   the same with processes: result through a pipe and through shared memory
   Vino Aldrin E, 192511481 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <sys/resource.h>
#define TILES 256
static double result[TILES];
static long loops;
static int next;
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static double tile(int id) { double x = id + 1; for (long i = 0; i < loops; i++) x = sqrt(x * 1.0001 + 1); return x; }
static void *pool(void *a)
{
	for (;;) {
		pthread_mutex_lock(&m);
		int k = next < TILES ? next++ : -1;
		pthread_mutex_unlock(&m);
		if (k < 0) return a;
		result[k] = tile(k);
	}
}
static void *single(void *a) { int k = (int)(long)a; result[k] = tile(k); return NULL; }
static double check(void) { double s = 0; for (int i = 0; i < TILES; i++) s += result[i]; return s; }
static double cpu(int who) { struct rusage r; getrusage(who, &r); return (r.ru_utime.tv_sec + r.ru_stime.tv_sec) * 1e3 + (r.ru_utime.tv_usec + r.ru_stime.tv_usec) / 1e3; }

int main(int argc, char **argv)
{
	loops = 1000000;
	double t = now(); tile(1); t = now(); tile(2); loops = loops * 20 / (now() - t);
	int cores = sysconf(_SC_NPROCESSORS_ONLN), size[] = {1, 2, 4, 8, 16};
	t = now(); tile(3);
	printf("processors %d, one tile %.1f ms\n", cores, now() - t);
	if (argc > 1 && !strcmp(argv[1], "fork")) {
		for (int way = 0; way < 2; way++) {
			int n = cores, fd[2];
			double *shm = mmap(NULL, sizeof result, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
			memset(result, 0, sizeof result);
			if (pipe(fd)) return 1;
			t = now();
			for (int w = 0; w < n; w++) if (fork() == 0) {
				for (int k = w; k < TILES; k += n) {
					struct { int id; double v; } r = {k, tile(k)};
					if (way) shm[k] = r.v; else if (write(fd[1], &r, sizeof r) < 0) _exit(1);
				}
				_exit(0);
			}
			close(fd[1]);
			struct { int id; double v; } r;
			if (!way) while (read(fd[0], &r, sizeof r) > 0) result[r.id] = r.v;
			while (wait(NULL) > 0) ;
			if (way) memcpy(result, shm, sizeof result);
			printf("%2d processes, results through %-13s %8.0f ms, check %.3f\n", n, way ? "shared memory" : "a pipe", now() - t, check());
			close(fd[0]);
		}
		return 0;
	}
	double one = 0;
	printf("threads      time ms   speed-up   efficiency   CPU time ms\n");
	for (int i = 0; i < 6; i++) {
		pthread_t tid[TILES];
		int n = i < 5 ? size[i] : TILES;
		double c = cpu(RUSAGE_SELF);
		next = 0; t = now();
		for (long k = 0; k < n; k++) pthread_create(&tid[k], NULL, i < 5 ? pool : single, (void *)k);
		for (int k = 0; k < n; k++) pthread_join(tid[k], NULL);
		double d = now() - t;
		if (!i) one = d;
		printf("%7d %12.0f %10.2f %10.0f %% %13.0f%s\n", n, d, one / d, 100 * one / d / n, cpu(RUSAGE_SELF) - c, i == 5 ? "  (one per tile)" : "");
	}
	printf("check %.3f\n", check());
	return 0;
}
