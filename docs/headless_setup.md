# Raspberry Pi Headless Setup

## Overview

The Environmental Monitoring System uses a custom Buildroot Linux image running on a Raspberry Pi 4 Model B. Wireless connectivity and SSH access allow development and testing without an external monitor, keyboard, or Ethernet connection.

## Wi-Fi Configuration

The Buildroot image includes:

- Raspberry Pi wireless firmware
- WPA Supplicant
- IW wireless configuration tools
- Automatic Wi-Fi initialization through the S40wifi startup script

From the project repository, create the local Wi-Fi configuration:

```bash
BOARD=buildroot/board/raspberrypi4

cp "$BOARD/wpa_supplicant.conf.example" \
   "$BOARD/rootfs_overlay/etc/wpa_supplicant.conf"

vim "$BOARD/rootfs_overlay/etc/wpa_supplicant.conf"

chmod 600 "$BOARD/rootfs_overlay/etc/wpa_supplicant.conf"
```

Replace the placeholder SSID and password with the appropriate network credentials.

## SSH Configuration

Dropbear provides secure remote access using public-key authentication. Password-based SSH authentication is disabled.

Create an SSH key if one does not already exist:

```bash
ssh-keygen -t ed25519
```

Copy the public key into the filesystem overlay:

```bash
mkdir -p "$BOARD/rootfs_overlay/root/.ssh"

cp ~/.ssh/id_ed25519.pub \
   "$BOARD/rootfs_overlay/root/.ssh/authorized_keys"

chmod 700 "$BOARD/rootfs_overlay/root/.ssh"

chmod 600 "$BOARD/rootfs_overlay/root/.ssh/authorized_keys"
```

These local configuration files must be created before building the image because the filesystem permission table references them.

Wi-Fi credentials and local SSH configuration are excluded from version control. The generated SD card image must also be kept private because it contains network credentials.

## Boot and Remote Access

After building the image, flash sdcard.img onto a microSD card using Raspberry Pi Imager.

Insert the microSD card into the Raspberry Pi and connect its power supply. The system automatically attempts to connect to the configured wireless network and starts the Dropbear SSH server.

Determine the assigned IP address through the router's connected devices list and connect using:

```bash
ssh -i ~/.ssh/id_ed25519 root@<RASPBERRY_PI_IP>
```

## Hardware Verification

| Test | Result | Status |
|---|---|---|
| Raspberry Pi identification | Raspberry Pi 4 Model B Rev 1.5 | PASS |
| Linux kernel | 6.1.61-v8 | PASS |
| Processor architecture | aarch64 | PASS |
| System hostname | environmental-monitor | PASS |
| Wireless connectivity | wlan0 operational | PASS |
| SSH public-key authentication | Successful | PASS |
| I2C interface | /dev/i2c-1 | PASS |
| BME280 I2C address | 0x76 | PASS |
| BME280 chip ID | 0x60 | PASS |

The hardware platform is operational and ready for custom kernel driver integration. Environmental measurements and custom driver functionality will be verified during Sprint 2.

The portable defconfig has been updated to reflect the working image configuration but has not yet been independently verified through a fresh build.
