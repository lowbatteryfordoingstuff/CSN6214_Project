#include "common.h"
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <signal.h>
#include <wait.h>

void server_child_process(int client_fd, int chunk_id, const char* filename, 
                          off_t offset, size_t chunk_size) {
    int fd = open(filename, O_RDONLY);
    if (fd < 0) { perror("open file"); exit(EXIT_FAILURE); }
    
    if (lseek(fd, offset, SEEK_SET) == (off_t)-1) {
        perror("lseek");
        close(fd);
        exit(EXIT_FAILURE);
    }

    void *buffer = malloc(chunk_size);
    if (!buffer) { perror("malloc"); close(fd); exit(EXIT_FAILURE); }
    
    ssize_t bytes_read = read(fd, buffer, chunk_size);
    if (bytes_read != (ssize_t)chunk_size) {
        fprintf(stderr, "Read %zd, expected %zu\n", bytes_read, chunk_size);
        free(buffer);
        close(fd);
        exit(EXIT_FAILURE);
    }
    close(fd);

    chunk_header_t header;
    header.seq = htonl(chunk_id);
    header.size = htonl(chunk_size);

    size_t sent = 0;
    while (sent < HEADER_SIZE) {
        ssize_t n = send(client_fd, ((char*)&header) + sent, HEADER_SIZE - sent, 0);
        if (n <= 0) {
            perror("send header");
            free(buffer);
            close(client_fd);
            exit(EXIT_FAILURE);
        }
        sent += n;
    }

    sent = 0;
    while (sent < chunk_size) {
        ssize_t n = send(client_fd, ((char*)buffer) + sent, chunk_size - sent, 0);
        if (n <= 0) {
            perror("send payload");
            free(buffer);
            close(client_fd);
            exit(EXIT_FAILURE);
        }
        sent += n;
    }

    free(buffer);
    close(client_fd);
    exit(EXIT_SUCCESS);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    const char *filename = argv[1];

    struct stat st;
    if (stat(filename, &st) != 0) { perror("stat"); exit(EXIT_FAILURE); }
    size_t total_size = st.st_size;

    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = INADDR_ANY
    };
    
    // Error check for bind
    if (bind(listen_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        exit(EXIT_FAILURE);
    }
    // Error check for listen
    if (listen(listen_fd, 10) < 0) {
        perror("listen");
        exit(EXIT_FAILURE);
    }

    // ============================================================
    // FIXED HANDSHAKE: Accept first connection, get N, send total_size
    // ============================================================
    int first_fd = accept(listen_fd, NULL, NULL);
    uint32_t net_N;
    recv(first_fd, &net_N, 4, MSG_WAITALL);
    int N = ntohl(net_N);
    
    // Send total file size back to the client
    uint32_t net_size = htonl(total_size);
    send(first_fd, &net_size, 4, 0);
    
    close(first_fd);

    printf("Server: Transferring %zu bytes using %d chunks\n", total_size, N);
    size_t chunk_size = (total_size + N - 1) / N;

    int client_fds[N];
    for (int i = 0; i < N; i++) {
        client_fds[i] = accept(listen_fd, NULL, NULL);
        printf("Server: Accepted connection %d\n", i + 1);
    }

    for (int i = 0; i < N; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            off_t offset = (off_t)i * chunk_size;
            size_t actual_size = (i == N - 1) ? (total_size - offset) : chunk_size;
            server_child_process(client_fds[i], i + 1, filename, offset, actual_size);
            exit(0);
        }
    }

    for (int i = 0; i < N; i++) wait(NULL);
    close(listen_fd);
    return 0;
}
