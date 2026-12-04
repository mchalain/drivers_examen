/*
 * fanctl : user space fan controller.
 *
 * Finds the temperature sensor through the standard hwmon interface
 * (/sys/class/hwmon/hwmonX/name == "lps25h") and reads temp1_input
 * (milli-degC). The fan policy is here, not in the driver: changing
 * the sensor only means changing SENSOR_NAME.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>

#define HWMON_DIR	"/sys/class/hwmon"
#define SENSOR_NAME	"lps25h"
#define FAN_ON_MC	25000	/* fan on above 25.0 C  */
#define FAN_OFF_MC	23000	/* fan off below 23.0 C */

static int find_sensor(char *path, size_t len)
{
	DIR *d = opendir(HWMON_DIR);
	struct dirent *e;
	char name[64], file[300];
	FILE *f;

	if (!d) {
		perror(HWMON_DIR);
		return -1;
	}
	while ((e = readdir(d))) {
		if (strncmp(e->d_name, "hwmon", 5))
			continue;
		snprintf(file, sizeof(file), HWMON_DIR "/%s/name", e->d_name);
		f = fopen(file, "r");
		if (!f)
			continue;
		if (fgets(name, sizeof(name), f) &&
		    !strncmp(name, SENSOR_NAME, strlen(SENSOR_NAME))) {
			fclose(f);
			snprintf(path, len, HWMON_DIR "/%s/temp1_input",
				 e->d_name);
			closedir(d);
			return 0;
		}
		fclose(f);
	}
	closedir(d);
	fprintf(stderr, "sensor '%s' not found in " HWMON_DIR "\n",
		SENSOR_NAME);
	return -1;
}

static int read_temp(const char *path, long *temp_mc)
{
	FILE *f = fopen(path, "r");

	if (!f) {
		perror(path);
		return -1;
	}
	if (fscanf(f, "%ld", temp_mc) != 1) {
		fprintf(stderr, "cannot parse %s\n", path);
		fclose(f);
		return -1;
	}
	fclose(f);
	return 0;
}

int main(int argc, char **argv)
{
	int loops = (argc > 1) ? atoi(argv[1]) : 5;
	char path[300];
	long temp;
	int fan = 0;

	if (find_sensor(path, sizeof(path)))
		return 1;
	printf("sensor: %s\n", path);

	for (int i = 0; i < loops; i++) {
		if (read_temp(path, &temp))
			return 1;

		if (!fan && temp >= FAN_ON_MC)
			fan = 1;
		else if (fan && temp <= FAN_OFF_MC)
			fan = 0;

		printf("temperature %ld.%03ld C -> fan %s\n",
		       temp / 1000, labs(temp % 1000), fan ? "ON" : "OFF");
		fflush(stdout);
		if (i < loops - 1)
			sleep(1);
	}
	return 0;
}
