// SPDX-License-Identifier: GPL-2.0
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <glob.h>

static int find_temp_file(char *path, size_t len)
{
	glob_t g;
	char name[64];
	int found = -1;
	size_t i;

	if (glob("/sys/class/hwmon/hwmon*/name", 0, NULL, &g))
		return -1;
	for (i = 0; i < g.gl_pathc && found < 0; i++) {
		FILE *f = fopen(g.gl_pathv[i], "r");

		if (!f)
			continue;
		if (fgets(name, sizeof(name), f) && !strncmp(name, "lps25h", 6)) {
			snprintf(path, len, "%.*stemp1_input",
				 (int)(strlen(g.gl_pathv[i]) - 4),
				 g.gl_pathv[i]);
			found = 0;
		}
		fclose(f);
	}
	globfree(&g);
	return found;
}

int main(int argc, char **argv)
{
	double threshold = argc > 1 ? atof(argv[1]) : 30.0;
	int count = argc > 2 ? atoi(argv[2]) : 0;
	char path[256];
	int n = 0;

	if (find_temp_file(path, sizeof(path))) {
		fprintf(stderr, "capteur lps25h introuvable (driver charge ?)\n");
		return 1;
	}

	while (count == 0 || n++ < count) {
		long mdeg;
		FILE *f = fopen(path, "r");

		if (!f || fscanf(f, "%ld", &mdeg) != 1) {
			perror("lecture temperature");
			if (f)
				fclose(f);
			return 1;
		}
		fclose(f);

		printf("Temperature: %.2f C%s\n", mdeg / 1000.0,
		       mdeg / 1000.0 > threshold ? "  -> ALERTE (seuil depasse)" : "");
		fflush(stdout);
		sleep(1);
	}
	return 0;
}