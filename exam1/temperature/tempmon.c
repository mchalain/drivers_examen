/*
 * tempmon: userspace application, separated from the sensor driver.
 * Reads /dev/lps25h (milli-degrees C) and decides the fan state with
 * a hysteresis. The future fan controller will be plugged in set_fan().
 *
 * usage: tempmon [device] [temp_on_C] [temp_off_C]
 */
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static volatile sig_atomic_t running = 1;

static void on_signal(int sig)
{
	(void)sig;
	running = 0;
}

static int read_temp(const char *path, long *mdegc)
{
	char buf[32];
	ssize_t n;
	int fd = open(path, O_RDONLY);

	if (fd < 0)
		return -1;
	n = read(fd, buf, sizeof(buf) - 1);
	close(fd);
	if (n <= 0)
		return -1;
	buf[n] = '\0';
	*mdegc = strtol(buf, NULL, 10);
	return 0;
}

static void set_fan(int on)
{
	/* TODO: future fan controller (GPIO / PWM ...) */
	printf("fan %s\n", on ? "ON" : "OFF");
	fflush(stdout);
}

int main(int argc, char **argv)
{
	const char *dev = argc > 1 ? argv[1] : "/dev/lps25h";
	long on = (argc > 2 ? atol(argv[2]) : 35) * 1000;
	long off = (argc > 3 ? atol(argv[3]) : 32) * 1000;
	int fan = 0;
	long t;

	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);

	while (running) {
		if (read_temp(dev, &t) < 0) {
			perror(dev);
		} else {
			printf("temperature: %.3f C\n", t / 1000.0);
			fflush(stdout);
			if (!fan && t >= on) {
				fan = 1;
				set_fan(fan);
			} else if (fan && t <= off) {
				fan = 0;
				set_fan(fan);
			}
		}
		sleep(1);
	}
	return 0;
}
