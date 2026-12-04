#!/bin/sh
# External application: reads the hwmon temperature and decides on the fan.
THRESHOLD=30000   # 30 degC in millidegrees
for h in /sys/class/hwmon/hwmon*; do
	[ "$(cat $h/name)" = "lps25h" ] && HWMON=$h
done
[ -n "$HWMON" ] || { echo "lps25h hwmon not found"; exit 1; }
while true; do
	T=$(cat $HWMON/temp1_input)
	if [ "$T" -gt "$THRESHOLD" ]; then
		echo "T=$T mdegC : FAN ON"
	else
		echo "T=$T mdegC : FAN OFF"
	fi
	sleep 1
done
