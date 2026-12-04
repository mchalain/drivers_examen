#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void)
{
	for (;;) {
		FILE *f = fopen("/dev/lps25h", "r");
		int mdeg;

		if (!f) {
			perror("open /dev/lps25h");
			return 1;
		}
		if (fscanf(f, "%d", &mdeg) == 1)
			printf("Temperature: %d.%03d C\n", mdeg / 1000, abs(mdeg % 1000));
		fclose(f);
		sleep(1);
	}
}
