/* Q1: 50 child processes, each sleeps and exits with its own number.
   ./fork50 [sleep seconds] [seconds before the parent calls wait]
   Vino Aldrin E, 192511481 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#define N 50

int main(int argc, char **argv)
{
	int nap = argc > 1 ? atoi(argv[1]) : 30, late = argc > 2 ? atoi(argv[2]) : 0;
	for (int i = 1; i <= N; i++) {
		pid_t p = fork();
		if (p < 0) { perror("fork"); return 1; }
		if (p == 0) { sleep(nap); _exit(i); }
	}
	printf("parent %d: %d children created\n", (int)getpid(), N);
	fflush(stdout);
	if (late) sleep(late);      /* finished children stay zombies until wait() */
	int st, n = 0, sum = 0;
	while (wait(&st) > 0)
		if (WIFEXITED(st)) { n++; sum += WEXITSTATUS(st); }
	printf("collected %d children, sum of the exit numbers %d (expected %d)\n", n, sum, N * (N + 1) / 2);
	return 0;
}
