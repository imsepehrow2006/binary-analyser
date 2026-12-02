#include <stdio.h>
#include <time.h>
#include "bytes.h"
#include "pe.h"

long find_pe_header_offset(const unsigned char *data, long filesize)
{
    // the offset we need lives at bytes 60-63, so we need at least 64
    if (filesize < 64)
    {
        return -1;
    }

    // every Windows exe still starts with a tiny DOS program from 1983
    if (data[0] == 'M' && data[1] == 'Z')
    {
        // byte 60 holds where the real header actually is
        uint32_t pe_header_offset = read_uint32(data, 0x3C);

        if (pe_header_offset > (uint32_t)(filesize - 4))
        {
            return -1;
        }

        // that number came out of the file, so a broken or malicious one can claim anything
        if (data[pe_header_offset] == 'P' &&
            data[pe_header_offset + 1] == 'E' &&
            data[pe_header_offset + 2] == 0 &&
            data[pe_header_offset + 3] == 0)
        {
            return pe_header_offset;
        }
    }

    return -1;
}

void print_pe_header(const unsigned char *data, long filesize, long pe_offset)
{
    if (pe_offset > filesize || filesize - pe_offset < 24)
    {
        return;
    }
    // +4 skips past PE\0\0 to reach the fields; 24 = 4 signature + 20 header
    uint16_t machine = read_uint16(data, pe_offset + 4);
    uint16_t NumberOfSections = read_uint16(data, pe_offset + 6);
    uint32_t TimeDateStamp = read_uint32(data, pe_offset + 8);

    if (machine == 0x8664)
    {
        printf("Machine: x64\n");
    }
    else if (machine == 0x14C)
    {
        printf("Machine: x86\n");
    }
    else
    {
        printf("Machine: unknown (0x%X)\n", machine);
    }

    printf("Sections: %u\n", NumberOfSections);

    char buf[64];
    time_t t = TimeDateStamp;
    struct tm *utc = gmtime(&t);

    if (utc != NULL)
    {
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S UTC", utc);
        printf("Compiled: %s\n", buf);
    }
    else
    {
        printf("Compiled: Invalid\n");
    }
}

void print_sections(const unsigned char *data, long filesize, long pe_offset)
{
    uint16_t SizeOfOptionalHeader = read_uint16(data, pe_offset + 20);
    uint16_t NumberOfSections = read_uint16(data, pe_offset + 6);
    long table_start = pe_offset + 4 + 20 + SizeOfOptionalHeader;
    if (table_start + (NumberOfSections * 40) > filesize) 
    {
        printf("Table won't fit\n");
        return;
    }
    for (int i = 0; i < NumberOfSections; i++) 
    {
        long entry = table_start + (i * 40);
        printf("Name at entry: %.8s\n", data + entry);
    }
}