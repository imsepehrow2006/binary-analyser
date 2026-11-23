#include <stdint.h>

uint16_t read_uint16(const unsigned char *data, long offset) {
    return (uint16_t)data[offset] |
            ((uint16_t)data[offset + 1] << 8);
        
}


uint32_t read_uint32(const unsigned char *data, long offset) {
    return (uint32_t)data[offset] |
            ((uint32_t)data[offset + 1] << 8) |
            ((uint32_t)data[offset + 2] << 16) |
            ((uint32_t)data[offset + 3] << 24);
}