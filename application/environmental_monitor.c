#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <time.h>
#include <signal.h>
#include <errno.h>
#include <math.h>

#define DEVICE_PATH "/dev/bme280"
#define BUFFER_SIZE 256
#define SAMPLE_INTERVAL 2
#define LOG_FILE "environmental_data.csv"

// controls the main application loop
static volatile sig_atomic_t running = 1;

// handle application termination
static void signal_handler(int signum)
{
    (void)signum;
    running = 0;
}

// environmental measurements
struct environmental_data {
    float temperature;
    float pressure;
    float humidity;
};

// validate environmental measurements
static int validate_data(const struct environmental_data *data)
{
    if (!isfinite(data->temperature) ||
        !isfinite(data->pressure) ||
        !isfinite(data->humidity)) {

        fprintf(stderr, "Non-finite sensor measurement\n");
        return -1;
    }

    if (data->temperature < -40.0f ||
        data->temperature > 85.0f) {

        fprintf(stderr, "Invalid temperature measurement\n");
        return -1;
    }

    if (data->pressure < 300.0f ||
        data->pressure > 1100.0f) {

        fprintf(stderr, "Invalid pressure measurement\n");
        return -1;
    }

    if (data->humidity < 0.0f ||
        data->humidity > 100.0f) {

        fprintf(stderr, "Invalid humidity measurement\n");
        return -1;
    }

    return 0;
}

// read measurements from the custom kernel driver
static int read_sensor(struct environmental_data *data, const char *device_path)
{
    int fd;
    ssize_t bytes_read;
    char buffer[BUFFER_SIZE];

    // open the BME280 character device
    fd = open(device_path, O_RDONLY);

    if (fd < 0) {
        perror("Failed to open BME280 device");
        return -1;
    }

    // read one set of environmental measurements
    do {
        bytes_read = read(fd, buffer, sizeof(buffer) - 1);
    } while (bytes_read < 0 && errno == EINTR && running);

    if (bytes_read < 0) {
        perror("Failed to read BME280 device");
        close(fd);
        return -1;
    }

    close(fd);

    if (bytes_read == 0) {
        fprintf(stderr, "No sensor data received\n");
        return -1;
    }

    buffer[bytes_read] = '\0';

    // extract temperature, pressure and humidity
    if (sscanf(buffer,
               "Temperature: %f C\n"
               "Pressure: %f hPa\n"
               "Humidity: %f %%RH",
               &data->temperature,
               &data->pressure,
               &data->humidity) != 3) {

        fprintf(stderr, "Failed to parse sensor data\n");
        return -1;
    }

    return validate_data(data);
}

// display measurements with a timestamp
static void display_data(const struct environmental_data *data)
{
    time_t current_time;
    struct tm *time_info;
    char timestamp[32];

    current_time = time(NULL);
    time_info = localtime(&current_time);

    if (time_info == NULL ||
        strftime(timestamp, sizeof(timestamp),
                 "%Y-%m-%d %H:%M:%S", time_info) == 0) {
        strcpy(timestamp, "Time unavailable");
    }

    printf("[%s]\n", timestamp);
    printf("Temperature: %.2f C\n", data->temperature);
    printf("Pressure:    %.2f hPa\n", data->pressure);
    printf("Humidity:    %.2f %%RH\n", data->humidity);
    printf("--------------------------------\n");

    fflush(stdout);
}

// append environmental measurements to a CSV file
static int log_data(const struct environmental_data *data)
{
    FILE *log;
    time_t current_time;
    struct tm *time_info;
    char timestamp[32];
    long file_size;
    int status = 0;

    log = fopen(LOG_FILE, "a");

    if (log == NULL) {
        perror("Failed to open log file");
        return -1;
    }

    // check whether the file is empty
    if (fseek(log, 0, SEEK_END) != 0 ||
        (file_size = ftell(log)) < 0) {

        perror("Failed to check log file");
        fclose(log);
        return -1;
    }

    // write the CSV header for a new file
    if (file_size == 0) {
        if (fprintf(log,
                    "timestamp,temperature_c,"
                    "pressure_hpa,humidity_percent\n") < 0) {
            status = -1;
        }
    }

    // generate the measurement timestamp
    current_time = time(NULL);
    time_info = localtime(&current_time);

    if (time_info == NULL ||
        strftime(timestamp, sizeof(timestamp),
                 "%Y-%m-%d %H:%M:%S", time_info) == 0) {

        strcpy(timestamp, "Time unavailable");
    }

    // apend the environmental measurements
    if (status == 0 &&
        fprintf(log, "%s,%.2f,%.2f,%.2f\n",
                timestamp,
                data->temperature,
                data->pressure,
                data->humidity) < 0) {

        status = -1;
    }

    if (fclose(log) != 0) {
        status = -1;
    }

    if (status != 0) {
        fprintf(stderr, "Failed to write sensor log\n");
    }

    return status;
}

int main(int argc, char *argv[])
{
    struct environmental_data data;
    const char *device_path = DEVICE_PATH;

    if (argc > 2) {
        fprintf(stderr, "Usage: %s [device_path]\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (argc == 2) {
        device_path = argv[1];
    }

    // register termination signal handlers
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    printf("Environmental Monitoring System\n");
    printf("Device: %s\n", device_path);
    printf("Sampling interval: %d seconds\n", SAMPLE_INTERVAL);
    printf("Press Ctrl+C to exit\n");
    printf("--------------------------------\n");

    // main monitoring loop
    while (running) {

        if (read_sensor(&data, device_path) == 0) {
            display_data(&data);
	    log_data(&data);
        }

        if (running) {
            sleep(SAMPLE_INTERVAL);
        }
    }

    printf("\nEnvironmental monitoring stopped.\n");

    return EXIT_SUCCESS;
}
