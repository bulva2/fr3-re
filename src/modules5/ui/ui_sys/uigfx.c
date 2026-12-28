/* Object 176, second of three files: the texture graphics that scripts load and refer to by file name or number.
   \modules5\ui\ui_sys\uigfx.c: file name from the binary; names are FR2's, the collection ones (FR3 only) are ours. */

#include <string.h>
#include <debug.h>
#include <safestr.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <wchar.h>
#include <wstring.h>

#define MAX_TEXTURE_GRAPHICS 240
#define MAX_TEXTURE_GRAPHIC_COLLECTIONS 20

static int texture_graphic_count = 0;
static int texture_graphic_collection_count = 0;

static void *texture_graphic_collection_array[MAX_TEXTURE_GRAPHIC_COLLECTIONS];
static void *texture_graphic_array[MAX_TEXTURE_GRAPHICS];
static wchar_t texture_graphic_filenames[MAX_TEXTURE_GRAPHICS][128];
static wchar_t *texture_graphic_filename_ptrs[MAX_TEXTURE_GRAPHICS];
static char texture_graphic_collection_filenames[MAX_TEXTURE_GRAPHIC_COLLECTIONS][128];

void *get_texture_graphic_collection_from_filename(char *filename);

// FUNCTION: 0x47e610
void initialise_ui_graphics(void)
{
	int i;

	texture_graphic_count = 1;
	set_ui_system_texture_graphic_array(texture_graphic_array, texture_graphic_filename_ptrs, texture_graphic_count);

	for (i = 0; i < MAX_TEXTURE_GRAPHICS; i++)
	{
		texture_graphic_array[i] = 0;
		if (i == 0)
			safe_wcscpy(texture_graphic_filenames[i], 128, L"none");
		else
			safe_wcscpy(texture_graphic_filenames[i], 128, L"");
		texture_graphic_filename_ptrs[i] = texture_graphic_filenames[i];
	}

	for (i = 0; i < MAX_TEXTURE_GRAPHIC_COLLECTIONS; i++)
	{
		texture_graphic_collection_array[i] = 0;
		safe_strcpy(texture_graphic_collection_filenames[i], 128, "");
	}
}

// FUNCTION: 0x47e6b0
void deinitialise_ui_graphics(void)
{
	int i;

	for (i = 0; i < MAX_TEXTURE_GRAPHICS; i++)
	{
		if (texture_graphic_array[i])
		{
			destroy_texture_graphic(texture_graphic_array[i]);
			texture_graphic_array[i] = 0;
		}
	}

	for (i = 0; i < MAX_TEXTURE_GRAPHIC_COLLECTIONS; i++)
	{
		if (texture_graphic_collection_array[i])
		{
			destroy_texture_graphic_collection(texture_graphic_collection_array[i]);
			texture_graphic_collection_array[i] = 0;
		}
	}
}

// FUNCTION: 0x47e710
wchar_t *get_texture_graphic_filename(int texture_enum)
{
	return texture_graphic_filenames[texture_enum];
}

// FUNCTION: 0x47e720
wchar_t **get_texture_graphic_filenames_array(void)
{
	return texture_graphic_filename_ptrs;
}

// FUNCTION: 0x47e730
void *create_ui_texture_graphic_collection(char *filename, int load_type, int usage_flags)
{
	void *collection;

	if (strlen(filename) > 0)
		collection = create_texture_graphic_collection(ui_memory_pool, filename, load_type, usage_flags);
	else
		collection = 0;
	if (texture_graphic_collection_count >= MAX_TEXTURE_GRAPHIC_COLLECTIONS)
	{
#line 163 "\modules5\ui\ui_sys\uigfx.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("texture graphic collection array not big enough - see #define MAX_TEXTURE_GRAPHIC_COLLECTIONS");
	}
	if (collection)
	{
		texture_graphic_collection_array[texture_graphic_collection_count] = collection;
		safe_strcpy(texture_graphic_collection_filenames[texture_graphic_collection_count], 128, filename);
		texture_graphic_collection_count++;
	}
	else
	{
#line 176 "\modules5\ui\ui_sys\uigfx.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("failed to create texture graphic collection %s", filename);
	}
	return collection;
}

/* The graphic comes from the collection GRAPHICS in the same directory. */
// FUNCTION: 0x47e7e0
void *create_ui_texture_graphic(char *filename, int load_type, int usage_flags)
{
	void *texture;
	char full_filename[128];
	char collection_filename[128];

	safe_strcpy(full_filename, 128, filename);
	safe_strcat(full_filename, 128, ".PSD");
	if (strlen(filename) > 0)
	{
		char *name;
		void *collection;

		name = strrchr(filename, '\\') + 1;
		strncpy(collection_filename, filename, name - filename);
		safe_strcat(collection_filename, 128, "GRAPHICS");
		collection = get_texture_graphic_collection_from_filename(collection_filename);
		texture = create_texture_graphic_from_collection(ui_memory_pool, collection, name);
	}
	else
		texture = 0;
	if (texture)
	{
		if (texture_graphic_count >= MAX_TEXTURE_GRAPHICS)
		{
#line 256 "\modules5\ui\ui_sys\uigfx.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("texture graphic array not big enough - see #define MAX_TEXTURE_GRAPHICS");
		}
		texture_graphic_array[texture_graphic_count] = texture;
		char_to_wchar(texture_graphic_filenames[texture_graphic_count], full_filename);
		texture_graphic_count++;
		set_ui_system_texture_graphic_array(texture_graphic_array, texture_graphic_filename_ptrs, texture_graphic_count);
	}
	else
	{
#line 270 "\modules5\ui\ui_sys\uigfx.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("failed to create texture graphic %s", filename);
	}
	return texture;
}

// FUNCTION: 0x47e920
int get_texture_graphic_enum_from_filename(char *filename)
{
	int i;
	wchar_t wfilename[128];

	char_to_wchar(wfilename, filename);

	for (i = 0; i < texture_graphic_count; i++)
	{
		if (!wcscmp(wfilename, texture_graphic_filenames[i]))
			return i;
	}

	return 0;
}

// FUNCTION: 0x47e990
void *get_texture_graphic_from_filename(char *filename)
{
	void *graphic = 0;
	int texture_enum;
	void **texture_array;

	texture_enum = get_texture_graphic_enum_from_filename(filename);
	if (texture_enum > 0 && texture_enum < get_ui_system_texture_graphic_array_size())
	{
		texture_array = get_ui_system_texture_graphic_array();
		if (texture_array)
			graphic = texture_array[texture_enum];
	}
	return graphic;
}

// FUNCTION: 0x47e9c0
int get_texture_graphic_count(void)
{
	return texture_graphic_count;
}

// FUNCTION: 0x47e9d0
void *get_texture_graphic_collection_from_filename(char *filename)
{
	void *collection = 0;
	int i;

	for (i = 0; i < texture_graphic_collection_count; i++)
	{
		if (!strcmp(filename, texture_graphic_collection_filenames[i]))
			collection = texture_graphic_collection_array[i];
	}

	return collection;
}
