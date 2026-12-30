# Buildroot Patch

## Base Version

The patch is based on the original Buildroot archive provided during the Embedded Linux Bootcamp:

rpi-buildroot-2026.08.tar.gz

SHA256:

```text
ac5813e8a37d790b133d99f26436c975494b2689a2a8b97deb5a8b9d719325a1
```

## Patch Contents

- RescueLink defconfig and kernel configuration.
- GPIO, I2C and USB serial support.
- GPSD and Dropbear packages.
- GPS and RescueLink startup scripts.
- RescueLink package for automatic compilation and installation.

The patch does not include build output or downloaded packages.

## Installation

Run the following commands from the directory containing the original Buildroot archive:

```bash
git clone https://github.com/JimiHlawe/RescueLink.git rescuelink
tar -xzf rpi-buildroot-2026.08.tar.gz
cd rpi-buildroot-2026.08
git apply ../rescuelink/buildroot/rescuelink.patch
make rescuelink_raspberrypi5_defconfig
make
```

Flash `output/images/sdcard.img` to an SD card and boot the Raspberry Pi 5 with the hardware connected.

## Startup

The RescueLink package installs the programs in /root/rescuelink-test.

GPSD and RescueLink start automatically using the following scripts:

- S50gpsd
- S60rescuelink

The data directory and next_id file are created if needed.

## USB Connections

The startup scripts use the following USB paths:

- GPS (CP2102): USB path 3-2.
- LoRa (CH341): USB path 1-2.
