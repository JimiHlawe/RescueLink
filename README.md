# RescueLink

Final project - Embedded Linux Bootcamp

RescueLink is an emergency communication system based on Raspberry Pi 5 and LoRa.

The system has two parts:

- Emergency Station running on Raspberry Pi 5 with Buildroot.
- Control Center running on a Linux VM.

## Features

- SOS button and emergency information selection using a keypad.
- GPS position, LCD display and status LED.
- Two-way LoRa communication.
- ACK, timeout and retry mechanism.
- Pending message recovery after reboot.
- Duplicate message detection.
- Control Center GUI.
- Automatic startup on Raspberry Pi.

## Run on Linux VM

No Buildroot or hardware is needed for FIFO testing.

Install the required packages if needed (Oracle Linux):

```bash
sudo dnf install git gcc make python3 python3-tkinter
```

Clone and build the project:

```bash
git clone https://github.com/JimiHlawe/RescueLink.git rescuelink
cd rescuelink
make
```

### FIFO Communication (Without Hardware)

In the first terminal, run the GUI:

```bash
python3 rescue_gui.py
```

In a second terminal, from the project directory, run the emergency station:

```bash
./bin/rescuelinkd > /tmp/rescuelink-type-test/sos \
                  < /tmp/rescuelink-type-test/ack
```

Press s and Enter to send an SOS.

The VM version uses mock GPS and keyboard input instead of physical hardware.

### LoRa Communication

Connect the second LoRa module to the Linux VM and run:

```bash
python3 rescue_gui.py --uart /dev/ttyUSB0
```

Change the UART device path if needed.

If serial device access is denied, run:

```bash
sudo usermod -aG dialout $USER
newgrp dialout
```

Then run the GUI again.

The Raspberry Pi station must be running.

## Raspberry Pi Image Build

Buildroot is only required for building the Raspberry Pi image.

The patch and installation instructions are available in:

[RescueLink-Buildroot](https://github.com/JimiHlawe/RescueLink-Buildroot)

The Buildroot package automatically builds and installs RescueLink.

GPSD and RescueLink start automatically on boot with the hardware connected.

## Hardware

- Raspberry Pi 5.
- 2x2 keypad.
- SOS push button.
- 16x2 I2C LCD.
- Status LED.
- L76X GPS module.
- Two LR03 LoRa modules.

GPIO connections (BCM numbering):

- Keypad rows: GPIO 22, 23.
- Keypad columns: GPIO 17, 27.
- SOS button: GPIO 24.
- LED: GPIO 26.
- LCD: I2C bus 1, address 0x3E.

## Project Structure

- src - C source files.
- inc - Header files.
- tests - Hardware test programs.
- rescue_gui.py - Control Center GUI.
- Makefile - Build commands.

## Testing

See [tests/README.md](tests/README.md) for hardware test programs.
