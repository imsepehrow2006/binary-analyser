#include <stdio.h>
#include <time.h>
#include "bytes.h"
#include "pe.h"
#include "entropy.h"
#include <ctype.h>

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
    if (pe_offset > filesize || filesize - pe_offset < 24)
    {
        return;
    }
    uint16_t SizeOfOptionalHeader = read_uint16(data, pe_offset + 20);
    uint16_t NumberOfSections = read_uint16(data, pe_offset + 6);
    // the optional header's  size varies between 32 and 64 bit, so you have to
    // read it rather than skipping a fixed distance
    long table_start = pe_offset + 4 + 20 + SizeOfOptionalHeader;
    // NumberOfSections came out of the file too - a bad one could claim 60,000
    if (table_start + (NumberOfSections * 40) > filesize)
    {
        printf("Table won't fit\n");
        return;
    }
    for (int i = 0; i < NumberOfSections; i++)
    {
        // every section header is exactly 40 bytes
        long entry = table_start + (i * 40);
        uint32_t size_of_raw = read_uint32(data, entry + 16);
        uint32_t pointer_of_raw = read_uint32(data, entry + 20);
        if (size_of_raw == 0)
        {
            printf("Name at entry: %.8s Size: %u Entropy: - \n", data + entry, size_of_raw);
            continue;
        }
        // same again: these two numbers are the file's claim about where its own bytes are
        if (pointer_of_raw > (uint32_t)filesize)
        {
            printf("Name at entry: %.8s Size: %u Entropy: Invalid\n", data + entry, size_of_raw);
            continue;
        }

        if (size_of_raw > (uint32_t)filesize - pointer_of_raw)
        {
            printf("Name at entry: %.8s Size: %u Entropy: Invalid\n", data + entry, size_of_raw);
            continue;
        }

        double e = calc_entropy(data + pointer_of_raw, size_of_raw);
        printf("Name at entry: %.8s Size: %u Entropy: %.2f\n", data + entry, size_of_raw, e);
    }
}

// because long is only 4 bytes on Windows so a huge RVA could look like -1 which means "not found"
long long find_import_table(const unsigned char *data, long filesize, long pe_offset)
{
    if (pe_offset > filesize || filesize - pe_offset < 26)
    {
        return -1;
    }
    uint16_t magic = read_uint16(data, pe_offset + 24);
    long dir_start;

    // Because some of the fields are bigger in 64-bit exes so the list starts further along
    if (magic == 0x10B)
    {
        dir_start = pe_offset + 24 + 96;
    }
    else if (magic == 0x20B)
    {
        dir_start = pe_offset + 24 + 112;
    }
    else
    {
        return -1;
    }

    // The imports are at entry 1 and each entry is 8 bytes.
    long import_entry = dir_start + (1 * 8);

    if (import_entry > (filesize - 8))
    {
        return -1;
    }
    uint32_t NumberOfRvaAndSizes = read_uint32(data, dir_start - 4);
    uint32_t rva = read_uint32(data, import_entry);
    uint32_t size = read_uint32(data, import_entry + 4);

    if (NumberOfRvaAndSizes < 2)
    {
        return -1;
    }

    if (rva == 0)
    {
        printf("The exe imports nothing\n");
        return -1;
    }

    printf("Import table RVA: 0x%08X size: %u bytes\n", rva, size);

    return rva;
}

long long rva_to_offset(const unsigned char *data, long filesize, long pe_offset, uint32_t rva)
{
    if (pe_offset > filesize || filesize - pe_offset < 24)
    {
        return -1;
    }

    uint16_t SizeOfOptionalHeader = read_uint16(data, pe_offset + 20);
    uint16_t NumberOfSections = read_uint16(data, pe_offset + 6);

    long table_start = pe_offset + 4 + 20 + SizeOfOptionalHeader;

    if (table_start + (NumberOfSections * 40) > filesize)
    {
        return -1;
    }
    for (int i = 0; i < NumberOfSections; i++)
    {
        // every section header is exactly 40 bytes
        long entry = table_start + (i * 40);
        uint32_t size_of_raw = read_uint32(data, entry + 16);
        uint32_t virtual_address = read_uint32(data, entry + 12);
        uint32_t pointer_of_raw = read_uint32(data, entry + 20);

        if (rva < virtual_address)
        {
            continue;
        }

        if (rva - virtual_address >= size_of_raw)
        {
            continue;
        }

        long long offset = (long long)pointer_of_raw + (rva - virtual_address);

        if (offset >= filesize)
        {
            return -1;
        }
        return offset;
    }
    return -1;
}

static void print_string(const unsigned char *data, long filesize, long long offset)
{
    long long i = offset;
    while (i < filesize && data[i] != 0)
    {
        unsigned char c = data[i];
        printf("%c", isprint(c) ? c : '.');
        i++;
    }
}

static void print_function(const unsigned char *data, long filesize, long pe_offset, long long list_offset)
{
    uint16_t magic = read_uint16(data, pe_offset + 24);
    int step = 4;
    if (magic == 0x20B)
    {
        step = 8;
    }

    for (long long spot = list_offset; spot <= filesize - step; spot += step)
    {
        uint32_t value = read_uint32(data, spot);
        uint32_t top = read_uint32(data, spot + step - 4);

        // If this switch is on than the function has number but no name
        if (top & 0x80000000)
        {
            printf("    Ordinal: %u\n", value & 0xFFFF);
            continue;
        }
        if (value == 0 && top == 0)
        {
            break;
        }

        long long name_offset = rva_to_offset(data, filesize, pe_offset, (uint32_t)value);

        if (name_offset == -1)
        {
            printf("    Invalid Name\n");
            continue;
        }

        printf("    ");
        
        // every function name has 2 extra bytes in front of them so it will skip them.
        print_string(data, filesize, name_offset + 2);
        printf("\n");
    }
}
void print_imports(const unsigned char *data, long filesize, long pe_offset, long long import_offset)
{
    for (long long entry = import_offset; entry <= filesize - 20; entry += 20)
    {
        uint32_t name_rva = read_uint32(data, entry + 12);
        if (name_rva == 0)
        {
            break;
        }

        long long name_offset = rva_to_offset(data, filesize, pe_offset, (uint32_t)name_rva);

        if (name_offset == -1)
        {
            printf("Invalid Name\n");
            continue;
        }

        print_string(data, filesize, name_offset);
        printf("\n");
        uint32_t list_rva = read_uint32(data, entry);

        if (list_rva == 0)
        {
            list_rva = read_uint32(data, entry + 16);
        }

        long long list_offset = rva_to_offset(data, filesize, pe_offset, (uint32_t)list_rva);
        if (list_offset == -1)
        {
            printf("    Invalid list\n");
            continue;
        }

        print_function(data, filesize, pe_offset, list_offset);
    }
}
