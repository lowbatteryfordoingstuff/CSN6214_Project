#include "common.h"
#include <pthread.h>
#include <limits.h>
#include <getopt.h>

typedef struct {
    int32_t *data;
    size_t start;
    size_t end;
    pthread_mutex_t *mutex;
    int32_t *global_min;
    int32_t *global_max;
} thread_arg_t;

void* min_max_worker(void *arg) {
    thread_arg_t *args = (thread_arg_t*)arg;
    int32_t local_min = INT32_MAX;
    int32_t local_max = INT32_MIN;
    for (size_t i = args->start; i < args->end; i++) {
        if (args->data[i] < local_min) local_min = args->data[i];
        if (args->data[i] > local_max) local_max = args->data[i];
    }
    pthread_mutex_lock(args->mutex);
    if (local_min < *args->global_min) *args->global_min = local_min;
    if (local_max > *args->global_max) *args->global_max = local_max;
    pthread_mutex_unlock(args->mutex);
    return NULL;
}

// TODO: Member B will implement parallel merge sort here
void parallel_sort(int32_t *data, size_t num_ints, int T) {
    fprintf(stderr, "WARNING: Parallel sort not implemented yet (Member B's task).\n");
    FILE *f = fopen("result_sorted.dat", "wb");
    if (f) fclose(f);
}

int main(int argc, char *argv[]) {
    int T = 4;
    char *filename = NULL;
    int opt;
    while ((opt = getopt(argc, argv, "t:f:")) != -1) {
        switch(opt) {
            case 't': T = atoi(optarg); break;
            case 'f': filename = optarg; break;
            default: fprintf(stderr, "Usage: %s -t <T> -f <file>\n", argv[0]); exit(EXIT_FAILURE);
        }
    }
    if (!filename) { fprintf(stderr, "Missing -f\n"); exit(EXIT_FAILURE); }

    FILE *fp = fopen(filename, "rb");
    if (!fp) { perror("fopen input"); exit(EXIT_FAILURE); }
    fseek(fp, 0, SEEK_END);
    size_t file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    int32_t *data = malloc(file_size);
    fread(data, 1, file_size, fp);
    fclose(fp);
    size_t num_ints = file_size / sizeof(int32_t);

    int32_t global_min = INT32_MAX;
    int32_t global_max = INT32_MIN;
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

    pthread_t threads[T];
    thread_arg_t args[T];
    size_t block_size = num_ints / T;
    for (int i = 0; i < T; i++) {
        args[i].data = data;
        args[i].start = i * block_size;
        args[i].end = (i == T - 1) ? num_ints : (i + 1) * block_size;
        args[i].mutex = &mutex;
        args[i].global_min = &global_min;
        args[i].global_max = &global_max;
        pthread_create(&threads[i], NULL, min_max_worker, &args[i]);
    }
    for (int i = 0; i < T; i++) pthread_join(threads[i], NULL);

    FILE *fmin = fopen("result_min.txt", "w");
    fprintf(fmin, "MIN=%d\n", global_min);
    fclose(fmin);
    FILE *fmax = fopen("result_max.txt", "w");
    fprintf(fmax, "MAX=%d\n", global_max);
    fclose(fmax);

    parallel_sort(data, num_ints, T);

    free(data);
    return 0;
}
