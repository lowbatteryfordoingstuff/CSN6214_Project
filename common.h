#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#define PORT 9090
#define HEADER_SIZE 8

typedef struct {
    uint32_t seq;
    uint32_t size;
} chunk_header_t;

#endif
