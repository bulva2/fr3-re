/* \fr3\source\misc\pack.c: bit packing into a buffer. Header name is ours. */
#ifndef PACK_H
#define PACK_H

#define PACK_BUFFER_SIZE 0x20000

typedef struct PACK_DATA
{
	int size;
	int bits_left;
	int overflow;
	unsigned char current_byte;
	unsigned char *ptr;
	unsigned char buffer[PACK_BUFFER_SIZE];
} PACK_DATA;

extern void initialise_pack_system(void);
extern void deinitialise_pack_system(void);
extern void pack_signed_data(PACK_DATA *pack_data, int unpacked_data, int number_of_bits_to_pack);
extern void pack_unsigned_data(PACK_DATA *pack_data, unsigned int unpacked_data, int number_of_bits_to_pack);
extern int unpack_signed_data(PACK_DATA *unpack_data, int number_of_bits_to_unpack, int *overflow);
extern unsigned int unpack_unsigned_data(PACK_DATA *unpack_data, int number_of_bits_to_unpack, int *overflow);
extern void open_pack_buffer(PACK_DATA *pack_data);
extern int pack_data_to_pack_buffer(PACK_DATA *pack_data, void *data, int size);
extern int unpack_data_from_pack_buffer(PACK_DATA *pack_data, void *data, int size);

#endif
