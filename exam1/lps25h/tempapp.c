#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* usage: tempapp [period_s]   (no argument = single reading)
 * Uses only the standard hwmon interface: /sys/class/hwmon/hwmonX/temp1_input
 */

/* find the hwmonX directory whose "name" is "lps25h" */
static int find_sensor(char *path, size_t size)
{
	char file[96], name[32];
	int i;

	for (i = 0; i < 32; i++) {
		FILE *f;

		snprintf(file, sizeof(file), "/sys/class/hwmon/hwmon%d/name", i);
		f = fopen(file, "r");
		if (!f)
			continue;
		if (fgets(name, sizeof(name), f)) {
			name[strcspn(name, "\n")] = '\0';
			if (strcmp(name, "lps25h") == 0) {
				fclose(f);
				snprintf(path, size,
					 "/sys/class/hwmon/hwmon%d/temp1_input", i);
				return 0;
			}
		}
		fclose(f);
	}
	return -1;
}

int main(int argc, char **argv)
{
	char path[96];
	int period = (argc > 1) ? atoi(argv[1]) : 0;

	if (find_sensor(path, sizeof(path)) < 0) {
		fprintf(stderr, "tempapp: no hwmon sensor named lps25h\n");
		return 1;
	}

	do {
		long m;
		FILE *f = fopen(path, "r");

		if (!f) {
			perror(path);
			return 1;
		}
		if (fscanf(f, "%ld", &m) != 1) {
			fclose(f);
			fprintf(stderr, "tempapp: read error on %s\n", path);
			return 1;
		}
		fclose(f);

		printf("Temperature: %s%ld.%02ld C (%s)\n", m < 0 ? "-" : "",
		       labs(m) / 1000, (labs(m) % 1000) / 10, path);
		fflush(stdout);
		if (period)
			sleep(period);
	} while (period);

	return 0;
}
