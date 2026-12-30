# RescueLink

Final project - Embedded Linux Bootcamp

Student: Jimi Hlawe

RescueLink is an emergency communication system based on Raspberry Pi 5 and LoRa.

The system has two parts:

- Emergency Station running on Raspberry Pi 5 with Buildroot.
- Control Center running on a Linux VM.

## Features

- SOS button and 2x2 keypad.
- Emergency type and number of people selection.
- LCD display and status LED.
- GPS position using gpsd.
- Two-way LoRa communication.
- ACK, timeout and retry mechanism.
- Pending message recovery after reboot.
- Duplicate message detection.
- Control Center GUI.
- Automatic startup on Raspberry Pi.

## Project Structure

- src - C source files.
- inc - Header files.
- tests - Hardware test programs.
- buildroot - Buildroot patch and instructions.
- rescue_gui.py - Control Center GUI.
- Makefile - VM and Raspberry Pi build commands.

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

## Build

Build for Linux VM:

```bash
make
```

Build for Raspberry Pi:

```bash
make rpi
```

The Raspberry Pi build uses the Buildroot cross compiler.
The compiler path can be changed using RPI_CC.

## Raspberry Pi Installation

First prepare the Buildroot image using the instructions in buildroot/README.md.

Compile the Raspberry Pi programs and copy rescuelinkd and uart_run to:

```text
/root/rescuelink-test/
```

Create the data directory on the Raspberry Pi:

```bash
mkdir -p /root/rescuelink-test/data

if [ ! -f /root/rescuelink-test/data/next_id ]; then
    echo 1 > /root/rescuelink-test/data/next_id
fi
```

Do not reset next_id on an existing installation.

Start the services:

```bash
/etc/init.d/S50gpsd start
/etc/init.d/S60rescuelink start
```

The services also start automatically on boot after installation.

## Run Control Center

Connect the second LoRa module to the Linux VM.

Build the programs:

```bash
make
```

Run the GUI:

```bash
python3 rescue_gui.py --uart /dev/ttyUSB0
```

Change the UART device path if needed.

The GUI requires Python 3 with Tkinter and access to the serial device.

## Test Without LoRa

The GUI also supports FIFO communication for development testing:

```bash
python3 rescue_gui.py
```

The VM version uses mock GPS and keyboard input instead of physical hardware.

## Testing

The tests directory contains individual hardware test programs.
See tests/README.md for more information.
