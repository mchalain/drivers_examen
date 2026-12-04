#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>

int main(int argc, char *argv[])
{
	int count = 5;
	int i;

	if (argc > 1)
		count = atoi(argv[1]);

	for (i = 0; i < count; i++) {
		char buf[16];
		int fd, n, mdeg;

		fd = open("/dev/lps25h", O_RDONLY);
		if (fd < 0) {
			perror("open /dev/lps25h");
			return 1;
		}
		n = read(fd, buf, sizeof(buf) - 1);
		close(fd);
		if (n <= 0) {
			perror("read /dev/lps25h");
			return 1;
		}
		buf[n] = '\0';
		mdeg = atoi(buf);

		printf("Temperature: %d.%03d C\n", mdeg / 1000, abs(mdeg % 1000));

		if (i < count - 1)
			sleep(1);
	}
	return 0;
}
