#!/bin/sh
# A lancer sur le Raspberry Pi, dans le dossier qui contient
# lps25h.ko, lps25h.dtbo, tempmon et S12lps25h.
set -e

KVER=$(uname -r)

mkdir -p /lib/modules/"$KVER"/extra
cp lps25h.ko /lib/modules/"$KVER"/extra/lps25h.ko
depmod -a

mkdir -p /usr/share/lps25h
cp lps25h.dtbo /usr/share/lps25h/lps25h.dtbo

cp tempmon /usr/bin/tempmon
chmod 755 /usr/bin/tempmon

mkdir -p /etc/modules-load.d
echo lps25h > /etc/modules-load.d/lps25h.conf

cp S12lps25h /etc/init.d/S12lps25h
chmod 755 /etc/init.d/S12lps25h

echo "Installation terminee"