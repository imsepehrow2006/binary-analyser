#include <stdio.h>
#include <stdlib.h>
#include "dump.h"
#include "filetype.h"
#include "bytes.h"
#include "pe.h"

int main(int argc, char *argv[])
{
    // if argc is not 2, usage and return 1.
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <filename>\n", argv[0]);
        return 1;
    }

    // store the argv[1] in variable called filename.
    const char *filename = argv[1];

    // print the filename
    printf("Filename: %s\n", filename);

    // read the file in binary.
    FILE *pFile = fopen(filename, "rb");
    // checks if its not empty.
    if (pFile == NULL)
    {
        fprintf(stderr, "Error opening file: %s\n", filename);
        return 1;
    }
    // jumpt to the end.
    fseek(pFile, 0, SEEK_END);
    // get the size of the file.
    long filesize = ftell(pFile);
    // it will jump back to the start.
    rewind(pFile);

    // check if the size of the file is vaild or not.
    if (filesize <= 0)
    {
        fprintf(stderr, "Error: File is either empty or not accessible.\n");
        fclose(pFile);
        return 1;
    }

    // allocate the memory for the file data.
    unsigned char *data = malloc(filesize);
    if (data == NULL)
    {
        fprintf(stderr, "Error: Memory allocation failed.\n");
        fclose(pFile);
        return 1;
    }

    // read the file data into the allocated memory.
    size_t bytesRead = fread(data, sizeof(unsigned char), filesize, pFile);
    if (bytesRead != (size_t)filesize)
    {
        fprintf(stderr, "Error: Failed to read the entire file.\n");
        free(data);
        fclose(pFile);
        return 1;
    }

    fclose(pFile);
    printf("Size of the file: %ld bytes\n", filesize);

    const char *filetype = identify_type(data, filesize);
    printf("Type of the file: %s\n", filetype);
    
    dump_hex(data, filesize);

    if (filesize >= 64) {
        uint16_t value16 = read_uint16(data, 0x3C);
        printf("16-bit value at offset 0x3C: %u\n", value16);
        uint32_t value32 = read_uint32(data, 0x3C);
        printf("32-bit value at offset 0x3C: %u\n", value32);
    } else {
        printf("File is too small to read values at offset 0x3C.\n");
    }
    
    long pe_header_offset = find_pe_header_offset(data, filesize);
    if (pe_header_offset != -1) {
        printf("PE header found at offset: 0x%lX\n", pe_header_offset);
        print_pe_header(data, filesize, pe_header_offset);
    } else {
        printf("PE header not found.\n");
    }
    
    free(data);
    return 0;
}