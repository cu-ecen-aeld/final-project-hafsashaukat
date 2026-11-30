# Environmental Monitoring TCP Protocol

## Overview

The networking application allows a remote client to retrieve environmental measurements from the Raspberry Pi using TCP over Wi-Fi.

The server accesses the BME280 sensor through the custom Linux character device interface at `/dev/bme280`.

## Protocol Configuration

| Parameter | Configuration |
|---|---|
| Transport | TCP |
| Address family | IPv4 |
| Server port | 9000 |
| Data format | Plain text |
| Request termination | Newline |
| Connection model | One request and response per connection |
| Server socket inactivity timeout | 5 seconds |

## Request Format

The client sends the following newline-terminated command:

```
GET
```

## Successful Response

```
OK
Temperature: 25.16 C
Pressure: 833.18 hPa
Humidity: 28.87 %RH
Timestamp: 2026-11-30 05:40:14 UTC
```

Temperature is reported in degrees Celsius, pressure in hPa, and humidity as a percentage of relative humidity.

The timestamp is generated using the Raspberry Pi system clock and formatted in UTC.

## Error Responses

Unsupported requests return:

```
ERROR: Invalid request
```

Unavailable or invalid sensor measurements return:

```
ERROR: Sensor unavailable
```

The server closes the connection after processing each request. The client returns a nonzero exit status when an error occurs.

## Build Instructions

From the `network/` directory, compile native Ubuntu executables:

```bash
make host
```

Cross-compile ARM64 executables using the Buildroot toolchain:

```bash
make target
```

The generated executables are:

- `server`: Native Ubuntu server
- `client`: Native Ubuntu client
- `server_arm64`: Raspberry Pi server
- `client_arm64`: Raspberry Pi client

## Usage

Start the server on the Raspberry Pi:

```bash
./server_arm64
```

Retrieve measurements from Ubuntu:

```bash
./client 192.168.86.61
```

Replace the IP address with the current Raspberry Pi address if it changes.

## Limitations

The server processes one client at a time and uses IPv4 communication. Authentication and encryption are not implemented. The service is intended for use on a trusted local network.

The socket timeout limits inactivity rather than the total duration of a request. The client checks response status but does not independently validate every measurement field.
