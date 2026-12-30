# Source Files

This directory contains the C source code of RescueLink.

- rescuelinkd.c - Emergency Station main program.
- rescue_center.c - Control Center main program.
- communication.c - SOS and ACK communication.
- storage.c - Message storage and duplicate detection.
- sos.c - SOS process, threads and retry mechanism.
- station_ui.c - Emergency Station menu and input handling.
- gps.c - GPS communication using libgps.
- gps_mock.c - GPS mock for VM testing.
- keypad.c - Physical keypad.
- keypad_mock.c - Keyboard input for VM testing.
- sos_button.c - Physical SOS button.
- lcd.c - I2C LCD.
- led.c - Status LED.
- uart.c - UART configuration.
- uart_run.c - Redirect program input and output to UART.
