
BUILDROOT_OUTPUT ?= $(HOME)/Desktop/final-project-buildroot-output
CROSS_COMPILE ?= $(BUILDROOT_OUTPUT)/host/bin/aarch64-buildroot-linux-gnu-

HOST_CC ?= gcc
TARGET_CC = $(CROSS_COMPILE)gcc

CFLAGS = -Wall -Wextra -O2 -std=c11

.PHONY: all host target clean

all: host

# Native Ubuntu executables
host: server client

server: server.c
	$(HOST_CC) $(CFLAGS) -o $@ $<

client: client.c
	$(HOST_CC) $(CFLAGS) -o $@ $<

# Raspberry Pi ARM64 executables
target: server_arm64 client_arm64

server_arm64: server.c
	$(TARGET_CC) $(CFLAGS) -o $@ $<

client_arm64: client.c
	$(TARGET_CC) $(CFLAGS) -o $@ $<

# Remove generated executables
clean:
	rm -f server client server_arm64 client_arm64

