# Hardware Tests

This directory contains test programs used during development.

- test_gps.c - GPS position test.
- test_keypad.c - Direct GPIO keypad test.
- test_keypad_module.c - Keypad module test.
- test_sos_button.c - Physical SOS button test.
- test_inputs.c - Combined keypad and SOS button test.
- test_lcd.c - I2C LCD test.
- test_led.c - LED test.
- test_uart.c - UART loopback test.

## Build

The tests can be built separately using the Raspberry Pi cross compiler.

Example:

```bash
RPI_CC=$HOME/rpi-buildroot-2026.08/output/host/bin/aarch64-linux-gcc

mkdir -p bin/rpi

$RPI_CC -Wall -Iinc tests/test_uart.c src/uart.c -o bin/rpi/test_uart
```

Copy the test program to the Raspberry Pi and run it there.

Stop the RescueLink service before running tests that use the same GPIO or UART resources.

The GPS test requires gpsd to be running.
The UART test requires a loopback connection.
