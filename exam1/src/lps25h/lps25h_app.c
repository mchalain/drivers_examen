#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/*
 * Future fan controller (user space). The kernel driver only reports the
 * physical value; the control policy lives here.
 *
 * Sensor : hwmon "lps25h" temp1_input (fallback /dev/lps25h), milli-degC
 * CPU    : hwmon "cpu_thermal" temp1_input (fallback thermal_zone0)
 *
 * The LPS25H die is heated by the Raspberry Pi CPU under the Sense HAT:
 *   T_ambient = T_sensor - (T_cpu - T_sensor) / factor
 * factor is empirical (calibrate with a reference thermometer).
 *
 * Fan: ON when T_ambient > threshold, OFF when T_ambient < threshold - 1 C
 *
 * Usage: lps25h_app [threshold_degC] [count] [factor]
 *        defaults: 30.0, 0 (forever), 1.5 (0 = no compensation)
 */

#define HYSTERESIS 1.0

static int find_hwmon(const char *want, char *path, size_t size)
{
    char name_path[64], name[32];
    int i;

    for (i = 0; i < 16; i++) {
        FILE *f;

        snprintf(name_path, sizeof(name_path), "/sys/class/hwmon/hwmon%d/name", i);
        f = fopen(name_path, "r");
        if (!f)
            continue;
        if (fgets(name, sizeof(name), f)) {
            name[strcspn(name, "\n")] = '\0';
            if (strcmp(name, want) == 0) {
                fclose(f);
                snprintf(path, size, "/sys/class/hwmon/hwmon%d/temp1_input", i);
                return 0;
            }
        }
        fclose(f);
    }
    return -1;
}

static int read_mdeg(const char *path, int *mdeg)
{
    FILE *f = fopen(path, "r");
    int ok;

    if (!f)
        return -1;
    ok = fscanf(f, "%d", mdeg) == 1;
    fclose(f);
    return ok ? 0 : -1;
}

int main(int argc, char **argv)
{
    double thr = argc > 1 ? atof(argv[1]) : 30.0;
    int count = argc > 2 ? atoi(argv[2]) : 0;
    double factor = argc > 3 ? atof(argv[3]) : 1.5;
    char sensor_path[64] = "/dev/lps25h";
    char cpu_path[64] = "/sys/class/thermal/thermal_zone0/temp";
    int fan = 0, i;

    find_hwmon("lps25h", sensor_path, sizeof(sensor_path));
    find_hwmon("cpu_thermal", cpu_path, sizeof(cpu_path));
    printf("sensor: %s\ncpu   : %s\nfactor: %.2f, threshold: %.1f C, hysteresis: %.1f C\n",
           sensor_path, cpu_path, factor, thr, HYSTERESIS);

    for (i = 0; count == 0 || i < count; i++) {
        int s, c;
        double ts, ta;

        if (read_mdeg(sensor_path, &s)) {
            perror(sensor_path);
            return 1;
        }
        ts = s / 1000.0;
        ta = ts;

        if (factor > 0 && read_mdeg(cpu_path, &c) == 0) {
            double tc = c / 1000.0;

            ta = ts - (tc - ts) / factor;
            printf("sensor %.2f C, cpu %.2f C -> ambient %.2f C", ts, tc, ta);
        } else {
            printf("sensor %.2f C (no compensation)", ts);
        }

        if (!fan && ta > thr)
            fan = 1;
        else if (fan && ta < thr - HYSTERESIS)
            fan = 0;

        printf(" -> fan %s\n", fan ? "ON" : "OFF");
        fflush(stdout);
        sleep(1);
    }
    return 0;
}
