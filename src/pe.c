#include <stdio.h>
#include "bytes.h"

long find_pe_header_offset(const unsigned char *data, long filesize) {
    if (filesize < 64) {
        return -1;
    }

    if (data[0] == 'M' && data[1] == 'Z') {

        long pe_header_offset = read_uint32(data, 0x3C);

        if (pe_header_offset + 4 > filesize) {
            return -1;
        }

        if (data[pe_header_offset] == 'P' && 
            data[pe_header_offset + 1] == 'E' && 
            data[pe_header_offset + 2] == 0 && 
            data[pe_header_offset + 3] == 0) {
            return pe_header_offset;
        }
    }

    return -1;

}

void print_pe_header(const unsigned char *data, long filesize, long pe_offset) {
    if (pe_offset > filesize || filesize - pe_offset < 24) {
        return;
    }

    uint16_t machine = read_uint16(data, pe_offset + 4);
    uint16_t NumberOfSections = read_uint16(data, pe_offset + 6);
    uint32_t TimeDateStamp = read_uint32(data, pe_offset + 8);

    printf("Machin as hex: %X\n", machine);
    printf("Number of sections: %u\n", NumberOfSections);
    printf("Timestamp: %u\n", TimeDateStamp);

}