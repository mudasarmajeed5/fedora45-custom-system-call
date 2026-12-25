#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/syscall.h>

struct family_usage_info {        /* must match the kernel header exactly */
	uint32_t nr_processes;
	uint32_t nr_threads;
	uint64_t rss_kb;
};

static void *idle_thread(void *arg) { sleep(10); return arg; }   /* a thread that just waits */

int main(int argc, char **argv)
{
	if (argc < 2) { fprintf(stderr, "usage: %s SYSCALL_NUMBER [PID]\n", argv[0]); return 1; }
	long nr = atol(argv[1]);                              /* your syscall number */
	pid_t pid = (argc > 2) ? atoi(argv[2]) : getpid();    /* default: ourselves */

	if (argc <= 2) {                /* self-test: build a known family */
		pthread_t t;
		pthread_create(&t, NULL, idle_thread, NULL);          /* +1 thread */
		for (int i = 0; i < 2; i++)
			if (fork() == 0) { sleep(10); _exit(0); }       /* +2 child processes */
		usleep(200000);           /* give them 0.2 s to start */
	}

	struct family_usage_info info;
	if (syscall(nr, pid, &info) == -1) {
		printf("family_usage failed: %s\n", strerror(errno));
		return 1;
	}
	printf("pid %d: processes=%u threads=%u rss=%llu KiB\n", pid,
	       info.nr_processes, info.nr_threads, (unsigned long long)info.rss_kb);
	return 0;
}
