/* Q4: a writer writes to a pipe whose reader has gone away */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <unistd.h>
#include <sys/wait.h>
int main(void)
{
	for (int ignore = 0; ignore < 2; ignore++) {
		int st;
		fflush(stdout);
		if (fork() == 0) {
			int fd[2];
			if (pipe(fd)) _exit(1);
			close(fd[0]);                            /* no reader any more */
			if (ignore) signal(SIGPIPE, SIG_IGN);
			ssize_t n = write(fd[1], "order", 5);
			printf("SIGPIPE ignored : write returns %zd, errno %s (%s)\n", n, errno == EPIPE ? "EPIPE" : "?", strerror(errno));
			fflush(stdout);
			_exit(0);
		}
		wait(&st);
		if (WIFSIGNALED(st)) printf("SIGPIPE normal  : the writer is ended by signal %d (%s)\n", WTERMSIG(st), strsignal(WTERMSIG(st)));
	}
	return 0;
}
