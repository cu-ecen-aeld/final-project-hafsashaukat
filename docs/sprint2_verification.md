# Sprint 2 – Kernel Driver and Userspace Application Verification

## Custom Kernel Driver

A custom Linux I2C kernel driver was developed and cross-compiled for the Raspberry Pi 4 running Linux 6.1.61-v8.

The driver performs the following operations:

- BME280 chip identification
- Factory calibration coefficient retrieval
- Sensor initialization
- Raw temperature, pressure, and humidity acquisition
- Measurement compensation
- Character device registration
- Userspace read operations
- Mutex-based synchronization

## Kernel Driver Verification

| Test | Result | Status |
|---|---|---|
| ARM64 cross-compilation | Successful | PASS |
| Kernel module loading | Successful | PASS |
| I2C driver binding | Bus 1, address 0x76 | PASS |
| Chip identification | 0x60 | PASS |
| Calibration retrieval | Successful | PASS |
| Sensor initialization | Successful | PASS |
| Character device registration | /dev/bme280 | PASS |
| Repeated read operations | Successful | PASS |
| Kernel errors during testing | None observed | PASS |

## Environmental Response Testing

The sensor was tested by introducing warm, humid air near the sensor.

| Measurement | Before | After |
|---|---:|---:|
| Temperature | 24.81 °C | 25.15 °C |
| Pressure | 833.98 hPa | 833.88 hPa |
| Relative humidity | 29.68% | 55.68% |

The increase in temperature and humidity demonstrates that the sensor and custom driver respond to environmental changes.

## Userspace Monitoring Application

A C application was developed to retrieve measurements from the custom character device using Linux system calls.

Application features include:

- Device access using open(), read(), and close()
- Measurement parsing
- Timestamped output
- Two-second sampling interval
- Error handling
- Graceful termination using SIGINT and SIGTERM handlers

## Application Verification

| Test | Result | Status |
|---|---|---|
| Cross-compilation | No errors or warnings | PASS |
| Executable deployment | Successful | PASS |
| Character device access | Successful | PASS |
| Measurement parsing | All three measurements | PASS |
| Continuous sampling | 12 consecutive samples | PASS |
| Sampling interval | 2 seconds | PASS |
| Ctrl+C termination | Successful | PASS |
| Kernel stability | No new errors observed | PASS |

## Recorded Measurements

During the continuous application test, the following measurement ranges were observed:

| Measurement | Minimum | Maximum |
|---|---:|---:|
| Temperature | 25.05 °C | 25.10 °C |
| Pressure | 833.73 hPa | 833.79 hPa |
| Relative humidity | 29.07% | 29.19% |

## Remaining Integration Tasks

- Automatic kernel module loading and I2C device registration at boot
- Automatic system clock synchronization
- Partial-read consistency and driver lifecycle verification
- Measurement accuracy verification against a reference
- TCP server and client implementation
- Final system integration and testing

## Application Data Logging and Error Handling

### CSV Logging

The environmental monitoring application records valid measurements every two seconds in `environmental_data.csv`, located in the application's current working directory.

The CSV format is:

```csv
timestamp,temperature_c,pressure_hpa,humidity_percent
2026-11-30 04:52:58,25.11,833.62,29.13
```

Timestamps use the Raspberry Pi system clock, currently set to UTC. The application preserves existing measurements and appends new measurements without duplicating the CSV header.

### Measurement Validation

The application rejects non-finite measurements and measurements outside the following ranges:

- Temperature: -40 to 85 degrees Celsius
- Pressure: 300 to 1100 hPa
- Relative humidity: 0 to 100 percent

Invalid measurements are not displayed or written to the CSV log.

### Testing Instructions

For normal hardware operation:

```bash
./environmental_monitor
```

For simulated data testing:

```bash
mkdir -p monitor_tests
cd monitor_tests

printf 'Temperature: 23.50 C\nPressure: 850.00 hPa\nHumidity: 45.00 %%RH\n' > valid_sensor.txt

printf 'Temperature: 150.00 C\nPressure: 850.00 hPa\nHumidity: 45.00 %%RH\n' > invalid_sensor.txt

echo "Invalid sensor output" > malformed_sensor.txt

touch empty_sensor.txt
```

Run each test individually and press Ctrl+C after several sampling intervals:

```bash
../environmental_monitor valid_sensor.txt
../environmental_monitor invalid_sensor.txt
../environmental_monitor malformed_sensor.txt
../environmental_monitor empty_sensor.txt
../environmental_monitor /dev/nonexistent_sensor
```

Inspect the CSV log:

```bash
cat environmental_data.csv
```

Only valid measurements should be recorded.

### Test Results

| Test | Result | Status |
|---|---|---|
| CSV file creation | File created with correct header | PASS |
| CSV append operation | Existing measurements preserved | PASS |
| Valid simulated input | Four measurements accepted and logged | PASS |
| Invalid temperature | Measurement rejected | PASS |
| Malformed input | Parsing error reported | PASS |
| Empty input | Missing data error reported | PASS |
| Unavailable device | Device opening error reported | PASS |
| Invalid data logging prevention | Only valid samples recorded | PASS |
| Graceful termination | Ctrl+C successfully stops application | PASS |
| Hardware regression | Four additional hardware measurements collected and logged | PASS |

### Final Hardware Regression Results

- Temperature: 25.07–25.11 degrees Celsius
- Pressure: 833.59–833.65 hPa
- Relative humidity: 29.10–29.23 percent
- Sampling interval: 2 seconds
- Kernel module: Loaded
- Character device: Available
- New kernel errors: None observed

### Conclusion

The custom BME280 kernel driver and environmental monitoring application have successfully passed functional testing on Raspberry Pi 4 hardware. Periodic sampling, timestamped measurements, CSV logging, measurement validation, and application-level error handling have been verified.

Automatic startup, automatic clock synchronization, driver lifecycle improvements, and independent sensor accuracy verification remain future integration tasks.

Sprint 2 functional development and testing are complete.
