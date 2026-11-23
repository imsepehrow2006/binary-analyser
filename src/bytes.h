#ifndef BYTES_H
#define BYTES_H
#include <stdint.h>

uint16_t read_uint16(const unsigned char *data, long offset);
uint32_t read_uint32(const unsigned char *data, long offset);

#endif