#ifndef PE_H
#define PE_H

long find_pe_header_offset(const unsigned char *data, long filesize);
void print_pe_header(const unsigned char *data, long filesize, long pe_offset);
void print_sections(const unsigned char *data, long filesize, long pe_offset);

#endif