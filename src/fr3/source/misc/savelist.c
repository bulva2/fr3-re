/* \fr3\source\misc\savelist.c: the list of data blocks that go into a save, each under an id made from its name.
   Original range 0x4f8b90-0x4f8e8f. Function names are ours. */

#include <string.h>
#include <debug.h>
#include <pack.h>

#define MAX_SAVE_LIST_ENTRIES 512

typedef struct SAVE_LIST_ENTRY
{
	void *data;
	int size;
	int id;
} SAVE_LIST_ENTRY;

int save_list_checksum = 0;
int number_of_save_list_entries = 0;
SAVE_LIST_ENTRY save_list[MAX_SAVE_LIST_ENTRIES];

static int generate_save_list_id(char *name, int size, int instance);

// FUNCTION: 0x4f8b90
void add_to_save_list(void *data, char *name, int size, int instance)
{
	int length;
	int i;

	save_list[number_of_save_list_entries].data = data;
	save_list[number_of_save_list_entries].size = size;
	save_list[number_of_save_list_entries].id = generate_save_list_id(name, size, instance);
	length = strlen(name);

	for (i = 0; i < length; i++)
	{
		if (number_of_save_list_entries % 2)
			save_list_checksum += (unsigned char)name[i] + size;
		else
			save_list_checksum -= (unsigned char)name[i] - size;
	}

	number_of_save_list_entries++;
}

// FUNCTION: 0x4f8c40
int pack_save_list(PACK_DATA *pack_data, int pack)
{
	int total = 0;
	int i;

	for (i = 0; i < number_of_save_list_entries; i++)
	{
		if (pack)
		{
			pack_data_to_pack_buffer(pack_data, &save_list[i].id, 4);
			pack_data_to_pack_buffer(pack_data, &save_list[i].size, 4);
			pack_data_to_pack_buffer(pack_data, save_list[i].data, save_list[i].size);
		}
		total += 8;
		total += save_list[i].size;
	}

	return total;
}

// FUNCTION: 0x4f8cf0
int unpack_save_list(PACK_DATA *pack_data)
{
	int total = 0;
	int i = 0;
	int id = 0;
	int size = 0;
	int wrapped;
	unsigned char *start = pack_data->ptr;

	if (number_of_save_list_entries > 0)
	{
		do
		{
			wrapped = 0;

			while (pack_data->ptr < pack_data->buffer + pack_data->size)
			{
				unpack_data_from_pack_buffer(pack_data, &id, 4);
				unpack_data_from_pack_buffer(pack_data, &size, 4);
				if (save_list[i].id == id)
				{
					total += 8;
					total += unpack_data_from_pack_buffer(pack_data, save_list[i].data, save_list[i].size);
					break;
				}
				if (!wrapped)
				{
					wrapped = 1;
					pack_data->ptr = start;
					continue;
				}
				if (!id && !size)
					break;
				pack_data->ptr = size + pack_data->ptr;
			}

			i++;
		} while (i < number_of_save_list_entries);
	}
	return total;
}

// FUNCTION: 0x4f8de0
int get_save_list_checksum(void)
{
	return save_list_checksum;
}

// FUNCTION: 0x4f8df0
static int generate_save_list_id(char *name, int size, int instance)
{
	int i;
	int length = strlen(name);
	int id = 0;

	for (i = 0; i < length; i++)
		id += (unsigned char)name[i] * (i + 1);

	id -= size * length * (instance + 1);

	for (i = 0; i < number_of_save_list_entries; i++)
	{
		if (id == save_list[i].id)
		{
#line 246 "\fr3\source\misc\savelist.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("non unique id has been generated %s %d", name, size);
		}
	}

	return id;
}
