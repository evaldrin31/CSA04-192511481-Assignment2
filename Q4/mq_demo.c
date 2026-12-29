/* Q4 alternative concept: a message queue keeps the boundaries and has priorities */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <unistd.h>
static void limit(const char *f) { char b[32] = ""; FILE *p = fopen(f, "r"); if (p) { if (fgets(b, 32, p)) printf("  %-34s %s", f, b); fclose(p); } }
int main(void)
{
	const char *msg[] = {"order 1: 1 pizza", "order 2: 1 tea", "CANCEL order 1"};
	unsigned prio[] = {1, 1, 9}, pr;
	char b[128];
	int fd[2];
	if (pipe(fd)) return 1;
	for (int i = 0; i < 3; i++) if (write(fd[1], msg[i], strlen(msg[i])) < 0) return 1;
	ssize_t n = read(fd[0], b, 127); b[n] = 0;
	printf("pipe         : one read gives \"%s\"\n", b);
	struct mq_attr a = {.mq_maxmsg = 10, .mq_msgsize = 128};
	mqd_t q = mq_open("/demo_192511481", O_CREAT | O_RDWR | O_NONBLOCK, 0600, &a);
	if (q == (mqd_t)-1) { perror("mq_open"); return 1; }
	for (int i = 0; i < 3; i++) mq_send(q, msg[i], strlen(msg[i]), prio[i]);
	for (int i = 0; i < 3; i++) { n = mq_receive(q, b, 128, &pr); b[n] = 0; printf("message queue: receive %d gives \"%s\", priority %u\n", i + 1, b, pr); }
	int k = 0;
	while (mq_send(q, "x", 1, 0) == 0) k++;
	printf("full queue   : message %d is refused (%s)\n", k + 1, strerror(errno));
	char big[200] = "";
	if (mq_send(q, big, 200, 0)) printf("200 bytes in a queue for 128 bytes: %s\n", strerror(errno));
	puts("limits of this system:");
	limit("/proc/sys/fs/mqueue/msg_max"); limit("/proc/sys/fs/mqueue/msgsize_max"); limit("/proc/sys/fs/mqueue/queues_max");
	mq_unlink("/demo_192511481");
	return 0;
}
