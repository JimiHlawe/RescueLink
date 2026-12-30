# Buildroot Patch

## Base Version

The patch is based on the original Buildroot package provided during the Embedded Linux Bootcamp:

rpi-buildroot-2026.08.tar.gz

SHA256:

```text
ac5813e8a37d790b133d99f26436c975494b2689a2a8b97deb5a8b9d719325a1
```

## Patch Contents

rescuelink.patch adds:

- RescueLink Raspberry Pi 5 defconfig.
- Linux kernel configuration fragment.
- I2C support for the LCD.
- USB serial drivers for GPS and LoRa.
- gpsd and Dropbear packages.
- GPS and RescueLink startup scripts.
- I2C module loading configuration.
- RescueLink Buildroot package.
- Automatic application compilation and installation.

The patch does not include build output or downloaded packages.

## Installation

From the directory containing the original Buildroot archive,
clone the RescueLink repository:

```bash
git clone https://github.com/JimiHlawe/RescueLink.git rescuelink
```

Extract the original Buildroot archive:

```bash
tar -xzf rpi-buildroot-2026.08.tar.gz
```

Enter the Buildroot directory:

```bash
cd rpi-buildroot-2026.08
```

Apply the patch:

```bash
git apply ../rescuelink/buildroot/rescuelink.patch
```

Load the RescueLink configuration:

```bash
make rescuelink_raspberrypi5_defconfig
```

Build the image:

```bash
make
```

The local RescueLink source directory is used by the Buildroot package.

If the project is stored in a different directory, specify its path:

```bash
make RESCUELINK_SITE=/path/to/rescuelink
```

The generated SD card image is:

```text
output/images/sdcard.img
```

Flash the image to an SD card and boot the Raspberry Pi 5
with the required hardware connected.

## Startup

The RescueLink package installs rescuelinkd and uart_run
in /root/rescuelink-test.

S50gpsd starts the GPS service.

S60rescuelink starts the Emergency Station using UART communication.

The data directory and next_id file are created automatically
if they do not already exist.

The services start automatically on boot.

## USB Connections

The startup scripts identify the USB devices by their physical USB paths.

- GPS (CP2102): USB path 3-2.
- LoRa (CH341): USB path 1-2.

Connect the devices to the corresponding USB ports.

If different USB ports are used, update USB_PORT in the
corresponding startup script and rebuild the image.

## Build Validation

- Patch application verified against the original Git baseline.
- RescueLink package compilation completed successfully.
- Application installation verified.
- SD card image generated successfully.

The hardware was tested using the previous manual installation.
The new automatically generated image has not yet been boot-tested.
