# LPS25H driver installation (Raspberry Pi 3, kernel 6.12.61-v7)

Sensor: LPS25H on I2C1 (GPIO2/GPIO3), address 0x5C, WHO_AM_I = 0xBD.
Interface: /dev/lps25h, one measurement per open/read, value in millidegrees Celsius.
User application: lps25h_app [count] (future fan controller goes here, not in the driver).

On the board:

    mkdir -p /lib/modules/$(uname -r)/extra
    cp lps25h.ko /lib/modules/$(uname -r)/extra/
    depmod -a
    mount /dev/mmcblk0p1 /mnt/boot
    cp lps25h.dtbo /mnt/boot/overlays/
    echo "dtoverlay=lps25h" >> /mnt/boot/config.txt
    mkdir -p /lib/firmware && cp lps25h.dtbo /lib/firmware/
    cp lps25h_app /usr/bin/
    cp S90lps25h /etc/init.d/ && chmod +x /etc/init.d/S90lps25h
    sync && reboot

After reboot: lsmod | grep lps25h ; lps25h_app 3

## hwmon interface (lm-sensors / fancontrol)

The driver also registers a hwmon device named "lps25h":
/sys/class/hwmon/hwmonX/temp1_input (millidegrees Celsius).
The hwmonX index can change at each boot (seen: hwmon2 then hwmon1),
so fancontrol must identify the sensor with DEVNAME=...=lps25h.

    sensors        -> lps25h-i2c-1-5c  temp1: +40.9 C

The future fan controller is the standard "fancontrol" daemon (lm-sensors,
installed in the image). It reads temp1_input of the lps25h hwmon device and
drives pwm1 of a fan hwmon device (pwm-fan or gpio-fan overlay), so the
sensor driver and the fan driver stay independent.
