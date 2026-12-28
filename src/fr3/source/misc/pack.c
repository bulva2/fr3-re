/* \fr3\source\misc\pack.c: packs values bit by bit into a buffer (network and save data). Original range 0x4f7c90-0x4f7ff8.
   Names from TIR's wsc/source/misc/pack.c. */

#include <string.h>
#include <debug.h>
#include <pack.h>


static int debug_packed_bit_counter;
static int debug_unpacked_bit_counter;

// FUNCTION: 0x4f7c90
void initialise_pack_system(void)
{
	reset_log_file("logfile\\pack.out");
	debug_packed_bit_counter = 0;
	debug_unpacked_bit_counter = 0;
}

// FUNCTION: 0x4f7cb0
void deinitialise_pack_system(void)
{
}

// FUNCTION: 0x4f7cc0
static void pack_bit(unsigned int *unpacked_data, unsigned char *pack_ptr)
{
	unsigned char temp = *pack_ptr;
	unsigned int data = *unpacked_data;
	temp <<= 1;
	temp |= data & 1;
	data >>= 1;
	*unpacked_data = data;
	*pack_ptr = temp;
}

// FUNCTION: 0x4f7ce0
static void unpack_bit(unsigned int *unpacked_data, unsigned char *unpack_ptr)
{
	unsigned char byte = *unpack_ptr;
	unsigned int temp = byte;
	unsigned int data = *unpacked_data;
	temp <<= 24;
	data >>= 1;
	temp &= 0x80000000;
	data |= temp;
	byte <<= 1;
	*unpacked_data = data;
	*unpack_ptr = byte;
}

// FUNCTION: 0x4f7d10
void pack_signed_data(PACK_DATA *pack_data, int unpacked_data, int number_of_bits_to_pack)
{
	int count;

	debug_packed_bit_counter += number_of_bits_to_pack;
	if (pack_data->overflow)
		return;
	count = number_of_bits_to_pack;

	while (count--)
	{
		if (!pack_data->bits_left)
		{
			pack_data->ptr++;
			pack_data->bits_left = 8;
			if (pack_data->ptr - pack_data->buffer + 1 > pack_data->size)
			{
				pack_data->overflow = 1;
				return;
			}
		}
		pack_bit((unsigned int *)&unpacked_data, pack_data->ptr);
		pack_data->bits_left--;
	}
}

// FUNCTION: 0x4f7d80
void pack_unsigned_data(PACK_DATA *pack_data, unsigned int unpacked_data, int number_of_bits_to_pack)
{
	int count;

	debug_packed_bit_counter += number_of_bits_to_pack;
	if (pack_data->overflow)
		return;
	count = number_of_bits_to_pack;

	while (count--)
	{
		if (!pack_data->bits_left)
		{
			pack_data->ptr++;
			pack_data->bits_left = 8;
			if (pack_data->ptr - pack_data->buffer + 1 > pack_data->size)
			{
				pack_data->overflow = 1;
				return;
			}
		}
		pack_bit(&unpacked_data, pack_data->ptr);
		pack_data->bits_left--;
	}
}

// FUNCTION: 0x4f7df0
int unpack_signed_data(PACK_DATA *unpack_data, int number_of_bits_to_unpack, int *overflow)
{
	int count;
	int unpacked_data;

	*overflow = 0;
	unpacked_data = 0;
	debug_unpacked_bit_counter += number_of_bits_to_unpack;
	if (unpack_data->overflow)
	{
		*overflow = 1;
		return 0;
	}
	count = number_of_bits_to_unpack;

	while (count--)
	{
		if (!unpack_data->bits_left)
		{
			unpack_data->current_byte = *++unpack_data->ptr;
			unpack_data->bits_left = 8;
			if (unpack_data->ptr - unpack_data->buffer + 1 > unpack_data->size)
			{
				unpack_data->overflow = 1;
				return 0;
			}
		}
		unpack_bit((unsigned int *)&unpacked_data, &unpack_data->current_byte);
		unpack_data->bits_left--;
	}

	unpacked_data >>= 32 - number_of_bits_to_unpack;
	return unpacked_data;
}

// FUNCTION: 0x4f7ea0
unsigned int unpack_unsigned_data(PACK_DATA *unpack_data, int number_of_bits_to_unpack, int *overflow)
{
	int count;
	unsigned int unpacked_data;

	*overflow = 0;
	unpacked_data = 0;
	debug_unpacked_bit_counter += number_of_bits_to_unpack;
	if (unpack_data->overflow)
	{
		*overflow = 1;
		return 0;
	}
	count = number_of_bits_to_unpack;

	while (count--)
	{
		if (!unpack_data->bits_left)
		{
			unpack_data->current_byte = *++unpack_data->ptr;
			unpack_data->bits_left = 8;
			if (unpack_data->ptr - unpack_data->buffer + 1 > unpack_data->size)
			{
				unpack_data->overflow = 1;
				return 0;
			}
		}
		unpack_bit(&unpacked_data, &unpack_data->current_byte);
		unpack_data->bits_left--;
	}

	unpacked_data >>= 32 - number_of_bits_to_unpack;
	return unpacked_data;
}

// FUNCTION: 0x4f7f50
void open_pack_buffer(PACK_DATA *pack_data)
{
	pack_data->size = PACK_BUFFER_SIZE;
	pack_data->ptr = pack_data->buffer;
	pack_data->current_byte = *pack_data->ptr;
	pack_data->bits_left = 8;
	pack_data->overflow = 0;
}

// FUNCTION: 0x4f7f80
int pack_data_to_pack_buffer(PACK_DATA *pack_data, void *data, int size)
{
	memcpy(pack_data->ptr, data, size);
	pack_data->ptr += size;
	return size;
}

// FUNCTION: 0x4f7fc0
int unpack_data_from_pack_buffer(PACK_DATA *pack_data, void *data, int size)
{
	memcpy(data, pack_data->ptr, size);
	pack_data->ptr += size;
	return size;
}
