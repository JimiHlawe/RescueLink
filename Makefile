# Compilers for VM and Raspberry Pi
CC = gcc
RPI_CC = $(HOME)/rpi-buildroot-2026.08/output/host/bin/aarch64-linux-gcc

CFLAGS = -Wall -Wextra -g -Iinc

# Shared source files
COMMON = src/storage.c src/communication.c

# Emergency station source files
STATION_COMMON = $(COMMON) src/station_ui.c src/sos.c src/lcd.c src/led.c

# Header dependencies
HEADERS = inc/protocol.h inc/storage.h inc/communication.h
STATION_HEADERS = $(HEADERS) inc/gps_module.h inc/keypad.h inc/sos_button.h inc/lcd.h inc/led.h inc/station_ui.h inc/sos.h

# Build for VM
all: init-data bin/rescuelinkd bin/rescue_center bin/uart_run

# Initialize VM data files if needed
init-data:
	mkdir -p data
	test -f data/next_id || echo 1 > data/next_id

bin/rescuelinkd: src/rescuelinkd.c src/gps_mock.c src/keypad_mock.c $(STATION_COMMON) $(STATION_HEADERS)
	mkdir -p bin
	$(CC) $(CFLAGS) -pthread src/rescuelinkd.c src/gps_mock.c src/keypad_mock.c $(STATION_COMMON) -o $@

bin/rescue_center: src/rescue_center.c $(COMMON) $(HEADERS)
	mkdir -p bin
	$(CC) $(CFLAGS) src/rescue_center.c $(COMMON) -o $@

bin/uart_run: src/uart_run.c src/uart.c inc/uart.h
	mkdir -p bin
	$(CC) $(CFLAGS) src/uart_run.c src/uart.c -o $@

# Build for Raspberry Pi
rpi: bin/rpi/rescuelinkd bin/rpi/uart_run

bin/rpi/rescuelinkd: src/rescuelinkd.c src/gps.c src/keypad.c src/sos_button.c $(STATION_COMMON) $(STATION_HEADERS)
	mkdir -p bin/rpi
	$(RPI_CC) $(CFLAGS) -DRESCUELINK_RPI -pthread src/rescuelinkd.c src/gps.c src/keypad.c src/sos_button.c $(STATION_COMMON) -o $@ -lgps -lgpiod -lm

bin/rpi/uart_run: src/uart_run.c src/uart.c inc/uart.h
	mkdir -p bin/rpi
	$(RPI_CC) $(CFLAGS) src/uart_run.c src/uart.c -o $@

# Remove compiled programs
clean:
	rm -f bin/rescuelinkd bin/rescue_center bin/uart_run
	rm -f bin/rpi/rescuelinkd bin/rpi/uart_run

.PHONY: all rpi clean init-data
