#include <stdio.h>
#include <stdlib.h>
#include "dump.h"
#include "filetype.h"
#include "json.h"
#include "pe.h"
#include <string.h>

int main(int argc, char *argv[])
{
    const char *filename = argv[1];
    int json = 0;

    if (argc == 3 && strcmp(argv[1], "--json") == 0)
    {
        json = 1;
        filename = argv[2];
    }

    else if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <filename>\n", argv[0]);
        return 1;
    }

    // "rb" not "r" because text mode on Windows mangles 0D 0A and can stop at 0x1A
    FILE *pFile = fopen(filename, "rb");

    if (pFile == NULL)
    {
        fprintf(stderr, "Error opening file: %s\n", filename);
        return 1;
    }

    /*
    C has no "how big is this file" function, so we walk to the end,
    ask where we are, then walk back
    */
    fseek(pFile, 0, SEEK_END);
    long filesize = ftell(pFile);
    rewind(pFile);

    if (filesize <= 0)
    {
        fprintf(stderr, "Error: File is either empty or not accessible.\n");
        fclose(pFile);
        return 1;
    }

    // whole file in one time and then later parts will jump into any offset
    unsigned char *data = malloc(filesize);
    if (data == NULL)
    {
        fprintf(stderr, "Error: Memory allocation failed.\n");
        fclose(pFile);
        return 1;
    }

    size_t bytesRead = fread(data, sizeof(unsigned char), filesize, pFile);
    if (bytesRead != (size_t)filesize)
    {
        fprintf(stderr, "Error: Failed to read the entire file.\n");
        free(data);
        fclose(pFile);
        return 1;
    }

    // bytes are in memory now no need for handling any more.
    fclose(pFile);
    if (json == 1)
    {
        print_json(data, filesize);
        free(data);
        return 0;
    }
    printf("Filename: %s\n", filename);
    printf("Size of the file: %ld bytes\n", filesize);

    const char *filetype = identify_type(data, filesize);
    printf("Type of the file: %s\n", filetype);

    dump_hex(data, filesize);

    long pe_header_offset = find_pe_header_offset(data, filesize);
    if (pe_header_offset != -1)
    {
        printf("PE header found at offset: 0x%lX\n", pe_header_offset);
        print_pe_header(data, filesize, pe_header_offset);
        print_sections(data, filesize, pe_header_offset);
        long long import_rva = find_import_table(data, filesize, pe_header_offset);

        if (import_rva != -1)
        {
            long long import_offset = rva_to_offset(data, filesize, pe_header_offset, (uint32_t)import_rva);
            if (import_offset != -1)
            {
                printf("Import table file offset: 0x%llX\n", import_offset);
                print_imports(data, filesize, pe_header_offset, import_offset);
            }
            else
            {
                printf("Import table is not inside any section\n");
            }
        }
    }
    else
    {
        printf("PE header not found.\n");
    }

    free(data);
    return 0;
}