# LPS25H temperature driver

- lps25h.ko   : I2C driver (i2c-1, addr 0x5c, WHO_AM_I 0xBD). Powers the sensor
                (CTRL_REG1 = 0x94 : PD=1, ODR=1 Hz, BDU=1), reads TEMP_OUT_L/H
                (0x2B/0x2C), T = 42.5 + raw/480 degC. Exposes /dev/lps25h
                (misc device), read returns the temperature in milli-degC.
- lps25h.dtbo : overlay declaring the sensor on &i2c1 @0x5c (compatible "waddah,lps25h").
- lps25h_app  : user-space application (future fan controller). Reads /dev/lps25h,
                prints the temperature and the fan decision.
                Usage: lps25h_app [threshold_degC] [count]   (count 0 = forever)

Build (container): make -C /opt/toolchain SRCDIR=$PWD
                   arm-buildroot-linux-gnueabihf-gcc -O2 -Wall -o lps25h_app lps25h_app.c

Installed on the board:
  /lib/modules/$(uname -r)/extra/lps25h.ko + /etc/modules-load.d/lps25h.conf
  /boot/overlays/lps25h.dtbo + "dtoverlay=lps25h" in /boot/config.txt
  /usr/bin/lps25h_app
Standard interface (hwmon):
  The driver also registers a hwmon device named "lps25h":
  /sys/class/hwmon/hwmonX/temp1_input (milli-degC), so any standard tool
  (lm-sensors, fancontrol) or the future fan controller can read it without
  knowing the sensor. lps25h_app looks for the hwmon device by name and
  falls back to /dev/lps25h. Sensor driver (kernel) and fan policy
  (user space) are split.
Ambient temperature correction (user space only, driver unchanged):
  The LPS25H die is heated by the Raspberry Pi CPU under the Sense HAT
  (sensor ~35 C, CPU ~50 C, room ~24 C). lps25h_app reads the CPU
  temperature from hwmon "cpu_thermal" and estimates:
    T_ambient = T_sensor - (T_cpu - T_sensor) / factor   (factor = 1.5, empirical)
  Fan: ON when T_ambient > threshold, OFF when T_ambient < threshold - 1 C.
  Usage: lps25h_app [threshold_degC] [count] [factor]   (factor 0 = raw value)
