#include <stdint.h>
#include "bytes.h"

/* 
little endian readers, in a Windows exe the first byte is the smallest
part of the number, so 64 86 means 0x8664
no bounds checks in here on purpose, the caller knows the file size 
*/
uint16_t read_uint16(const unsigned char *data, long offset)
{
    return (uint16_t)data[offset] |
           ((uint16_t)data[offset + 1] << 8);
}

uint32_t read_uint32(const unsigned char *data, long offset)
{
    // cast before the shift or << 24 overflows a signed int
    return (uint32_t)data[offset] |
           ((uint32_t)data[offset + 1] << 8) |
           ((uint32_t)data[offset + 2] << 16) |
           ((uint32_t)data[offset + 3] << 24);
}