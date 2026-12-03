Project Overview: https://github.com/cu-ecen-aeld/final-project-hafsashaukat/wiki/Project-Overview 

# Networked Embedded Environmental Monitoring System

## 1. Project Overview

This project implements a networked embedded environmental monitoring system using a Raspberry Pi 4 Model B and a BME280 environmental sensor.

The system uses a custom Buildroot Linux image, a custom Linux I2C kernel driver, a user-space monitoring application, and TCP networking applications to collect, store, and remotely retrieve environmental measurements.

The system measures:

- Temperature (degrees Celsius)
- Atmospheric pressure (hPa)
- Relative humidity (%RH)

### Project Wiki

- [Project Overview](https://github.com/cu-ecen-aeld/final-project-hafsashaukat/wiki/Project-Overview)
- [Project Schedule](https://github.com/cu-ecen-aeld/final-project-hafsashaukat/wiki/Project-Schedule)

## 2. Project Features

- Custom embedded Linux image generated using Buildroot.
- Headless Raspberry Pi operation using Wi-Fi and SSH.
- Custom Linux I2C kernel driver for the BME280 sensor.
- Character device interface for user-space sensor access.
- Periodic environmental measurements every two seconds.
- Timestamped CSV data logging.
- Remote environmental measurements using TCP.
- Mutex-protected sensor access.
- Simultaneous local monitoring and remote communication.
- Basic error handling and recovery.

## 3. Hardware Requirements

| Component | Description |
|---|---|
| Raspberry Pi 4 Model B | Embedded Linux target platform, 2 GB RAM |
| BME280 | Temperature, pressure, and humidity sensor |
| MicroSD card | Buildroot operating system storage |
| USB-C power supply | Raspberry Pi power supply |
| Jumper wires | Sensor connections |
| Wi-Fi network | SSH and TCP communication |
| Development computer | Compilation, deployment, and remote client operation |

## 4. Hardware Wiring

The BME280 communicates with the Raspberry Pi using I2C bus 1 at address `0x76`.

| BME280 Pin | Raspberry Pi Connection | Physical Pin |
|---|---|---|
| VCC | 3.3 V | 1 |
| GND | Ground | 6 |
| SDA | GPIO 2 (SDA1) | 3 |
| SCL | GPIO 3 (SCL1) | 5 |
| SDO/MISO | Ground | 9 |
| CS/CSB | 3.3 V | 17 |

Connecting SDO to ground selects I2C address `0x76`. Connecting CSB to 3.3 V selects I2C operation.

The BME280 chip identification register is `0xD0`, with an expected value of `0x60`.

Before loading the custom driver, sensor communication can be verified using:

```bash
i2cdetect -y 1
i2cget -y 1 0x76 0xD0
```

Expected chip identification:

```text
0x60
```

## 5. Software Architecture

```text
              BME280 Sensor
                    |
                   I2C
                    |
           Custom Kernel Driver
                    |
              /dev/bme280
                    |
         +----------+----------+
         |                     |
 Environmental Monitor     TCP Server
         |                     |
     CSV Data Log          Wi-Fi / TCP
                               |
                          Remote Client
```

The kernel driver communicates directly with the BME280 sensor and exposes compensated environmental measurements through a character device.

The monitoring application and TCP server independently access the character device. A mutex in the kernel driver protects sensor access.

## 6. Repository Structure

```text
final-project/
├── application/
│   ├── Makefile
│   └── environmental_monitor.c
├── buildroot/
│   ├── Config.in
│   ├── external.desc
│   ├── external.mk
│   ├── board/
│   │   └── raspberrypi4/
│   └── configs/
│       └── environmental_monitor_defconfig
├── docs/
│   ├── headless_setup.md
│   ├── integration_verification.md
│   ├── network_protocol.md
│   ├── sprint2_verification.md
│   └── sprint3_verification.md
├── driver/
│   ├── Makefile
│   └── bme280_driver.c
├── network/
│   ├── Makefile
│   ├── client.c
│   └── server.c
├── .gitignore
└── README.md
```

## 7. Development Environment

The project was developed using the following environment:

| Software | Version |
|---|---|
| Host operating system | Ubuntu Linux |
| Virtualization | VirtualBox |
| Native GCC | 11.4.0 |
| Buildroot | 2024.02.13 |
| ARM64 cross-compiler GCC | 12.4.0 |
| Target Linux kernel | 6.1.61-v8 |
| Target architecture | AArch64 |
| Version control | Git and GitHub |

## 8. Project Setup

Install the development dependencies on Ubuntu:

```bash
sudo apt update

sudo apt install -y \
    build-essential git wget cpio unzip rsync \
    bc file python3 libncurses-dev libssl-dev \
    flex bison patch gzip bzip2 tar perl \
    sed findutils diffutils which
```

Clone the project repository:

```bash
cd ~/Desktop

git clone https://github.com/cu-ecen-aeld/final-project-hafsashaukat.git

cd final-project-hafsashaukat
```

Download the Buildroot source:

```bash
cd ~/Desktop

wget https://buildroot.org/downloads/buildroot-2024.02.13.tar.gz

tar -xzf buildroot-2024.02.13.tar.gz
```

The project uses an external Buildroot configuration tree stored in the project repository.

The Makefiles use `~/Desktop/final-project-buildroot-output`
as the default Buildroot output directory. If a different
output directory is used, specify it when compiling:

make BUILDROOT_OUTPUT=/path/to/buildroot-output

## 9. Buildroot Configuration and Image Creation

### Configure Wi-Fi

From the project repository:

```bash
cd ~/Desktop/final-project-hafsashaukat

cp buildroot/board/raspberrypi4/wpa_supplicant.conf.example \
   buildroot/board/raspberrypi4/rootfs_overlay/etc/wpa_supplicant.conf
```

Edit the copied configuration file and replace the example network name and password with the appropriate Wi-Fi credentials.

### Configure SSH Access

Generate an SSH key if one is not already available:

```bash
ssh-keygen -t ed25519
```

Install the public key into the root filesystem overlay:

```bash
mkdir -p buildroot/board/raspberrypi4/rootfs_overlay/root/.ssh

cp ~/.ssh/id_ed25519.pub \
   buildroot/board/raspberrypi4/rootfs_overlay/root/.ssh/authorized_keys

chmod 700 buildroot/board/raspberrypi4/rootfs_overlay/root/.ssh

chmod 600 buildroot/board/raspberrypi4/rootfs_overlay/root/.ssh/authorized_keys

chmod 600 buildroot/board/raspberrypi4/rootfs_overlay/etc/wpa_supplicant.conf
```

Wi-Fi credentials and SSH authorization files are excluded from version control.

### Build the Linux Image

```bash
cd ~/Desktop/buildroot-2024.02.13

make O=$HOME/Desktop/final-project-buildroot-output \
    BR2_EXTERNAL=$HOME/Desktop/final-project-hafsashaukat/buildroot \
    environmental_monitor_defconfig

make O=$HOME/Desktop/final-project-buildroot-output -j$(nproc)
```

The generated SD card image is located at:

```text
~/Desktop/final-project-buildroot-output/images/sdcard.img
```

The external configuration includes Raspberry Pi 4 support, I2C support, Wi-Fi firmware, SSH, and kernel module support.

### Flash and Boot

1. Copy `sdcard.img` to the computer used for flashing.
2. Open Raspberry Pi Imager.
3. Select the custom Buildroot image.
4. Select the microSD card.
5. Write the image to the microSD card.
6. Insert the card into the Raspberry Pi and apply power.
7. Wait for the Raspberry Pi to connect to Wi-Fi.
8. Determine its IP address using the network router or connected device list.

Connect using SSH:

```bash
ssh -i ~/.ssh/id_ed25519 root@192.168.86.61
```

Replace the example IP address with the current Raspberry Pi IP address.

Additional instructions are available in [Headless Setup](docs/headless_setup.md).

## 10. Custom BME280 Kernel Driver

The custom driver is implemented in:

```text
driver/bme280_driver.c
```

The driver performs the following operations:

- Detects the BME280 sensor.
- Verifies the sensor chip identification.
- Reads factory calibration coefficients.
- Configures sensor measurement registers.
- Reads raw environmental measurements.
- Performs temperature, pressure, and humidity compensation.
- Registers a character device.
- Protects sensor access using a mutex.

### Build the Driver

On Ubuntu:

```bash
cd ~/Desktop/final-project-hafsashaukat/driver

make
```

The generated kernel module is:

```text
bme280_driver.ko
```

### Deploy the Driver

```bash
scp -O -i ~/.ssh/id_ed25519 bme280_driver.ko \
    root@192.168.86.61:/root/
```

Connect to the Raspberry Pi and load the module:

```bash
insmod /root/bme280_driver.ko
```

Register the sensor on I2C bus 1:

```bash
echo bme280_custom 0x76 > /sys/bus/i2c/devices/i2c-1/new_device
```

These initialization commands are required after reboot and should not be repeated if the module and device are already registered.

### Verify the Driver

```bash
lsmod
ls -l /dev/bme280
cat /dev/bme280
```

Example output:

```text
Temperature: 24.83 C
Pressure: 833.95 hPa
Humidity: 29.65 %RH
```

### Character Device Interface

| Parameter | Description |
|---|---|
| Device path | `/dev/bme280` |
| Access | Read-only |
| Interface | Linux character device |
| Output | Plain-text environmental measurements |
| Temperature units | Degrees Celsius |
| Pressure units | hPa |
| Humidity units | Percent relative humidity |

User-space applications open the character device, read a complete measurement record, and close the device.

## 11. Environmental Monitoring Application

The monitoring application is implemented in:

```text
application/environmental_monitor.c
```

The application reads measurements from the custom driver every two seconds, validates the measurements, displays the results, and records valid measurements in a CSV file.

### Build and Deploy

On Ubuntu:

```bash
cd ~/Desktop/final-project-hafsashaukat/application

make

scp -O -i ~/.ssh/id_ed25519 environmental_monitor \
    root@192.168.86.61:/root/
```

### Run the Application

On the Raspberry Pi:

```bash
cd /root

./environmental_monitor
```

Press Ctrl+C to stop the application.

### CSV Logging

Measurements are appended to:

```text
environmental_data.csv
```

CSV format:

```csv
timestamp,temperature_c,pressure_hpa,humidity_percent
2026-11-30 05:56:56,25.15,833.28,28.83
2026-11-30 05:56:58,25.16,833.27,28.80
2026-11-30 05:57:00,25.15,833.26,28.84
```

View the most recent measurements:

```bash
tail -n 10 /root/environmental_data.csv
```

Invalid measurements are rejected and are not written to the CSV file.

## 12. TCP Networking Applications

The networking applications provide remote access to environmental measurements using TCP over Wi-Fi.

Source files:

```text
network/server.c
network/client.c
```

### Network Configuration

| Parameter | Configuration |
|---|---|
| Transport protocol | TCP |
| Address family | IPv4 |
| Server port | 9000 |
| Request | GET followed by newline |
| Response | Plain-text environmental measurements |
| Connection model | One request and response per connection |
| Socket inactivity timeout | 5 seconds |

### Build the Applications

On Ubuntu:

```bash
cd ~/Desktop/final-project-hafsashaukat/network

make host
make target
```

Generated executables:

| Executable | Platform |
|---|---|
| server | Ubuntu |
| client | Ubuntu |
| server_arm64 | Raspberry Pi |
| client_arm64 | Raspberry Pi |

### Deploy the TCP Server

```bash
scp -O -i ~/.ssh/id_ed25519 server_arm64 \
    root@192.168.86.61:/root/
```

### Start the TCP Server

On the Raspberry Pi:

```bash
cd /root

./server_arm64
```

### Retrieve Measurements Remotely

On Ubuntu:

```bash
cd ~/Desktop/final-project-hafsashaukat/network

./client 192.168.86.61
```

Example output:

```text
Environmental Measurements
--------------------------------
Temperature: 24.90 C
Pressure: 833.30 hPa
Humidity: 29.15 %RH
Timestamp: 2026-11-30 05:54:47 UTC
--------------------------------
```

Additional protocol information is available in [TCP Network Protocol](docs/network_protocol.md).

## 13. Complete System Startup

After the Raspberry Pi boots, establish an SSH connection.

If the driver is not already loaded, initialize it:

```bash
insmod /root/bme280_driver.ko

echo bme280_custom 0x76 > /sys/bus/i2c/devices/i2c-1/new_device
```

Verify sensor access:

```bash
cat /dev/bme280
```

If necessary, synchronize the Raspberry Pi clock from the Ubuntu development computer:

```bash
ssh -i ~/.ssh/id_ed25519 root@192.168.86.61 \
    "date -u -s '$(date -u '+%Y-%m-%d %H:%M:%S')'"
```

Use three terminals to operate the complete system.

### Terminal 1 - Raspberry Pi Monitoring Application

Connect to the Raspberry Pi:

```bash
ssh -i ~/.ssh/id_ed25519 root@192.168.86.61
```

Start the monitoring application:

```bash
cd /root
./environmental_monitor
```

### Terminal 2 - Raspberry Pi TCP Server

Establish a second SSH connection:

```bash
ssh -i ~/.ssh/id_ed25519 root@192.168.86.61
```

Start the TCP server:

```bash
cd /root
./server_arm64
```

### Terminal 3 - Ubuntu Remote Client

```bash
cd ~/Desktop/final-project-hafsashaukat/network
./client 192.168.86.61
```

The monitoring application continues recording measurements while the TCP server responds to remote requests.

## 14. Testing and Verification

| Verification Test | Result |
|---|---|
| Custom Buildroot image boot | PASS |
| Headless Wi-Fi and SSH | PASS |
| BME280 I2C communication | PASS |
| Custom kernel driver | PASS |
| Character device interface | PASS |
| Environmental measurement acquisition | PASS |
| CSV logging | PASS |
| Invalid measurement rejection | PASS |
| Native TCP communication | PASS |
| Remote TCP communication | PASS |
| Invalid TCP request handling | PASS |
| Client disconnection handling | PASS |
| Socket inactivity timeout | PASS |
| Unavailable sensor interface simulation | PASS |
| Server failure and recovery | PASS |
| Simultaneous monitoring and networking | PASS |
| Graceful application termination | PASS |

### Integration Test Results

The complete system was tested on Raspberry Pi 4 hardware on November 30, 2026 (UTC).

- Continuous monitoring duration: 3 minutes.
- Consecutive local measurements: 91.
- Sampling interval: 2 seconds.
- Successful remote requests during monitoring: 5 out of 5.
- Remote request success rate: 100% during the test.
- Local monitoring interruptions: None observed.
- New driver errors in the displayed kernel log: None observed.

### Recorded Remote Measurements

| Timestamp (UTC) | Temperature (C) | Pressure (hPa) | Humidity (%RH) |
|---|---:|---:|---:|
| 05:54:47 | 24.90 | 833.30 | 29.15 |
| 05:54:49 | 24.91 | 833.31 | 29.12 |
| 05:54:51 | 24.90 | 833.27 | 29.12 |
| 05:54:53 | 24.90 | 833.30 | 29.10 |
| 05:54:55 | 24.92 | 833.29 | 29.11 |

### Detailed Verification Documents

- [Headless Setup](docs/headless_setup.md)
- [Sprint 2 Driver and Application Verification](docs/sprint2_verification.md)
- [Sprint 3 Networking Verification](docs/sprint3_verification.md)
- [TCP Network Protocol](docs/network_protocol.md)
- [System Integration Verification](docs/integration_verification.md)

## 15. Known Limitations and Future Improvements

The implemented system satisfies the functional environmental monitoring and networking objectives. The following limitations remain:

- The kernel driver and applications require manual deployment and startup.
- Automatic application startup is not implemented.
- Automatic clock synchronization after reboot is not implemented.
- System timestamps use UTC under the current configuration.
- The TCP server processes one client at a time.
- TCP authentication and encryption are not implemented. The system is intended for a trusted local network.
- Physical sensor disconnection and Wi-Fi interruption recovery have not been tested.
- Sensor accuracy has not been independently verified using calibrated reference equipment.
- The kernel reports a taint warning when loading the out-of-tree driver.
- A Wi-Fi regulatory database warning is present but did not prevent successful communication during testing.
- CSV log rotation is not implemented.
- The final portable Buildroot configuration has not yet been independently verified through a fresh build.

### Future Improvements

- Integrate the custom driver and applications directly into the Buildroot image.
- Implement automatic driver loading and application startup.
- Implement automatic system clock synchronization.
- Improve driver handling of partial reads.
- Implement concurrent TCP client handling.
- Add secure and authenticated network communication.
- Implement CSV log rotation and long-term data storage.
- Perform additional sensor accuracy and long-duration reliability testing.

## 16. Final Demonstration

The final demonstration is scheduled for December 2, 2026.

The demonstration will include:

1. Identification of the Raspberry Pi and BME280 hardware.
2. Verification of the custom Linux operating system.
3. Verification of the loaded kernel driver.
4. Live sensor measurements through `/dev/bme280`.
5. Continuous environmental monitoring.
6. Local CSV data logging.
7. Remote TCP retrieval of environmental measurements.
8. Simultaneous monitoring and networking.
9. Basic invalid request handling and recovery.

### Demonstration Commands

Verify the embedded Linux system:

```bash
uname -a
cat /etc/os-release
```

Verify the kernel driver:

```bash
lsmod
ls -l /dev/bme280
cat /dev/bme280
```

Start local monitoring:

```bash
cd /root
./environmental_monitor
```

Start the TCP server in a separate SSH session:

```bash
cd /root
./server_arm64
```

Retrieve live measurements from Ubuntu:

```bash
cd ~/Desktop/final-project-hafsashaukat/network
./client 192.168.86.61
```

Demonstrate repeated remote requests:

```bash
for i in 1 2 3 4 5; do
    ./client 192.168.86.61
    sleep 2
done
```

Demonstrate invalid request handling:

```bash
./client 192.168.86.61 INVALID
echo $?
```

Verify recovery:

```bash
./client 192.168.86.61
```

Verify local CSV logging on the Raspberry Pi:

```bash
tail -n 10 /root/environmental_data.csv
```
