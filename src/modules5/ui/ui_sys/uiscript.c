/* Object 176, first of three files: reads UI script files (.UI), which describe screens as nested objects.
   \modules5\ui\ui_sys\uiscript.c: file name from the binary; names are FR2's, except common_ui_object, its functions
   and get_file_line_number (FR3 only, ours). */

#include <string.h>
#include <debug.h>
#include <file_tag.h>
#include <maths.h>
#include <mfile.h>
#include <safemem.h>
#include <ui_attrs.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <wstring.h>

enum UI_FILE_TAG_TYPES
{
	UI_FILE_TAG_UNKNOWN,
	UI_FILE_TAG_ANIMATION_TYPE,
	UI_FILE_TAG_AUTOSIZE,
	UI_FILE_TAG_CLEAR,
	UI_FILE_TAG_COLOUR,
	UI_FILE_TAG_COLOUR_END,
	UI_FILE_TAG_COLOUR_START,
	UI_FILE_TAG_CONNECTION,
	UI_FILE_TAG_CREATE_TEXTURE_GRAPHIC,
	UI_FILE_TAG_CREATE_TEXTURE_GRAPHIC_COLLECTION,
	UI_FILE_TAG_DRAWABLE,
	UI_FILE_TAG_CLOSE_BRACKET,
	UI_FILE_TAG_FLIP_GRAPHIC,
	UI_FILE_TAG_FONT,
	UI_FILE_TAG_FONT_COLOUR,
	UI_FILE_TAG_FONT_COLOUR_START,
	UI_FILE_TAG_HIGHLIGHTED_COLOUR,
	UI_FILE_TAG_HIGHLIGHTED_FONT,
	UI_FILE_TAG_HIGHLIGHTED_FONT_COLOUR,
	UI_FILE_TAG_HIGHLIGHTED_FONT_COLOUR_START,
	UI_FILE_TAG_HIGHLIGHTED_POSITION,
	UI_FILE_TAG_HIGHLIGHTED_POSITION_START,
	UI_FILE_TAG_HIGHLIGHTED_SIZE,
	UI_FILE_TAG_HIGHLIGHTED_SIZE_START,
	UI_FILE_TAG_INHERIT,
	UI_FILE_TAG_ITEM_NUMBER,
	UI_FILE_TAG_JUSTIFY_OFFSET,
	UI_FILE_TAG_OBJECT_ID,
	UI_FILE_TAG_OFFSET_TIME,
	UI_FILE_TAG_POSITION_END,
	UI_FILE_TAG_POSITION_START,
	UI_FILE_TAG_READ_SCRIPT_FILE,
	UI_FILE_TAG_SIZE,
	UI_FILE_TAG_SIZE_END,
	UI_FILE_TAG_SIZE_START,
	UI_FILE_TAG_STRETCH_GRAPHIC,
	UI_FILE_TAG_OPEN_BRACKET,
	UI_FILE_TAG_TEXT,
	UI_FILE_TAG_TEXT_JUSTIFY,
	UI_FILE_TAG_TEXTURE_ENUM,
	UI_FILE_TAG_TIME_LENGTH,
	UI_FILE_TAG_TYPE,
	UI_FILE_TAG_WORD_WRAP,
	MAX_UI_FILE_TAGS
};

char *ui_file_tag_strings[] =
{
	"UNKNOWN",
	"ANIMATION_TYPE",
	"AUTOSIZE",
	"CLEAR",
	"COLOUR",
	"COLOUR_END",
	"COLOUR_START",
	"CONNECTION",
	"CREATE_TEXTURE_GRAPHIC",
	"CREATE_TEXTURE_GRAPHIC_COLLECTION",
	"DRAWABLE",
	"E}*****<<<",
	"FLIP_GRAPHIC",
	"FONT",
	"FONT_COLOUR",
	"FONT_COLOUR_START",
	"HIGHLIGHTED_COLOUR",
	"HIGHLIGHTED_FONT",
	"HIGHLIGHTED_FONT_COLOUR",
	"HIGHLIGHTED_FONT_COLOUR_START",
	"HIGHLIGHTED_POSITION",
	"HIGHLIGHTED_POSITION_START",
	"HIGHLIGHTED_SIZE",
	"HIGHLIGHTED_SIZE_START",
	"INHERIT",
	"ITEM_NUMBER",
	"JUSTIFY_OFFSET",
	"OBJECT_ID",
	"OFFSET_TIME",
	"POSITION_END",
	"POSITION_START",
	"READ_SCRIPT_FILE",
	"SIZE",
	"SIZE_END",
	"SIZE_START",
	"STRETCH_GRAPHIC",
	"S{*****>>>",
	"TEXT",
	"TEXT_JUSTIFY",
	"TEXTURE_ENUM",
	"TIME_LENGTH",
	"TYPE",
	"WORD_WRAP",
	"MAX_UI_FILE_TAGS"
};

/* The objects other scripts inherit from. */
UI_OBJECT *common_ui_object;

UI_OBJECT *read_ui_designer_script_file(char *filename, UI_OBJECT *main_parent_object, int add_to_separate_script_file_objects);
float get_next_file_float_quantized(TAG_MEMORY_FILE *file);
int get_file_line_number(TAG_MEMORY_FILE *file);

// FUNCTION: 0x47da00
void read_common_ui_script_file(void)
{
	common_ui_object = read_ui_designer_script_file("UI\\COMOBJ\\COMOBJ.UI", 0, 0);
}

// FUNCTION: 0x47da20
UI_OBJECT *get_common_ui_object(void)
{
	return common_ui_object;
}

// FUNCTION: 0x47db00
UI_OBJECT *read_ui_designer_script_file(char *filename, UI_OBJECT *main_parent_object, int add_to_separate_script_file_objects)
{
	int object_count;
	UI_OBJECT *screen;
	TAG_MEMORY_FILE tag_file;
	UI_OBJECT *first_object;

	tag_file.type = TAG_FILE_ASCII;
	tag_file.file = safe_memory_file_open(ui_memory_pool, filename);
	object_count = 0;
	screen = 0;
	first_object = 0;
	if (tag_file.file)
	{
		UI_OBJECT *current_object;
		int current_parent_index;
		int tag;
		UI_OBJECT *parent_object[20];
		int eof;

		{
			int i;

			for (i = 0; i < 20; i++)
			{
				if (!i)
					parent_object[i] = main_parent_object;
				else
					parent_object[i] = 0;
			}
		}
		current_parent_index = 0;
		current_object = 0;
		eof = 0;

		while (!eof)
		{
			tag = get_next_file_tag(&tag_file, 5);
			switch (tag)
			{
				case FILE_TAG_END:
					eof = 1;
					break;
				case UI_FILE_TAG_TYPE:
				{
					int ui_type;

					ui_type = get_next_file_enum(&tag_file, ui_object_type_strings, NUM_UI_TYPES);
					current_object = create_ui_object(ui_type, ui_attr_end);
					if (parent_object[current_parent_index])
						fn_set_ui_object_parent[current_object->type](current_object, parent_object[current_parent_index]);
					if (ui_type == UI_TYPE_SCREEN)
						screen = current_object;
					if (!object_count)
						first_object = current_object;
					object_count++;
					break;
				}
				case UI_FILE_TAG_ANIMATION_TYPE:
				{
					int value;

					value = get_next_file_int(&tag_file);
					set_ui_object_t_value_increment_type(current_object, value);
					break;
				}
				case UI_FILE_TAG_AUTOSIZE:
				{
					int value;

					value = get_next_file_int(&tag_file);
					fn_set_ui_object_autosize[current_object->type](current_object, value);
					break;
				}
				case UI_FILE_TAG_CLEAR:
				{
					int value;

					value = get_next_file_int(&tag_file);
					fn_set_ui_object_clear[current_object->type](current_object, value);
					break;
				}
				case UI_FILE_TAG_CLOSE_BRACKET:
					current_object = parent_object[current_parent_index];
					parent_object[current_parent_index] = 0;
					current_parent_index--;
					break;
				case UI_FILE_TAG_COLOUR:
				{
					unsigned char red;
					unsigned char green;
					unsigned char blue;
					unsigned char alpha;

					red = get_next_file_int(&tag_file);
					green = get_next_file_int(&tag_file);
					blue = get_next_file_int(&tag_file);
					alpha = get_next_file_int(&tag_file);
					fn_set_ui_object_colour[current_object->type](current_object, red, green, blue, alpha);
					break;
				}
				case UI_FILE_TAG_COLOUR_START:
				{
					unsigned char red;
					unsigned char green;
					unsigned char blue;
					unsigned char alpha;

					red = get_next_file_int(&tag_file);
					green = get_next_file_int(&tag_file);
					blue = get_next_file_int(&tag_file);
					alpha = get_next_file_int(&tag_file);
					fn_set_ui_object_colour_start[current_object->type](current_object, red, green, blue, alpha);
					break;
				}
				case UI_FILE_TAG_COLOUR_END:
				{
					unsigned char red;
					unsigned char green;
					unsigned char blue;
					unsigned char alpha;

					red = get_next_file_int(&tag_file);
					green = get_next_file_int(&tag_file);
					blue = get_next_file_int(&tag_file);
					alpha = get_next_file_int(&tag_file);
					fn_set_ui_object_colour_end[current_object->type](current_object, red, green, blue, alpha);
					break;
				}
				case UI_FILE_TAG_CONNECTION:
				{
					char this_id[128];
					char connect_left_id[128];
					char connect_right_id[128];
					char connect_down_id[128];
					char connect_up_id[128];
					wchar_t wthis_id[128];
					wchar_t wconnect_left_id[128];
					wchar_t wconnect_right_id[128];
					wchar_t wconnect_down_id[128];
					wchar_t wconnect_up_id[128];
					UI_OBJECT *this_obj;
					UI_OBJECT *connect_left_obj;
					UI_OBJECT *connect_right_obj;
					UI_OBJECT *connect_down_obj;
					UI_OBJECT *connect_up_obj;

					get_next_file_string(&tag_file, this_id, 128);
					get_next_file_string(&tag_file, connect_up_id, 128);
					get_next_file_string(&tag_file, connect_down_id, 128);
					get_next_file_string(&tag_file, connect_left_id, 128);
					get_next_file_string(&tag_file, connect_right_id, 128);
					char_to_wchar(wthis_id, this_id);
					char_to_wchar(wconnect_up_id, connect_up_id);
					char_to_wchar(wconnect_down_id, connect_down_id);
					char_to_wchar(wconnect_left_id, connect_left_id);
					char_to_wchar(wconnect_right_id, connect_right_id);
					this_obj = get_ui_object(screen, wthis_id);
					connect_up_obj = get_ui_object(screen, wconnect_up_id);
					connect_down_obj = get_ui_object(screen, wconnect_down_id);
					connect_left_obj = get_ui_object(screen, wconnect_left_id);
					connect_right_obj = get_ui_object(screen, wconnect_right_id);
					if (this_obj)
					{
						fn_set_ui_object_up_connection[this_obj->type](this_obj, connect_up_obj);
						fn_set_ui_object_down_connection[this_obj->type](this_obj, connect_down_obj);
						fn_set_ui_object_left_connection[this_obj->type](this_obj, connect_left_obj);
						fn_set_ui_object_right_connection[this_obj->type](this_obj, connect_right_obj);
					}
					else
					{
#line 1359 "\modules5\ui\ui_sys\uiscript.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("cannot connect buttons to [%s]", wthis_id);
					}
					break;
				}
				case UI_FILE_TAG_CREATE_TEXTURE_GRAPHIC:
				case UI_FILE_TAG_CREATE_TEXTURE_GRAPHIC_COLLECTION:
				{
					char texture_filename[128];
					int load_type;
					int usage_flags;

					get_next_file_string(&tag_file, texture_filename, 128);
					load_type = get_next_file_int(&tag_file);
					if (get_next_file_int(&tag_file))
						usage_flags = 2;
					else
						usage_flags = 1;
					if (tag == UI_FILE_TAG_CREATE_TEXTURE_GRAPHIC_COLLECTION)
						create_ui_texture_graphic_collection(texture_filename, load_type, usage_flags);
					else
						create_ui_texture_graphic(texture_filename, load_type, usage_flags);
					break;
				}
				case UI_FILE_TAG_DRAWABLE:
				{
					int value;

					value = get_next_file_int(&tag_file);
					fn_set_ui_object_drawable[current_object->type](current_object, value);
					break;
				}
				case UI_FILE_TAG_FLIP_GRAPHIC:
				{
					int x_flip;
					int y_flip;

					x_flip = get_next_file_int(&tag_file);
					y_flip = get_next_file_int(&tag_file);
					set_object_attributes(current_object, ui_attr_flip_graphic, x_flip, y_flip, ui_attr_end);
					break;
				}
				case UI_FILE_TAG_FONT:
				{
					int value;

					value = get_next_file_int(&tag_file);
					fn_set_ui_object_font_type[current_object->type](current_object, value);
					break;
				}
				case UI_FILE_TAG_FONT_COLOUR:
				{
					unsigned char red;
					unsigned char green;
					unsigned char blue;
					unsigned char alpha;

					red = get_next_file_int(&tag_file);
					green = get_next_file_int(&tag_file);
					blue = get_next_file_int(&tag_file);
					alpha = get_next_file_int(&tag_file);
					fn_set_ui_object_font_colour[current_object->type](current_object, red, green, blue, alpha);
					break;
				}
				case UI_FILE_TAG_FONT_COLOUR_START:
				{
					unsigned char red;
					unsigned char green;
					unsigned char blue;
					unsigned char alpha;

					red = get_next_file_int(&tag_file);
					green = get_next_file_int(&tag_file);
					blue = get_next_file_int(&tag_file);
					alpha = get_next_file_int(&tag_file);
					fn_set_ui_object_font_colour_start[current_object->type](current_object, red, green, blue, alpha);
					break;
				}
				case UI_FILE_TAG_HIGHLIGHTED_COLOUR:
				{
					unsigned char red;
					unsigned char green;
					unsigned char blue;
					unsigned char alpha;

					red = get_next_file_int(&tag_file);
					green = get_next_file_int(&tag_file);
					blue = get_next_file_int(&tag_file);
					alpha = get_next_file_int(&tag_file);
					fn_set_ui_object_highlighted_colour[current_object->type](current_object, red, green, blue, alpha);
					break;
				}
				case UI_FILE_TAG_HIGHLIGHTED_FONT:
				{
					int value;

					value = get_next_file_int(&tag_file);
					fn_set_ui_object_highlighted_font_type[current_object->type](current_object, value);
					break;
				}
				case UI_FILE_TAG_HIGHLIGHTED_FONT_COLOUR:
				{
					unsigned char red;
					unsigned char green;
					unsigned char blue;
					unsigned char alpha;

					red = get_next_file_int(&tag_file);
					green = get_next_file_int(&tag_file);
					blue = get_next_file_int(&tag_file);
					alpha = get_next_file_int(&tag_file);
					fn_set_ui_object_highlighted_font_colour[current_object->type](current_object, red, green, blue, alpha);
					break;
				}
				case UI_FILE_TAG_HIGHLIGHTED_FONT_COLOUR_START:
				{
					unsigned char red;
					unsigned char green;
					unsigned char blue;
					unsigned char alpha;

					red = get_next_file_int(&tag_file);
					green = get_next_file_int(&tag_file);
					blue = get_next_file_int(&tag_file);
					alpha = get_next_file_int(&tag_file);
					fn_set_ui_object_highlighted_font_colour_start[current_object->type](current_object, red, green, blue, alpha);
					break;
				}
				case UI_FILE_TAG_HIGHLIGHTED_POSITION:
				case UI_FILE_TAG_HIGHLIGHTED_POSITION_START:
				case UI_FILE_TAG_HIGHLIGHTED_SIZE:
				case UI_FILE_TAG_HIGHLIGHTED_SIZE_START:
					break;
				case UI_FILE_TAG_ITEM_NUMBER:
				{
					int value;

					value = get_next_file_int(&tag_file);
					fn_set_ui_object_item_number[current_object->type](current_object, value);
					break;
				}
				case UI_FILE_TAG_JUSTIFY_OFFSET:
				{
					float x;
					float y;

					x = get_next_file_float_quantized(&tag_file);
					y = get_next_file_float_quantized(&tag_file);
					set_object_attributes(current_object, ui_attr_justify_offset, x, y, ui_attr_end);
					break;
				}
				case UI_FILE_TAG_OBJECT_ID:
				{
					char id[64];
					wchar_t wid[64];

					get_next_file_string(&tag_file, id, 64);
					char_to_wchar(wid, id);
					fn_set_ui_object_id[current_object->type](current_object, wid);
					break;
				}
				case UI_FILE_TAG_OFFSET_TIME:
				{
					float value;

					value = get_next_file_float_quantized(&tag_file);
					set_ui_object_offset_time(current_object, value);
					break;
				}
				case UI_FILE_TAG_OPEN_BRACKET:
					current_parent_index++;
					parent_object[current_parent_index] = current_object;
					break;
				case UI_FILE_TAG_POSITION_END:
				{
					float x;
					float y;

					x = get_next_file_float_quantized(&tag_file);
					y = get_next_file_float_quantized(&tag_file);
					set_object_attributes(current_object, ui_attr_virtual_position_end, x, y, ui_attr_end);
					break;
				}
				case UI_FILE_TAG_POSITION_START:
				{
					float x;
					float y;

					x = get_next_file_float_quantized(&tag_file);
					y = get_next_file_float_quantized(&tag_file);
					set_object_attributes(current_object, ui_attr_virtual_position_start, x, y, ui_attr_end);
					break;
				}
				case UI_FILE_TAG_READ_SCRIPT_FILE:
				{
					char read_filename[64];

					get_next_file_string(&tag_file, read_filename, 64);
					if (parent_object[current_parent_index])
						current_object = read_ui_designer_script_file(read_filename, parent_object[current_parent_index], 1);
					else
						current_object = read_ui_designer_script_file(read_filename, parent_object[current_parent_index], 0);
					break;
				}
				case UI_FILE_TAG_SIZE:
				{
					float x;
					float y;

					x = get_next_file_float_quantized(&tag_file);
					y = get_next_file_float_quantized(&tag_file);
					set_object_attributes(current_object, ui_attr_virtual_size, x, y, ui_attr_end);
					break;
				}
				case UI_FILE_TAG_SIZE_START:
				{
					float x;

					x = get_next_file_float_quantized(&tag_file);
					/* source uncertain: the inner block only gives y its stack slot */
					{
						float y;

						y = get_next_file_float_quantized(&tag_file);
						set_object_attributes(current_object, ui_attr_size_start, x, y, ui_attr_end);
					}
					break;
				}
				case UI_FILE_TAG_SIZE_END:
				{
					float w;
					float h;

					w = get_next_file_float_quantized(&tag_file);
					h = get_next_file_float_quantized(&tag_file);
					fn_set_ui_object_x_size_end[current_object->type](current_object, w);
					fn_set_ui_object_y_size_end[current_object->type](current_object, h);
					break;
				}
				case UI_FILE_TAG_STRETCH_GRAPHIC:
				{
					int stretch;

					stretch = get_next_file_int(&tag_file);
					set_object_attributes(current_object, ui_attr_stretch_graphic, stretch, ui_attr_end);
					break;
				}
				case UI_FILE_TAG_TEXT:
				{
					char enum_string[128];
					int text_enum;
					int text_array_size;
					wchar_t **text_array_tags;

					text_array_tags = get_ui_system_text_array_tags();
					text_enum = 0;
					text_array_size = get_ui_system_text_array_size();
					get_next_file_string(&tag_file, enum_string, 128);
					/* source uncertain: this block too, FR2 has the array inside the if */
					{
						wchar_t wenum_string[128];

						if (strcmp(enum_string, "0") && text_array_tags)
						{
							char_to_wchar(wenum_string, enum_string);
							text_enum = get_enum_from_unicode_string(wenum_string, text_array_tags, text_array_size);
						}
					}
					fn_set_ui_object_text_enum[current_object->type](current_object, text_enum);
					break;
				}
				case UI_FILE_TAG_TEXTURE_ENUM:
				{
					char texture_filename[128];
					int texture_enum;

					get_next_file_string(&tag_file, texture_filename, 128);
					texture_enum = get_texture_graphic_enum_from_filename(texture_filename);
					if (texture_enum)
						fn_set_ui_object_texture_graphic_enum[current_object->type](current_object, texture_enum);
					else if (strcmp(texture_filename, "none"))
					{
#line 1864 "\modules5\ui\ui_sys\uiscript.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("could not find specified texture graphic enum %s specified in file %s", texture_filename, filename);
					}
					break;
				}
				case UI_FILE_TAG_TEXT_JUSTIFY:
				{
					int value;

					value = get_next_file_int(&tag_file);
					fn_set_ui_object_text_justify[current_object->type](current_object, value);
					break;
				}
				case UI_FILE_TAG_TIME_LENGTH:
				{
					float value;

					value = get_next_file_float_quantized(&tag_file);
					set_ui_object_time_length(current_object, value);
					break;
				}
				case UI_FILE_TAG_WORD_WRAP:
				{
					int word_wrap;

					word_wrap = get_next_file_float(&tag_file);
					fn_set_ui_object_text_word_wrap[current_object->type](current_object, word_wrap);
					break;
				}
				case UI_FILE_TAG_INHERIT:
				{
					char id[64];
					wchar_t wid[64];
					UI_OBJECT *prototype;

					prototype = 0;
					get_next_file_string(&tag_file, id, 64);
					char_to_wchar(wid, id);
					if (common_ui_object)
						prototype = get_ui_object(common_ui_object, wid);
					if (screen && !prototype)
						prototype = get_ui_object(screen, wid);
					if (prototype)
					{
						current_object = copy_ui_object(prototype);
						if (parent_object[current_parent_index])
							fn_set_ui_object_parent[current_object->type](current_object, parent_object[current_parent_index]);
					}
					else
					{
						int line;

						line = get_file_line_number(&tag_file);
#line 1954 "\modules5\ui\ui_sys\uiscript.c"
						set_error_location(__FILE__, __LINE__, 0);
						error_printf("\n\n......INHERIT FAILED....... \n.....Prototype object not found.....\n\n\nFILE : %s\nLINE : %d\nGIVEN PROTOTYPE ID : %s", filename, line, id);
					}
					break;
				}
				default:
				{
					int line;
					char word[256];

					get_next_file_word(&tag_file, word, 256);
					line = get_file_line_number(&tag_file) + 1;
#line 1973 "\modules5\ui\ui_sys\uiscript.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("\n\n.....Unrecognised UI TAG.....\n FILE : %s\n LINE : %i \n ERROR_TAG : \"%s\"", filename, line, word);
					break;
				}
			}
		}

		safe_memory_file_close(ui_memory_pool, tag_file.file);
	}
	else
	{
#line 1983 "\modules5\ui\ui_sys\uiscript.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("unable to open ui file  %s", filename);
	}
	return first_object;
}

// FUNCTION: 0x47e5b0
UI_OBJECT *read_ui_script_file(char *filename)
{
	return read_ui_designer_script_file(filename, 0, 0);
}

// FUNCTION: 0x47e5c0
float get_next_file_float_quantized(TAG_MEMORY_FILE *file)
{
	float val;

	val = get_next_file_float(file);
	quantize_value(&val, 0.00024414062f);
	return val;
}

/* The number of line ends in a file up to the position it is read at. */
// FUNCTION: 0x47e5f0
int get_file_line_number(TAG_MEMORY_FILE *file)
{
	char *ptr = (char *)file->file->file_start;
	char *end = (char *)file->file->file_current;
	int line = 0;

	while (ptr != end)
	{
		if (*ptr == '\n')
			line++;
		ptr++;
	}

	return line;
}
