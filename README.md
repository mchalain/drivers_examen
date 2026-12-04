Yacine AMARA
04/12/2026
# Linux Drivers Exam

This repository contains the exams about Linux driver development.

## Process

1. Fork this repository into your GitHub account.
1. Clone your repository onto your PC.
1. Create a new branch named "answers/\<your name\>".
1. Fill in the "candidate.md" file with your name and the current date.
1. Add and commit the change.
1. Select the directory indicated by the examiner.
1. Answer the questions as requested in the "exam.md" file.
1. Commit after answering each question at least.
1. Push your branch to your GitHub repository. You can do this several times during the exam (it is safer).

## Installation

**The candidate's PC must run any Linux distribution with the Docker tools installed.**

### Install the toolchain

Download the toolchain [archive](https://github.com/mchalain/br_training/releases/download/training-2026/arm-buildroot-linux-gnueabihf_sdk-buildroot.tar.gz).

```shell
wget https://github.com/mchalain/br_training/releases/download/training-2026/arm-buildroot-linux-gnueabihf_sdk-buildroot.tar.gz
```

Untar the archive in this directory.

```shell
tar -xf ./arm-buildroot-linux-gnueabihf_sdk-buildroot.tar.gz
```

### Prepare the exam directory

Move into the exam directory.

```shell
cd exam<the selected exam>
```

Download the [Docker script](https://github.com/mchalain/br_training/releases/download/training-2026/docker.sh)

```shell
wget https://github.com/mchalain/br_training/releases/download/training-2026/docker.sh
chmod a+x docker.sh
```

Open a second terminal in the same directory, and start the Docker container.

```shell
./docker.sh ./arm-buildroot-linux-gnueabihf_sdk-buildroot
```

### Work inside the docker's container

The "src/Makefile" provides enought rules to build the drivers.

You can write your code directly inside the *src* directory and create a *git tag* for each answer,
or to copy the directory, and work in this directory.

You need to create for each project a *Kbuild* file containing the variables.

```Makefile
obj-m+=<my driver name>.o
dtbo-y+=<my device name>.dtbo
```

You can add any number of entry to this file.

```Makefile
obj-m+=<my driver1 name>.o
obj-m+=<my driver2 name>.o
obj-m+=<my driver3 name>.o
```

The command to build a driver is:

```shell
cd src
make -C /opt/toolchain SRCDIR=$PWD
```

The docker contains scp to send files on the board, as the board's scp command is an old version you should use the following command:

```shell
scp -O *.ko *.dtbo root@192.168.176.254:~
```

Do not use any other toolchain, otherwise your answers will be wrong. I can check the toolchain from your answers.

### Prepare your Raspberry Pi

Download the [Raspberry Pi image](https://github.com/mchalain/br_training/releases/download/training-2026/training_rpi3.img).

```shell
wget https://github.com/mchalain/br_training/releases/download/training-2026/training_rpi3.img
```

Insert a µSD card into your PC, check the device name, and unmount any existing partitions.

```shell
sudo dmesg
mount
umount /media/user/bootfs
umount /media/user/rootfs
```

Flash the new image onto the µSD card.

```shell
sudo dd if=./training_rpi3.img of=<the device path> bs=1M
```

Insert the µSD card into the Raspberry Pi, then plug in the network cable and the power cable.

The Raspberry Pi image is built for this exam; any other image may not work with the toolchain.

## Connecting to the Raspberry Pi

The user on the OS image is "root" and the password is "training".

### WIFI Hotspot

The system is configurated to provide a Wifi hotspot. The SSID is *training* and the password is *training*.

### SSH connection on Hotspot

The DHCP server on the hotspot is configurated to give you an address. You must connect directly to the board with:

```shell
ssh root@192.168.176.254
```

### SSH connection on wire network

The DHCP server should be configured to assign a specific address to your board, based on its MAC address.

```shell
ssh root@192.168.140.170
```

### Serial (TTL) connection

You must know how to connect the TTL-to-USB converter to the Raspberry Pi. On the PC, a new USB device must appear as "/dev/ttyUSB0" or "/dev/ttyACM0".

Install the serial terminal tool.

```shell
sudo apt install minicom
```

Open the terminal on the USB device.

```shell
sudo minicom -D /dev/ttyUSB0
```
