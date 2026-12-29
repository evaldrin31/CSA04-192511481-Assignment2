/* Q1: what happens at the limit for the number of processes (RLIMIT_NPROC) */
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/resource.h>

int main(void)
{
	struct rlimit r;
	getrlimit(RLIMIT_NPROC, &r);
	printf("limit of this user (ulimit -u): %lu processes and threads\n", (unsigned long)r.rlim_cur);
	if (getuid() == 0 && setuid(65534)) perror("setuid");   /* root has no limit */
	r.rlim_cur = 300;
	setrlimit(RLIMIT_NPROC, &r);
	int n = 0;
	pid_t p;
	setpgid(0, 0);
	while ((p = fork()) >= 0) {
		if (p == 0) { pause(); _exit(0); }
		n++;
	}
	printf("limit set to 300: fork() number %d fails with %s (%s)\n", n + 1, errno == EAGAIN ? "EAGAIN" : "?", strerror(errno));
	signal(SIGTERM, SIG_IGN);
	kill(0, SIGTERM);
	while (wait(NULL) > 0) ;
	return 0;
}
