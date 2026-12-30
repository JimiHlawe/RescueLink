# RescueLink

Final project - Embedded Linux Bootcamp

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
- Automatic installation and startup on Raspberry Pi.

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

## Raspberry Pi Installation

Follow the instructions in [buildroot/README.md](buildroot/README.md).

The Buildroot package automatically builds and installs RescueLink.

GPSD and RescueLink start automatically on boot with the hardware connected.

The data directory and next_id file are created if needed.

## Run Control Center

Build the VM programs from the project directory:

```bash
make
```

### LoRa Communication

Connect the second LoRa module to the Linux VM.

Run the GUI:

```bash
python3 rescue_gui.py --uart /dev/ttyUSB0
```

Change the UART device path if needed.

### FIFO Communication

The system can also be tested without LoRa or Raspberry Pi.

In the first terminal, run the GUI:

```bash
python3 rescue_gui.py
```

In a second terminal, from the project directory, run the emergency station:

```bash
./bin/rescuelinkd > /tmp/rescuelink-type-test/sos \
                  < /tmp/rescuelink-type-test/ack
```

Use the keyboard to control the station.
Press s and Enter to send an SOS.

The VM version uses mock GPS and keyboard input instead of physical hardware.

The GUI requires Python 3 with Tkinter.
LoRa communication also requires access to the serial device.

## Development

For manual Raspberry Pi cross-compilation:

```bash
make rpi
```

The compiler path can be changed using RPI_CC.

Manual cross-compilation is not required when using the Buildroot package.

## Testing

The tests directory contains individual hardware test programs.

See [tests/README.md](tests/README.md) for more information.
