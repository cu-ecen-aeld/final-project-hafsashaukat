# Sprint 3 Networking Verification

## Objective

Verify TCP communication between the environmental monitoring server and client using simulated sensor data on Ubuntu and actual BME280 measurements on Raspberry Pi 4 hardware.

## Development Environment

- Ubuntu development computer
- Native GCC 11.4.0
- Buildroot 2024.02.13 cross-compiler, GCC 12.4.0
- Raspberry Pi 4 Model B
- Custom BME280 Linux kernel driver
- TCP port 9000
- Wi-Fi network

## Local Testing Instructions

From the `network/` directory:

```bash
make host

printf 'Temperature: 23.50 C\nPressure: 850.00 hPa\nHumidity: 45.00 %%RH\n' > simulated_sensor.txt

./server simulated_sensor.txt
```

In a second terminal:

```bash
./client 127.0.0.1
./client 127.0.0.1 INVALID
```

Test unexpected client disconnection:

```bash
python3 -c 'import socket; s = socket.create_connection(("127.0.0.1",9000)); s.close()'
```

Test client inactivity:

```bash
python3 -c 'import socket,time; s = socket.create_connection(("127.0.0.1",9000)); time.sleep(7); s.close()'
```

Verify server recovery:

```bash
./client 127.0.0.1
```

Stop the server and restart it with an unavailable sensor path:

```bash
./server /dev/nonexistent_sensor
```

Request measurements from the client and verify the sensor unavailable error. Stop the server and repeat the client request to verify connection failure handling.

## Local Test Results

| Test | Result | Status |
|---|---|---|
| Native server compilation | Successful | PASS |
| Native client compilation | Successful | PASS |
| TCP connection | Established | PASS |
| Valid GET request | Correct simulated measurements received | PASS |
| Invalid request | Error response returned | PASS |
| Unexpected disconnection | Server remained operational | PASS |
| Client inactivity | Receive timeout handled | PASS |
| Server recovery | Subsequent valid request succeeded | PASS |
| Unavailable sensor | Sensor unavailable error returned | PASS |
| Unavailable server | Connection refused reported | PASS |
| Graceful termination | Server stopped using Ctrl+C | PASS |

## Raspberry Pi Hardware Testing

Cross-compile and deploy the server:

```bash
make target

scp -O -i ~/.ssh/id_ed25519 server_arm64 root@192.168.86.61:/root/
```

On the Raspberry Pi, with the custom driver loaded and the sensor registered:

```bash
cd /root
./server_arm64
```

On Ubuntu:

```bash
for i in 1 2 3 4 5; do
    ./client 192.168.86.61
    sleep 2
done
```

Test an invalid remote request and recovery:

```bash
./client 192.168.86.61 INVALID
echo $?
./client 192.168.86.61
```

## Recorded Hardware Measurements

| Timestamp (UTC) | Temperature (C) | Pressure (hPa) | Humidity (%RH) |
|---|---:|---:|---:|
| 2026-11-30 05:40:14 | 25.16 | 833.18 | 28.87 |
| 2026-11-30 05:40:16 | 25.16 | 833.21 | 28.90 |
| 2026-11-30 05:40:19 | 25.16 | 833.16 | 28.92 |
| 2026-11-30 05:40:21 | 25.16 | 833.19 | 28.96 |
| 2026-11-30 05:40:23 | 25.16 | 833.16 | 28.89 |

## Remote Networking Results

| Test | Result | Status |
|---|---|---|
| ARM64 server execution | Successful | PASS |
| Physical sensor access | Measurements retrieved through /dev/bme280 | PASS |
| Remote TCP communication | Successful over Wi-Fi | PASS |
| Consecutive requests | Five out of five successful | PASS |
| Invalid remote request | Error response returned | PASS |
| Client error exit status | Returned 1 | PASS |
| Server recovery | Subsequent GET request succeeded | PASS |
| Graceful shutdown | Successful | PASS |

## Conclusion

The TCP server and client successfully communicate using the documented request/response protocol. Local simulated testing and remote Raspberry Pi hardware testing passed.

Actual temperature, pressure, humidity, and timestamp information were successfully retrieved over Wi-Fi.

Networking development and functional testing are complete. Concurrent local monitoring and remote retrieval, automatic startup, and reproducible Buildroot integration remain system integration tasks.
