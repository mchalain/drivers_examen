#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/* usage: lps25h_app [period_s] [fan_threshold_C] */
int main(int argc, char *argv[])
{
	int period = argc > 1 ? atoi(argv[1]) : 1;
	double threshold = argc > 2 ? atof(argv[2]) : 30.0;

	for (;;) {
		FILE *f = fopen("/dev/lps25h", "r");
		int mdeg;

		if (!f) {
			perror("/dev/lps25h");
			return 1;
		}
		if (fscanf(f, "%d", &mdeg) != 1) {
			fprintf(stderr, "read error\n");
			fclose(f);
			return 1;
		}
		fclose(f);

		double t = mdeg / 1000.0;
		printf("temperature: %.2f C  fan: %s\n", t,
		       t > threshold ? "ON" : "OFF");
		fflush(stdout);
		sleep(period);
	}
	return 0;
}
