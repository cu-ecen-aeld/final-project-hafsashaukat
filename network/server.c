#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <signal.h>
#include <time.h>
#include <math.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define SERVER_PORT 9000
#define DEVICE_PATH "/dev/bme280"
#define BUFFER_SIZE 256
#define BACKLOG 5
#define SOCKET_TIMEOUT 5

static volatile sig_atomic_t running = 1;

// environmental measurements
struct environmental_data {
    float temperature;
    float pressure;
    float humidity;
};

// handle application termination
static void signal_handler(int signum)
{
    (void)signum;
    running = 0;
}

// read measurements from the sensor driver
static int read_sensor(const char *device_path,
                       struct environmental_data *data)
{
    int fd;
    ssize_t bytes_read;
    char buffer[BUFFER_SIZE];

    fd = open(device_path, O_RDONLY);

    if (fd < 0) {
        perror("Failed to open sensor");
        return -1;
    }

    do {
        bytes_read = read(fd, buffer, sizeof(buffer) - 1);
    } while (bytes_read < 0 && errno == EINTR && running);

    close(fd);

    if (bytes_read <= 0) {
        fprintf(stderr, "Failed to read sensor data\n");
        return -1;
    }

    buffer[bytes_read] = '\0';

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

    // validate measurements
    if (!isfinite(data->temperature) ||
        !isfinite(data->pressure) ||
        !isfinite(data->humidity) ||
        data->temperature < -40.0f ||
        data->temperature > 85.0f ||
        data->pressure < 300.0f ||
        data->pressure > 1100.0f ||
        data->humidity < 0.0f ||
        data->humidity > 100.0f) {

        fprintf(stderr, "Invalid sensor measurements\n");
        return -1;
    }

    return 0;
}

// send the complete response
static int send_all(int fd, const char *message)
{
    size_t total = 0;
    size_t length = strlen(message);

    while (total < length && running) {
        ssize_t sent = send(fd, message + total,
                            length - total, MSG_NOSIGNAL);

        if (sent < 0) {
            if (errno == EINTR)
                continue;

            perror("Send failed");
            return -1;
        }

        if (sent == 0)
            return -1;

        total += (size_t)sent;
    }

    return total == length ? 0 : -1;
}

// receive one newline-terminated request
static int receive_request(int fd, char *buffer, size_t size)
{
    size_t used = 0;

    while (used < size - 1 && running) {
        ssize_t received = recv(fd, buffer + used, 1, 0);

        if (received < 0) {
            if (errno == EINTR)
                continue;

            perror("Receive failed");
            return -1;
        }

        if (received == 0)
            return -1;

        if (buffer[used] == '\n') {
            buffer[used] = '\0';
            return 0;
        }

        if (buffer[used] == '\0')
            return -2;

        used++;
    }

    return running ? -2 : -1;
}

// process a connected client
static void handle_client(int client_fd,
                          const char *device_path)
{
    char request[BUFFER_SIZE];
    char response[BUFFER_SIZE];
    char timestamp[32];

    struct environmental_data data;
    struct timeval timeout;
    time_t current_time;
    struct tm time_info;
    int result;

    timeout.tv_sec = SOCKET_TIMEOUT;
    timeout.tv_usec = 0;

    if (setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO,
                   &timeout, sizeof(timeout)) < 0 ||
        setsockopt(client_fd, SOL_SOCKET, SO_SNDTIMEO,
                   &timeout, sizeof(timeout)) < 0) {
        perror("Socket timeout configuration failed");
        return;
    }

    result = receive_request(client_fd, request,
                             sizeof(request));

    if (result == -2) {
        send_all(client_fd, "ERROR: Invalid request\n");
        return;
    }

    if (result < 0) {
        fprintf(stderr, "Client disconnected or timed out\n");
        return;
    }

    printf("Received request: %s\n", request);

    if (strcmp(request, "GET") != 0) {
        send_all(client_fd, "ERROR: Invalid request\n");
        return;
    }

    if (read_sensor(device_path, &data) != 0) {
        send_all(client_fd, "ERROR: Sensor unavailable\n");
        return;
    }

    // generate measurement timestamp
    current_time = time(NULL);

    if (gmtime_r(&current_time, &time_info) == NULL ||
        strftime(timestamp, sizeof(timestamp),
                 "%Y-%m-%d %H:%M:%S", &time_info) == 0) {
        strcpy(timestamp, "Time unavailable");
    }

    // formatting
    snprintf(response, sizeof(response),
             "OK\n"
             "Temperature: %.2f C\n"
             "Pressure: %.2f hPa\n"
             "Humidity: %.2f %%RH\n"
             "Timestamp: %s UTC\n",
             data.temperature,
             data.pressure,
             data.humidity,
             timestamp);

    if (send_all(client_fd, response) == 0)
        printf("Sensor measurements sent successfully\n");
}

int main(int argc, char *argv[])
{
    int server_fd;
    int client_fd;
    int reuse = 1;

    struct sockaddr_in server_addr;
    struct sockaddr_in client_addr;
    socklen_t client_len;
    struct sigaction action;

    const char *device_path = DEVICE_PATH;

    if (argc > 2) {
        fprintf(stderr, "Usage: %s [device_path]\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (argc == 2)
        device_path = argv[1];

    // configure termination signals
    memset(&action, 0, sizeof(action));
    action.sa_handler = signal_handler;
    sigemptyset(&action.sa_mask);

    sigaction(SIGINT, &action, NULL);
    sigaction(SIGTERM, &action, NULL);

    // create TCP socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("Socket creation failed");
        return EXIT_FAILURE;
    }

    // allow server restart on the same port
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
                   &reuse, sizeof(reuse)) < 0) {
        perror("setsockopt failed");
        close(server_fd);
        return EXIT_FAILURE;
    }

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(SERVER_PORT);

    // bind socket to server port
    if (bind(server_fd,
             (struct sockaddr *)&server_addr,
             sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(server_fd);
        return EXIT_FAILURE;
    }

    // listen for incoming connections
    if (listen(server_fd, BACKLOG) < 0) {
        perror("Listen failed");
        close(server_fd);
        return EXIT_FAILURE;
    }

    printf("Environmental Monitoring TCP Server\n");
    printf("Port: %d\n", SERVER_PORT);
    printf("Sensor: %s\n", device_path);
    printf("Waiting for client connections...\n");

    while (running) {
        client_len = sizeof(client_addr);

        client_fd = accept(server_fd,
                           (struct sockaddr *)&client_addr,
                           &client_len);

        if (client_fd < 0) {
            if (errno == EINTR)
                continue;

            perror("Accept failed");
            close(server_fd);
            return EXIT_FAILURE;
        }

        printf("\nClient connected: %s:%u\n",
               inet_ntoa(client_addr.sin_addr),
               (unsigned int)ntohs(client_addr.sin_port));

        handle_client(client_fd, device_path);

        close(client_fd);
        printf("Client disconnected\n");
    }

    close(server_fd);

    printf("\nTCP server stopped.\n");

    return EXIT_SUCCESS;
}

