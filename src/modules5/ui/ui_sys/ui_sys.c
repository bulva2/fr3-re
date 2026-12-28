/* Object 175: the UI system: the pool of UI objects, the default object of each type, the arrays of texts, texture graphics
   and fonts that scripts refer to by number, and finding and copying objects.
   \modules5\ui\ui_sys\ui_sys.c: file name from the binary; names are FR2's, except ui_activateapp_callback,
   copy_ui_object_data and copy_ui_object (FR3 only, ours). */

#include <string.h>
#include <wchar.h>
#include <callback.h>
#include <debug.h>
#include <file_tag.h>
#include <memalloc.h>
#include <safemem.h>
#include <ui_attrs.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <uicolour.h>
#include <wstring.h>

int ui_installed = 0;
MEMORY_POOL ui_memory_pool = NO_MEMORY_POOL;
UI_OBJECT *ui_objects = 0;
UI_OBJECT *first_free_ui_object = 0;
UI_OBJECT *first_used_ui_object = 0;
wchar_t **application_text_translation_array_tags = 0;
wchar_t **application_text_translation_array = 0;
int application_text_translation_array_size = 0;
void **application_texture_graphic_array = 0;
wchar_t **application_texture_graphic_filenames_array = 0;
int application_texture_graphic_array_size = 0;
wchar_t **application_font_names_array = 0;
int application_font_names_array_size = 0;

UI_OBJECT *default_ui_text_object;
UI_OBJECT *default_ui_area_object;
UI_OBJECT *default_ui_graphic_object;
UI_OBJECT *default_ui_button_object;
UI_OBJECT *default_ui_screen_object;
UI_OBJECT *default_ui_listbox_object;

void initialise_system_ui_objects(int num_ui_objects);
void deinitialise_system_ui_objects(void);
void ui_activateapp_callback(int active);
void check_no_ui_objects_use_dying_texture_graphic(void *texture_graphic);
UI_OBJECT *internal_get_ui_object(UI_OBJECT *obj, wchar_t *id);

// FUNCTION: 0x47c9a0
void initialise_ui_system(int num_ui_objects)
{
	ui_memory_pool = create_memory_pool("UI System");
	ui_set_master_viewport(-1.0f, -1.0f, -1.0f, -1.0f);
	initialise_ui_colours();
	ui_installed = 1;
	initialise_system_ui_objects(num_ui_objects);
	initialise_ui_global_functions();
	initialise_ui_graphics();
	add_activateapp_callback(ui_activateapp_callback);
	set_texture_graphic_destroyed_function(check_no_ui_objects_use_dying_texture_graphic);
	default_ui_area_object = create_ui_object(UI_TYPE_AREA,
		ui_attr_clear, 0,
		ui_attr_colour, 255, 255, 255, 255,
		ui_attr_drawable, 1,
		ui_attr_flip_graphic, 0, 0,
		ui_attr_font_type, 0,
		ui_attr_font_colour, default_unselected_text_colour.r, default_unselected_text_colour.g, default_unselected_text_colour.b, default_unselected_text_colour.a,
		ui_attr_highlighted, 0,
		ui_attr_highlighted_colour, 255, 255, 255, 255,
		ui_attr_highlighted_font_type, -1,
		ui_attr_highlighted_font_colour, default_unselected_text_colour.r, default_unselected_text_colour.g, default_unselected_text_colour.b, default_unselected_text_colour.a,
		ui_attr_highlighted_notify_on, NOTIFY_TYPE_BUTTON_EITHER,
		ui_attr_item_number, -1,
		ui_attr_item_number2, -1,
		ui_attr_notify_on, NOTIFY_TYPE_BUTTON_DOWN,
		ui_attr_object_id, 0,
		ui_attr_selected_colour, 255, 255, 255, 255,
		ui_attr_selected_font_colour, default_unselected_text_colour.r, default_unselected_text_colour.g, default_unselected_text_colour.b, default_unselected_text_colour.a,
		ui_attr_selected_font_type, -1,
		ui_attr_state, UI_OBJECT_STATE_OFF,
		ui_attr_text_justify, 0,
		ui_attr_text_word_wrap, 0,
		ui_attr_tab_width, 0.1,
		ui_attr_text_rotation, 0.0,
		ui_attr_virtual_position, 0.0, 0.0,
		ui_attr_virtual_size, 1.0, 1.0,
		ui_attr_justify_offset, 0.0, 0.0,
		ui_attr_stretch_graphic, 1,
		ui_attr_colour_offset_time, 0.0,
		ui_attr_position_offset_time, 0.0,
		ui_attr_size_offset_time, 0.0,
		ui_attr_colour_start_time, 0.0,
		ui_attr_position_start_time, 0.0,
		ui_attr_size_start_time, 0.0,
		ui_attr_colour_time_length, 1.0,
		ui_attr_position_time_length, 1.0,
		ui_attr_size_time_length, 1.0,
		ui_attr_font_size_start, 1.0,
		ui_attr_font_size_end, 1.0,
		ui_attr_highlighted_font_size_start, 1.0,
		ui_attr_highlighted_font_size_end, 1.0,
		ui_attr_selected_font_size_start, 1.0,
		ui_attr_selected_font_size_end, 1.0,
		ui_attr_colour_t_value_increment_type, 0,
		ui_attr_position_t_value_increment_type, 0,
		ui_attr_size_t_value_increment_type, 0,
		ui_attr_end);
	default_ui_graphic_object = create_ui_object(UI_TYPE_GRAPHIC,
		ui_attr_clear, 0,
		ui_attr_colour, 255, 255, 255, 255,
		ui_attr_drawable, 1,
		ui_attr_flip_graphic, 0, 0,
		ui_attr_highlighted, 0,
		ui_attr_highlighted_notify_on, NOTIFY_TYPE_BUTTON_EITHER,
		ui_attr_notify_on, NOTIFY_TYPE_BUTTON_DOWN,
		ui_attr_state, UI_OBJECT_STATE_OFF,
		ui_attr_virtual_position, 0.0, 0.0,
		ui_attr_virtual_size, 1.0, 1.0,
		ui_attr_stretch_graphic, 1,
		ui_attr_colour_offset_time, 0.0,
		ui_attr_position_offset_time, 0.0,
		ui_attr_size_offset_time, 0.0,
		ui_attr_colour_start_time, 0.0,
		ui_attr_position_start_time, 0.0,
		ui_attr_size_start_time, 0.0,
		ui_attr_colour_time_length, 1.0,
		ui_attr_position_time_length, 1.0,
		ui_attr_size_time_length, 1.0,
		ui_attr_colour_t_value_increment_type, 0,
		ui_attr_position_t_value_increment_type, 0,
		ui_attr_size_t_value_increment_type, 0,
		ui_attr_end);
	default_ui_button_object = create_ui_object(UI_TYPE_BUTTON,
		ui_attr_clear, 0,
		ui_attr_colour, 255, 255, 255, 255,
		ui_attr_drawable, 1,
		ui_attr_flip_graphic, 0, 0,
		ui_attr_font_type, 0,
		ui_attr_font_colour, default_unselected_text_colour.r, default_unselected_text_colour.g, default_unselected_text_colour.b, default_unselected_text_colour.a,
		ui_attr_highlighted, 0,
		ui_attr_highlighted_colour, 255, 255, 255, 255,
		ui_attr_highlighted_font_type, -1,
		ui_attr_highlighted_font_colour, default_unselected_text_colour.r, default_unselected_text_colour.g, default_unselected_text_colour.b, default_unselected_text_colour.a,
		ui_attr_highlighted_notify_on, NOTIFY_TYPE_BUTTON_EITHER,
		ui_attr_item_number, -1,
		ui_attr_item_number2, -1,
		ui_attr_notify_on, NOTIFY_TYPE_BUTTON_DOWN,
		ui_attr_object_id, 0,
		ui_attr_selected_colour, 255, 255, 255, 255,
		ui_attr_selected_font_colour, default_unselected_text_colour.r, default_unselected_text_colour.g, default_unselected_text_colour.b, default_unselected_text_colour.a,
		ui_attr_selected_font_type, -1,
		ui_attr_state, UI_OBJECT_STATE_OFF,
		ui_attr_text_justify, 0,
		ui_attr_text_word_wrap, 0,
		ui_attr_tab_width, 0.1,
		ui_attr_text_rotation, 0.0,
		ui_attr_virtual_position, 0.0, 0.0,
		ui_attr_virtual_size, 1.0, 1.0,
		ui_attr_justify_offset, 0.0, 0.0,
		ui_attr_stretch_graphic, 1,
		ui_attr_colour_offset_time, 0.0,
		ui_attr_position_offset_time, 0.0,
		ui_attr_size_offset_time, 0.0,
		ui_attr_colour_start_time, 0.0,
		ui_attr_position_start_time, 0.0,
		ui_attr_size_start_time, 0.0,
		ui_attr_colour_time_length, 1.0,
		ui_attr_position_time_length, 1.0,
		ui_attr_size_time_length, 1.0,
		ui_attr_font_size_start, 1.0,
		ui_attr_font_size_end, 1.0,
		ui_attr_highlighted_font_size_start, 1.0,
		ui_attr_highlighted_font_size_end, 1.0,
		ui_attr_selected_font_size_start, 1.0,
		ui_attr_selected_font_size_end, 1.0,
		ui_attr_colour_t_value_increment_type, 0,
		ui_attr_position_t_value_increment_type, 0,
		ui_attr_size_t_value_increment_type, 0,
		ui_attr_end);
	default_ui_screen_object = create_ui_object(UI_TYPE_SCREEN,
		ui_attr_clear, 0,
		ui_attr_colour, 255, 255, 255, 255,
		ui_attr_drawable, 1,
		ui_attr_flip_graphic, 0, 0,
		ui_attr_highlighted, 0,
		ui_attr_highlighted_notify_on, NOTIFY_TYPE_BUTTON_EITHER,
		ui_attr_item_number, -1,
		ui_attr_item_number2, -1,
		ui_attr_notify_on, NOTIFY_TYPE_DISPLAYED,
		ui_attr_object_id, 0,
		ui_attr_state, UI_OBJECT_STATE_OFF,
		ui_attr_virtual_position, 0.0, 0.0,
		ui_attr_virtual_size, 1.0, 1.0,
		ui_attr_stretch_graphic, 1,
		ui_attr_colour_offset_time, 0.0,
		ui_attr_position_offset_time, 0.0,
		ui_attr_size_offset_time, 0.0,
		ui_attr_colour_start_time, 0.0,
		ui_attr_position_start_time, 0.0,
		ui_attr_size_start_time, 0.0,
		ui_attr_colour_time_length, 1.0,
		ui_attr_position_time_length, 1.0,
		ui_attr_size_time_length, 1.0,
		ui_attr_colour_t_value_increment_type, 0,
		ui_attr_position_t_value_increment_type, 0,
		ui_attr_size_t_value_increment_type, 0,
		ui_attr_end);
	default_ui_listbox_object = create_ui_object(UI_TYPE_LIST_BOX,
		ui_attr_clear, 0,
		ui_attr_colour, 255, 255, 255, 255,
		ui_attr_drawable, 1,
		ui_attr_flip_graphic, 0, 0,
		ui_attr_font_type, 0,
		ui_attr_font_colour, default_unselected_text_colour.r, default_unselected_text_colour.g, default_unselected_text_colour.b, default_unselected_text_colour.a,
		ui_attr_highlighted, 0,
		ui_attr_highlighted_colour, 255, 255, 255, 255,
		ui_attr_highlighted_font_type, -1,
		ui_attr_highlighted_font_colour, default_unselected_text_colour.r, default_unselected_text_colour.g, default_unselected_text_colour.b, default_unselected_text_colour.a,
		ui_attr_highlighted_notify_on, NOTIFY_TYPE_BUTTON_EITHER,
		ui_attr_list_box_y_space, 0.0,
		ui_attr_item_number, -1,
		ui_attr_item_number2, -1,
		ui_attr_notify_on, NOTIFY_TYPE_BUTTON_DOWN,
		ui_attr_object_id, 0,
		ui_attr_selected_colour, 255, 255, 255, 255,
		ui_attr_selected_font_colour, default_unselected_text_colour.r, default_unselected_text_colour.g, default_unselected_text_colour.b, default_unselected_text_colour.a,
		ui_attr_selected_font_type, -1,
		ui_attr_state, UI_OBJECT_STATE_OFF,
		ui_attr_text_justify, 0,
		ui_attr_text_word_wrap, 0,
		ui_attr_tab_width, 0.1,
		ui_attr_text_rotation, 0.0,
		ui_attr_virtual_position, 0.0, 0.0,
		ui_attr_virtual_size, 1.0, 1.0,
		ui_attr_justify_offset, 0.0, 0.0,
		ui_attr_stretch_graphic, 1,
		ui_attr_colour_offset_time, 0.0,
		ui_attr_position_offset_time, 0.0,
		ui_attr_size_offset_time, 0.0,
		ui_attr_colour_start_time, 0.0,
		ui_attr_position_start_time, 0.0,
		ui_attr_size_start_time, 0.0,
		ui_attr_colour_time_length, 1.0,
		ui_attr_position_time_length, 1.0,
		ui_attr_size_time_length, 1.0,
		ui_attr_font_size_start, 1.0,
		ui_attr_font_size_end, 1.0,
		ui_attr_highlighted_font_size_start, 1.0,
		ui_attr_highlighted_font_size_end, 1.0,
		ui_attr_selected_font_size_start, 1.0,
		ui_attr_selected_font_size_end, 1.0,
		ui_attr_colour_t_value_increment_type, 0,
		ui_attr_position_t_value_increment_type, 0,
		ui_attr_size_t_value_increment_type, 0,
		ui_attr_end);
	default_ui_text_object = create_ui_object(UI_TYPE_TEXT,
		ui_attr_clear, 0,
		ui_attr_drawable, 1,
		ui_attr_font_type, 0,
		ui_attr_font_colour, default_unselected_text_colour.r, default_unselected_text_colour.g, default_unselected_text_colour.b, default_unselected_text_colour.a,
		ui_attr_highlighted, 0,
		ui_attr_highlighted_font_type, -1,
		ui_attr_highlighted_font_colour, default_unselected_text_colour.r, default_unselected_text_colour.g, default_unselected_text_colour.b, default_unselected_text_colour.a,
		ui_attr_highlighted_notify_on, NOTIFY_TYPE_BUTTON_EITHER,
		ui_attr_item_number, -1,
		ui_attr_item_number2, -1,
		ui_attr_notify_on, NOTIFY_TYPE_BUTTON_DOWN,
		ui_attr_object_id, 0,
		ui_attr_selected_font_colour, default_unselected_text_colour.r, default_unselected_text_colour.g, default_unselected_text_colour.b, default_unselected_text_colour.a,
		ui_attr_selected_font_type, -1,
		ui_attr_state, UI_OBJECT_STATE_OFF,
		ui_attr_text_justify, 0,
		ui_attr_text_word_wrap, 0,
		ui_attr_tab_width, 0.1,
		ui_attr_text_rotation, 0.0,
		ui_attr_virtual_position, 0.0, 0.0,
		ui_attr_virtual_size, 1.0, 1.0,
		ui_attr_justify_offset, 0.0, 0.0,
		ui_attr_colour_offset_time, 0.0,
		ui_attr_position_offset_time, 0.0,
		ui_attr_size_offset_time, 0.0,
		ui_attr_colour_start_time, 0.0,
		ui_attr_position_start_time, 0.0,
		ui_attr_size_start_time, 0.0,
		ui_attr_colour_time_length, 1.0,
		ui_attr_position_time_length, 1.0,
		ui_attr_size_time_length, 1.0,
		ui_attr_font_size_start, 1.0,
		ui_attr_font_size_end, 1.0,
		ui_attr_highlighted_font_size_start, 1.0,
		ui_attr_highlighted_font_size_end, 1.0,
		ui_attr_selected_font_size_start, 1.0,
		ui_attr_selected_font_size_end, 1.0,
		ui_attr_colour_t_value_increment_type, 0,
		ui_attr_position_t_value_increment_type, 0,
		ui_attr_size_t_value_increment_type, 0,
		ui_attr_end);
	initialise_file_tag_database(5, 0, 43, ui_file_tag_strings);
}

// FUNCTION: 0x47d170
void deinitialise_ui_system(void)
{
	ui_installed = 0;
	deinitialise_ui_graphics();
	deinitialise_system_ui_objects();
}

// FUNCTION: 0x47d190
void initialise_system_ui_objects(int num_ui_objects)
{
	int size = num_ui_objects * sizeof(UI_OBJECT);
	int i;

	ui_objects = safe_malloc_aligned_memory(ui_memory_pool, size, 0);
	memset(ui_objects, 0, size);

	for (i = 0; i < num_ui_objects; i++)
	{
		if (i < num_ui_objects - 1)
			ui_objects[i].succ = &ui_objects[i + 1];
		if (i > 0)
			ui_objects[i].pred = &ui_objects[i - 1];
	}

	first_used_ui_object = 0;
	first_free_ui_object = ui_objects;
}

// FUNCTION: 0x47d240
void deinitialise_system_ui_objects(void)
{
	UI_OBJECT *this_object = first_used_ui_object;

	while (this_object)
	{
		this_object = first_used_ui_object->succ;
		destroy_ui_object(first_used_ui_object);
		first_used_ui_object = this_object;
	}

	safe_free(ui_memory_pool, ui_objects);
	ui_objects = 0;
	first_free_ui_object = 0;
	first_used_ui_object = 0;
}

// FUNCTION: 0x47d290
UI_OBJECT *get_free_ui_object(void)
{
	UI_OBJECT *new = first_free_ui_object;

	if (new)
	{
		first_free_ui_object = new->succ;
		if (first_free_ui_object)
			first_free_ui_object->pred = 0;
		new->succ = first_used_ui_object;
		if (first_used_ui_object)
			first_used_ui_object->pred = new;
		first_used_ui_object = new;
	}
	else
	{
#line 580 "\modules5\ui\ui_sys\ui_sys.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to get a free ui_object.");
	}
	return new;
}

// FUNCTION: 0x47d300
void set_free_ui_object(UI_OBJECT *obj)
{
	obj->type = UI_TYPE_UNKNOWN;
	obj->data.data = 0;
	if (obj->pred)
		obj->pred->succ = obj->succ;
	else
		first_used_ui_object = obj->succ;
	if (obj->succ)
		obj->succ->pred = obj->pred;
	obj->succ = first_free_ui_object;
	if (obj->succ)
		obj->succ->pred = obj;
	first_free_ui_object = obj;
	obj->pred = 0;
}

// FUNCTION: 0x47d370
void ui_activateapp_callback(int active)
{
}

// FUNCTION: 0x47d390
UI_OBJECT *get_ui_default_object(int type)
{
	switch (type)
	{
		case UI_TYPE_AREA:
			return default_ui_area_object;
		case UI_TYPE_GRAPHIC:
			return default_ui_graphic_object;
		case UI_TYPE_BUTTON:
			return default_ui_button_object;
		case UI_TYPE_TEXT:
			return default_ui_text_object;
		case UI_TYPE_SCREEN:
			return default_ui_screen_object;
		case UI_TYPE_LIST_BOX:
			return default_ui_listbox_object;
	}

	return 0;
}

// FUNCTION: 0x47d400
void copy_ui_defaults(int type, UI_OBJECT *obj)
{
	UI_OBJECT *default_ui_object;

	switch (type)
	{
		case UI_TYPE_BUTTON:
			default_ui_object = default_ui_button_object;
			break;
		case UI_TYPE_TEXT:
			default_ui_object = default_ui_text_object;
			break;
		case UI_TYPE_SCREEN:
			default_ui_object = default_ui_screen_object;
			break;
		case UI_TYPE_LIST_BOX:
			default_ui_object = default_ui_listbox_object;
			break;
		case UI_TYPE_GRAPHIC:
			default_ui_object = default_ui_graphic_object;
			break;
		case UI_TYPE_AREA:
		case UI_TYPE_BASIC:
		default:
			default_ui_object = default_ui_area_object;
			break;
	}

	if (default_ui_object)
		memcpy(obj->data.basic, default_ui_object->data.basic, sizeof(BASIC_UI_OBJECT));
	switch (type)
	{
		case UI_TYPE_BUTTON:
			obj->data.button->left_connection = 0;
			obj->data.button->right_connection = 0;
			obj->data.button->up_connection = 0;
			obj->data.button->down_connection = 0;
			obj->data.button->link_1b4 = 0;
		case UI_TYPE_AREA:
			if (default_ui_object)
				memcpy(obj->data.area, default_ui_object->data.area, sizeof(AREA_UI_OBJECT));
			break;
		case UI_TYPE_GRAPHIC:
			if (default_ui_object)
				memcpy(obj->data.graphic, default_ui_object->data.graphic, sizeof(GRAPHIC_UI_OBJECT));
			break;
		case UI_TYPE_TEXT:
			if (default_ui_object)
				memcpy(obj->data.text, default_ui_object->data.text, sizeof(TEXT_UI_OBJECT));
			break;
		case UI_TYPE_SCREEN:
			if (default_ui_object)
				memcpy(obj->data.screen, default_ui_object->data.screen, sizeof(SCREEN_UI_OBJECT));
			break;
		case UI_TYPE_LIST_BOX:
			if (default_ui_object)
				memcpy(obj->data.list, default_ui_object->data.list, sizeof(LIST_UI_OBJECT));
			break;
	}

	obj->data.basic->parent = 0;
	obj->data.basic->child = 0;
	obj->data.basic->next = 0;
	obj->data.basic->prev = 0;
	obj->data.basic->animating_flag[UI_TIME_COLOUR] = 0;
	obj->data.basic->animating_flag[UI_TIME_POSITION] = 0;
	obj->data.basic->animating_flag[UI_TIME_SIZE] = 0;
	obj->data.basic->function = 0;
	obj->data.basic->highlighted_function = 0;
	obj->data.basic->draw_function = 0;
	obj->data.basic->time_function[UI_TIME_COLOUR] = 0;
	obj->data.basic->time_function[UI_TIME_POSITION] = 0;
	obj->data.basic->time_function[UI_TIME_SIZE] = 0;
	obj->data.basic->association = 0;
}

// FUNCTION: 0x47d650
void check_no_ui_objects_use_dying_texture_graphic(void *texture_graphic)
{
	UI_OBJECT *obj = first_used_ui_object;

	while (obj)
	{
		if (fn_get_ui_object_texture_graphic[obj->type](obj) == texture_graphic)
		{
#line 883 "\modules5\ui\ui_sys\ui_sys.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("texture graphic is still in use by UI");
		}
		obj = fn_get_ui_object_next[obj->type](obj);
	}
}

// FUNCTION: 0x47d6b0
void set_ui_system_text_array(wchar_t **text_array, wchar_t **text_tags_array, int size)
{
	application_text_translation_array = text_array;
	application_text_translation_array_tags = text_tags_array;
	application_text_translation_array_size = size;
}

// FUNCTION: 0x47d6d0
wchar_t **get_ui_system_text_array(void)
{
	return application_text_translation_array;
}

// FUNCTION: 0x47d6e0
wchar_t **get_ui_system_text_array_tags(void)
{
	return application_text_translation_array_tags;
}

// FUNCTION: 0x47d6f0
int get_ui_system_text_array_size(void)
{
	return application_text_translation_array_size;
}

// FUNCTION: 0x47d700
void set_ui_system_texture_graphic_array(void **texture_graphic_array, wchar_t **texture_graphic_filenames_array, int size)
{
	application_texture_graphic_array = texture_graphic_array;
	application_texture_graphic_filenames_array = texture_graphic_filenames_array;
	application_texture_graphic_array_size = size;
}

// FUNCTION: 0x47d720
void **get_ui_system_texture_graphic_array(void)
{
	return application_texture_graphic_array;
}

// FUNCTION: 0x47d730
wchar_t **get_ui_system_texture_graphic_filenames_array(void)
{
	return application_texture_graphic_filenames_array;
}

// FUNCTION: 0x47d740
int get_ui_system_texture_graphic_array_size(void)
{
	return application_texture_graphic_array_size;
}

// FUNCTION: 0x47d750
void *get_texture_graphic_from_enum(UI_OBJECT *obj)
{
	void *graphic = 0;
	int texture_enum = fn_get_ui_object_texture_graphic_enum[obj->type](obj);

	if (texture_enum > 0 && texture_enum < application_texture_graphic_array_size)
	{
		void **array = get_ui_system_texture_graphic_array();

		if (array)
			graphic = array[texture_enum];
	}
	return graphic;
}

// FUNCTION: 0x47d790
void set_ui_system_font_names_array(wchar_t **font_name_array, int size)
{
	application_font_names_array = font_name_array;
	application_font_names_array_size = size;
}

// FUNCTION: 0x47d7a0
wchar_t **get_ui_system_font_names_array(void)
{
	return application_font_names_array;
}

// FUNCTION: 0x47d7b0
int get_ui_system_font_names_array_size(void)
{
	return application_font_names_array_size;
}

// FUNCTION: 0x47d7c0
UI_OBJECT *get_ui_object(UI_OBJECT *obj, wchar_t *id)
{
	return internal_get_ui_object(obj, id);
}

// FUNCTION: 0x47d7d0
UI_OBJECT *internal_get_ui_object(UI_OBJECT *obj, wchar_t *id)
{
	UI_OBJECT *ret_object = 0;
	UI_OBJECT *child = fn_get_ui_object_child[obj->type](obj);
	UI_OBJECT *next = fn_get_ui_object_next[obj->type](obj);

	if (obj)
	{
		wchar_t *obj_id = fn_get_ui_object_id[obj->type](obj);

		if (obj_id && !wcscmp(obj_id, id))
			ret_object = obj;
	}
	if (!ret_object && child)
		ret_object = internal_get_ui_object(child, id);
	if (!ret_object && next)
		return internal_get_ui_object(next, id);
	return ret_object;
}

// FUNCTION: 0x47d850
UI_OBJECT *get_screen_ui_object(wchar_t *id)
{
	char temp[128];
	UI_OBJECT *obj = first_used_ui_object;
	UI_OBJECT *ret_object = 0;

	while (obj)
	{
		if (obj->type == UI_TYPE_SCREEN)
		{
			wchar_t *obj_id = fn_get_ui_object_id[obj->type](obj);

			if (obj_id && !wcscmp(obj_id, id))
			{
				ret_object = obj;
				break;
			}
		}
		obj = obj->succ;
	}

	if (!ret_object)
	{
		wchar_to_char(temp, id);
		ret_object = read_ui_script_file(temp);
	}
	return ret_object;
}

// FUNCTION: 0x47d900
void copy_ui_object_data(UI_OBJECT *obj, UI_OBJECT *source)
{
	switch (obj->type)
	{
		case UI_TYPE_AREA:
			copy_area_ui_object(obj, obj->data.area, source, source->data.area);
			break;
		case UI_TYPE_BASIC:
			copy_basic_ui_object(obj, obj->data.basic, source, source->data.basic);
			break;
		case UI_TYPE_BUTTON:
			copy_button_ui_object(obj, obj->data.area, source, source->data.area);
			break;
		case UI_TYPE_GRAPHIC:
			copy_graphic_ui_object(obj, obj->data.graphic, source, source->data.graphic);
			break;
		case UI_TYPE_TEXT:
			copy_text_ui_object(obj, obj->data.text, source, source->data.text);
			break;
		case UI_TYPE_SCREEN:
			copy_screen_ui_object(obj, obj->data.screen, source, source->data.screen);
			break;
		case UI_TYPE_LIST_BOX:
			copy_list_ui_object(obj, obj->data.list, source, source->data.list);
			break;
		default:
#line 1214 "\modules5\ui\ui_sys\ui_sys.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("--- UI Object copy ---\n Failed to recognise object type");
			break;
	}
}

/* Copies an object and its children. */
// FUNCTION: 0x47d9a0
UI_OBJECT *copy_ui_object(UI_OBJECT *source)
{
	UI_OBJECT *child;
	int type = source->type;
	UI_OBJECT *obj = create_ui_object(type, ui_attr_end);

	copy_ui_object_data(obj, source);
	child = fn_get_ui_object_child[source->type](source);

	while (child)
	{
		UI_OBJECT *new_child = copy_ui_object(child);

		fn_set_ui_object_parent[new_child->type](new_child, obj);
		child = fn_get_ui_object_next[child->type](child);
	}

	return obj;
}
