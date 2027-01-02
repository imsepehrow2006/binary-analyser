#include <stdio.h>
#include "filetype.h"

void print_json(const unsigned char *data, long filesize)
{
    printf("{\n");
    printf("  \"size\": %ld,\n", filesize);
    printf("  \"type\": \"%s\"\n", identify_type(data, filesize));
    printf("}\n");
}