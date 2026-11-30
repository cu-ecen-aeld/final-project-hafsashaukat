#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define SERVER_PORT 9000
#define BUFFER_SIZE 512
#define SOCKET_TIMEOUT 5

// send the complete request
static int send_request(int fd, const char *request)
{
    size_t total = 0;
    size_t length = strlen(request);

    while (total < length) {
        ssize_t sent = send(fd, request + total,
                            length - total, MSG_NOSIGNAL);

        if (sent < 0) {
            if (errno == EINTR)
                continue;

            perror("Failed to send request");
            return -1;
        }

        if (sent == 0)
            return -1;

        total += (size_t)sent;
    }

    return 0;
}

// receive the complete server response
static int receive_response(int fd)
{
    char buffer[BUFFER_SIZE];
    size_t total = 0;
    ssize_t received;

    while (total < sizeof(buffer) - 1) {
        received = recv(fd, buffer + total,
                        sizeof(buffer) - 1 - total, 0);

        if (received < 0) {
            if (errno == EINTR)
                continue;

            perror("Failed to receive response");
            return -1;
        }

        if (received == 0)
            break;

        total += (size_t)received;
    }

    if (total == 0) {
        fprintf(stderr, "No response from server\n");
        return -1;
    }

    if (total == sizeof(buffer) - 1) {
        fprintf(stderr, "Response too large\n");
        return -1;
    }

    buffer[total] = '\0';

    if (strncmp(buffer, "OK\n", 3) == 0) {
        printf("\nEnvironmental Measurements\n");
        printf("--------------------------------\n");
        printf("%s", buffer + 3);
        printf("--------------------------------\n");
        return 0;
    }

    if (strncmp(buffer, "ERROR:", 6) == 0) {
        fprintf(stderr, "%s", buffer);
        return -1;
    }

    fprintf(stderr, "Unexpected server response\n");
    return -1;
}

int main(int argc, char *argv[])
{
    int sock_fd;
    int result;

    struct sockaddr_in server_addr;
    struct timeval timeout;

    const char *server_ip;
    const char *request = "GET\n";
    char request_buffer[256];

    // validate command line arguments
    if (argc < 2 || argc > 3) {
        fprintf(stderr,
                "Usage: %s <server_ip> [request]\n",
                argv[0]);
        return EXIT_FAILURE;
    }

    server_ip = argv[1];

    // optional custom request for testing
    if (argc == 3) {
        result = snprintf(request_buffer,
                          sizeof(request_buffer),
                          "%s\n", argv[2]);

        if (result < 0 ||
            (size_t)result >= sizeof(request_buffer)) {
            fprintf(stderr, "Request too long\n");
            return EXIT_FAILURE;
        }

        request = request_buffer;
    }

    // create TCP socket
    sock_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (sock_fd < 0) {
        perror("Socket creation failed");
        return EXIT_FAILURE;
    }

    // configure socket timeouts
    timeout.tv_sec = SOCKET_TIMEOUT;
    timeout.tv_usec = 0;

    if (setsockopt(sock_fd, SOL_SOCKET, SO_RCVTIMEO,
                   &timeout, sizeof(timeout)) < 0 ||
        setsockopt(sock_fd, SOL_SOCKET, SO_SNDTIMEO,
                   &timeout, sizeof(timeout)) < 0) {
        perror("Socket timeout configuration failed");
        close(sock_fd);
        return EXIT_FAILURE;
    }

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(SERVER_PORT);

    // convert server IP address
    if (inet_pton(AF_INET, server_ip,
                  &server_addr.sin_addr) != 1) {
        fprintf(stderr, "Invalid server IP address\n");
        close(sock_fd);
        return EXIT_FAILURE;
    }

    printf("Environmental Monitoring TCP Client\n");
    printf("Connecting to %s:%d...\n",
           server_ip, SERVER_PORT);

    // connect to server
    if (connect(sock_fd,
                (struct sockaddr *)&server_addr,
                sizeof(server_addr)) < 0) {
        perror("Connection failed");
        close(sock_fd);
        return EXIT_FAILURE;
    }

    printf("Connected to server\n");

    // send request
    if (send_request(sock_fd, request) != 0) {
        close(sock_fd);
        return EXIT_FAILURE;
    }

    printf("Request sent: %s", request);

    // receive environmental measurements
    result = receive_response(sock_fd);

    close(sock_fd);

    printf("Connection closed\n");

    return result == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
