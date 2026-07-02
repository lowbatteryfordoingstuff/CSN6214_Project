#include "common.h"
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <signal.h>
#include <wait.h>

// ============================================================
// YOUR PART: Server child process - sends one chunk
// ============================================================
void server_child_process(int client_fd, int chunk_id, const char* filename, 
                          off_t offset, size_t chunk_size) {
    // Open the file
    int fd = open(filename, O_RDONLY);
    if (fd < 0) { perror("open file"); exit(EXIT_FAILURE); }
    
    // Seek to the correct position
    if (lseek(fd, offset, SEEK_SET) == (off_t)-1) {
        perror("lseek");
        close(fd);
        exit(EXIT_FAILURE);
    }

    // Read the chunk data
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

    // Prepare header (network byte order)
    chunk_header_t header;
    header.seq = htonl(chunk_id);
    header.size = htonl(chunk_size);

    // Send header (8 bytes)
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

    // Send payload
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

// ============================================================
// Server main (shared with Member B, but you can keep it)
// ============================================================
int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input_file>\n", argv[0]);
        exit(EXIT_FAILURE);
    }
    const char *filename = argv[1];

    // Get file size
    struct stat st;
    if (stat(filename, &st) != 0) { perror("stat"); exit(EXIT_FAILURE); }
    size_t total_size = st.st_size;

    // Create listening socket
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(PORT),
        .sin_addr.s_addr = INADDR_ANY
    };
    bind(listen_fd, (struct sockaddr*)&addr, sizeof(addr));
    listen(listen_fd, 10);

    // Accept first connection to get N (number of chunks)
    int first_fd = accept(listen_fd, NULL, NULL);
    uint32_t net_N;
    recv(first_fd, &net_N, 4, MSG_WAITALL);
    int N = ntohl(net_N);
    close(first_fd);

    printf("Server: Transferring %zu bytes using %d chunks\n", total_size, N);
    size_t chunk_size = (total_size + N - 1) / N;

    // Accept all N connections
    int client_fds[N];
    for (int i = 0; i < N; i++) {
        client_fds[i] = accept(listen_fd, NULL, NULL);
        printf("Server: Accepted connection %d\n", i + 1);
    }

    // Fork children
    for (int i = 0; i < N; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            off_t offset = (off_t)i * chunk_size;
            size_t actual_size = (i == N - 1) ? (total_size - offset) : chunk_size;
            server_child_process(client_fds[i], i + 1, filename, offset, actual_size);
            exit(0);
        }
    }

    // Wait for all children
    for (int i = 0; i < N; i++) wait(NULL);
    close(listen_fd);
    return 0;
}