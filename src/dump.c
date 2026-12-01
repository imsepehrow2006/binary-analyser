#include <stdio.h>
#include <ctype.h>
#include "dump.h"

void dump_hex(const unsigned char *data, long size)
{
    // In here it will only show the limit, still the whole file is in memory
    long limit = 256;

    if (size < limit)
    {
        limit = size;
    }

    // same 16 bytes twice: once as hex, once as characters
    for (long off = 0; off < limit; off += 16)
    {
        printf("%08lX: ", off);

        for (int j = 0; j < 16; j++)
        {
            if (off + j < limit)
            {
                printf("%02X ", data[off + j]);
            }
            else
            {
                printf("   ");
            }
        }

        printf(" |");

        for (int j = 0; j < 16; j++)
        {
            if (off + j < limit)
            {
                unsigned char c = data[off + j];
                printf("%c", isprint(c) ? c : '.');
            }
        }
        printf("|\n");
    }
}