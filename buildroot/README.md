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

The patch does not include build output or downloaded packages.

## Apply Patch

Extract the original Buildroot archive.

Enter the extracted Buildroot directory and apply the patch:

```bash
git apply /path/to/RescueLink/buildroot/rescuelink.patch
```

Load the RescueLink configuration:

```bash
make rescuelink_raspberrypi5_defconfig
```

Build the image:

```bash
make
```

The generated image is available in output/images.

## Startup Scripts

S50gpsd starts the GPS service.

S60rescuelink starts the Emergency Station using UART communication.

The scripts identify the USB devices by their physical USB paths.

- GPS: USB path 3-2.
- LoRa: USB path 1-2.

If the devices are connected to different USB ports, update USB_PORT in the corresponding script.

The RescueLink executables must be cross-compiled and installed in /root/rescuelink-test before starting the application.
