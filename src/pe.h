#ifndef PE_H
#define PE_H
#include <stdint.h>

long find_pe_header_offset(const unsigned char *data, long filesize);
void print_pe_header(const unsigned char *data, long filesize, long pe_offset);
void print_sections(const unsigned char *data, long filesize, long pe_offset);
long long find_import_table(const unsigned char *data, long filesize, long pe_offset);
long long rva_to_offset(const unsigned char *data, long filesize, long pe_offset, uint32_t rva);
void print_imports(const unsigned char *data, long filesize, long pe_offset, long long import_offset);

#endif