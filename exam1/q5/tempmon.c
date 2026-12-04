/* tempmon - reads the LPS25H temperature from hwmon and decides fan state.
 * Usage: tempmon [threshold_degC] [hysteresis_degC] [period_s]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <glob.h>

#define SENSOR_NAME "lps25h"

static int find_sensor(char *path, size_t len)
{
	glob_t g;
	size_t i;
	int found = -1;

	if (glob("/sys/class/hwmon/hwmon*/name", 0, NULL, &g))
		return -1;

	for (i = 0; i < g.gl_pathc && found; i++) {
		char name[32] = "";
		FILE *f = fopen(g.gl_pathv[i], "r");

		if (!f)
			continue;
		if (fgets(name, sizeof(name), f) &&
		    strncmp(name, SENSOR_NAME, strlen(SENSOR_NAME)) == 0) {
			snprintf(path, len, "%s", g.gl_pathv[i]);
			strcpy(strrchr(path, '/'), "/temp1_input");
			found = 0;
		}
		fclose(f);
	}
	globfree(&g);
	return found;
}

static int read_temp(const char *path, long *mdeg)
{
	FILE *f = fopen(path, "r");
	int ok;

	if (!f)
		return -1;
	ok = fscanf(f, "%ld", mdeg) == 1;
	fclose(f);
	return ok ? 0 : -1;
}

/* Hook for the future fan controller */
static void set_fan(int on)
{
	printf("  -> fan %s\n", on ? "ON" : "OFF");
}

int main(int argc, char **argv)
{
	double threshold = argc > 1 ? atof(argv[1]) : 40.0;
	double hyst      = argc > 2 ? atof(argv[2]) : 2.0;
	int period       = argc > 3 ? atoi(argv[3]) : 2;
	char path[256];
	int fan = -1;
	long mdeg;

	if (find_sensor(path, sizeof(path))) {
		fprintf(stderr, "tempmon: %s sensor not found (driver loaded?)\n",
			SENSOR_NAME);
		return 1;
	}
	printf("tempmon: sensor %s, threshold %.1f C, hysteresis %.1f C\n",
	       path, threshold, hyst);

	for (;;) {
		if (read_temp(path, &mdeg)) {
			fprintf(stderr, "tempmon: read error\n");
		} else {
			double t = mdeg / 1000.0;
			int want = fan;

			printf("temperature: %.2f C\n", t);
			if (t >= threshold)
				want = 1;
			else if (t <= threshold - hyst)
				want = 0;
			if (want != fan && want != -1) {
				fan = want;
				set_fan(fan);
			}
		}
		fflush(stdout);
		sleep(period);
	}
	return 0;
}
