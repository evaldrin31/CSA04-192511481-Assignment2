/* Q4: 100,000 orders from the order service to the kitchen service without losing one.
   ./pipeline pipe | shm | mq | shm-nosync
   Vino Aldrin E, 192511481 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <mqueue.h>
#include <semaphore.h>
#include <sys/mman.h>
#include <sys/wait.h>
#define COUNT 100000
#define SLOTS 8
struct order { int id; char text[60]; };
struct ring { sem_t empty, full; int in, out; struct order slot[SLOTS]; };
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static void make(struct order *o, int i) { memset(o, 0, sizeof *o); o->id = i; snprintf(o->text, sizeof o->text, "order %d: 2 pizza, 1 salad", i); }
static int good(const struct order *o, int i) { char b[60]; snprintf(b, sizeof b, "order %d: 2 pizza, 1 salad", i); return o->id == i && !strcmp(b, o->text); }

int main(int argc, char **argv)
{
	const char *how = argc > 1 ? argv[1] : "pipe", *name = "/orders_192511481";
	int fd[2], sync = strcmp(how, "shm-nosync"), ok = 0;
	struct ring *r = NULL;
	struct order o;
	mqd_t q = -1;
	if (*how == 'p') { if (pipe(fd)) return 1; }
	else if (*how == 's') {
		int s = shm_open(name, O_CREAT | O_RDWR, 0600);
		if (s < 0 || ftruncate(s, sizeof *r)) { perror("shm_open"); return 1; }
		r = mmap(NULL, sizeof *r, PROT_READ | PROT_WRITE, MAP_SHARED, s, 0);
		sem_init(&r->empty, 1, SLOTS); sem_init(&r->full, 1, 0); r->in = r->out = 0;
	} else {
		struct mq_attr a = {.mq_maxmsg = 10, .mq_msgsize = sizeof o};
		mq_unlink(name);
		q = mq_open(name, O_CREAT | O_RDWR, 0600, &a);
		if (q == (mqd_t)-1) { perror("mq_open"); return 1; }
	}
	double t = now();
	pid_t p = fork();
	if (p == 0) {                                   /* order service */
		for (int i = 0; i < COUNT; i++) {
			make(&o, i);
			if (*how == 'p') { if (write(fd[1], &o, sizeof o) != sizeof o) _exit(1); }
			else if (*how == 'm') { if (mq_send(q, (char *)&o, sizeof o, 0)) _exit(1); }
			else {
				if (sync) sem_wait(&r->empty);
				r->slot[r->in % SLOTS] = o; __atomic_store_n(&r->in, r->in + 1, __ATOMIC_RELEASE);
				if (sync) sem_post(&r->full);
			}
		}
		_exit(0);
	}
	if (*how == 'p') close(fd[1]);
	for (int i = 0; i < COUNT; i++) {               /* kitchen service */
		if (*how == 'p') {
			size_t n = 0; ssize_t k = 1;
			while (n < sizeof o && (k = read(fd[0], (char *)&o + n, sizeof o - n)) > 0) n += k;
			if (k <= 0) break;
		} else if (*how == 'm') { if (mq_receive(q, (char *)&o, sizeof o, NULL) < 0) break; }
		else {
			if (sync) sem_wait(&r->full); else while (__atomic_load_n(&r->in, __ATOMIC_ACQUIRE) <= i && !waitpid(p, NULL, WNOHANG)) ;
			o = r->slot[r->out++ % SLOTS];
			if (sync) sem_post(&r->empty);
		}
		ok += good(&o, i);
	}
	t = now() - t;
	waitpid(p, NULL, 0);
	printf("%-11s %6d orders sent, %6d received correctly, %6d lost or damaged, %7.1f ms, %5.2f us per order\n", how, COUNT, ok, COUNT - ok, t, t * 1000 / COUNT);
	shm_unlink(name); mq_unlink(name);
	return 0;
}
