#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

#define DEV "/dev/lps25h"

static int read_temp_mc(int *mc)
{
	char buf[32];
	ssize_t n;
	int fd = open(DEV, O_RDONLY);

	if (fd < 0)
		return -1;
	n = read(fd, buf, sizeof(buf) - 1);
	close(fd);
	if (n <= 0)
		return -1;
	buf[n] = '\0';
	*mc = atoi(buf);
	return 0;
}

int main(int argc, char **argv)
{
	int period = (argc > 1) ? atoi(argv[1]) : 2;  /* secondes */
	int count  = (argc > 2) ? atoi(argv[2]) : 0;  /* 0 = infini */
	int mc, n = 0;

	for (;;) {
		if (read_temp_mc(&mc) < 0) {
			perror("read " DEV);
			return 1;
		}
		printf("Temperature: %s%d.%03d C\n", mc < 0 ? "-" : "",
		       abs(mc) / 1000, abs(mc) % 1000);
		fflush(stdout);

		/* Futur controleur de ventilateur : decider ici
		 * (seuil, hysteresis...) a partir de mc. */

		if (count && ++n >= count)
			break;
		sleep(period);
	}
	return 0;
}
