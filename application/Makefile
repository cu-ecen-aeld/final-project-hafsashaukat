BUILDROOT_OUTPUT ?= $(HOME)/Desktop/final-project-buildroot-output

CROSS_COMPILE ?= $(BUILDROOT_OUTPUT)/host/bin/aarch64-buildroot-linux-gnu-

CC = $(CROSS_COMPILE)gcc
CFLAGS = -Wall -Wextra -O2 -std=c11

TARGET = environmental_monitor
SRC = environmental_monitor.c

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

clean:
	rm -f $(TARGET)
