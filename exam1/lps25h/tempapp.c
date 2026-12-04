#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

/* usage: tempapp [period_s]   (no argument = single reading) */
int main(int argc, char **argv)
{
	const char *path = "/dev/lps25h";
	int period = (argc > 1) ? atoi(argv[1]) : 0;

	do {
		char buf[32];
		ssize_t n;
		long m;
		int fd = open(path, O_RDONLY);

		if (fd < 0) {
			perror(path);
			return 1;
		}
		n = read(fd, buf, sizeof(buf) - 1);
		close(fd);
		if (n <= 0) {
			perror("read");
			return 1;
		}
		buf[n] = '\0';
		m = strtol(buf, NULL, 10);
		printf("Temperature: %s%ld.%02ld C\n", m < 0 ? "-" : "",
		       labs(m) / 1000, (labs(m) % 1000) / 10);
		fflush(stdout);
		if (period)
			sleep(period);
	} while (period);

	return 0;
}
