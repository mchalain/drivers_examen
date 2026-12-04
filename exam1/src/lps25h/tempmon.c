#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <glob.h>

#define FAN_ON_MDEG 30000	/* seuil de démonstration : 30 °C */

/* Cherche le hwmon nommé "lps25h" et construit le chemin de temp1_input */
static int find_sensor(char *path, size_t len)
{
	glob_t g;
	int ret = -1;

	if (glob("/sys/class/hwmon/hwmon*/name", 0, NULL, &g))
		return -1;
	for (size_t i = 0; i < g.gl_pathc && ret; i++) {
		char name[32] = "";
		FILE *f = fopen(g.gl_pathv[i], "r");

		if (!f)
			continue;
		if (fgets(name, sizeof(name), f) && !strncmp(name, "lps25h", 6)) {
			snprintf(path, len, "%.*stemp1_input",
				 (int)(strlen(g.gl_pathv[i]) - 4), g.gl_pathv[i]);
			ret = 0;
		}
		fclose(f);
	}
	globfree(&g);
	return ret;
}

int main(void)
{
	char path[256];

	if (find_sensor(path, sizeof(path))) {
		fprintf(stderr, "lps25h sensor not found\n");
		return 1;
	}
	for (;;) {
		long mdeg;
		FILE *f = fopen(path, "r");

		if (!f || fscanf(f, "%ld", &mdeg) != 1) {
			perror("read temperature");
			return 1;
		}
		fclose(f);
		printf("Temperature: %.2f C -> fan %s\n", mdeg / 1000.0,
		       mdeg >= FAN_ON_MDEG ? "ON" : "OFF");
		fflush(stdout);
		sleep(2);
	}
	return 0;
}
