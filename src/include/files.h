/* \modules5\system\pc\files.c: checked stdio wrappers. Header name is ours. */
#ifndef FILES_H
#define FILES_H

#include <stdio.h>

extern int file_exists(const char *filename);
extern int file_size(const char *filename);
extern FILE *safe_fopen(const char *filename, const char *mode);
extern int safe_fclose(FILE *fp);
extern char *safe_fgets(char *buf, int n, FILE *fp);
extern int safe_fread(void *data, int element_size, int number_of_elements, FILE *fp);
extern int safe_fseek(FILE *fp, int offset, int where);
extern int safe_fwrite(void *data, int element_size, int number_of_elements, FILE *fp);

#endif
