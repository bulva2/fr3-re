/* Object 182: the default functions for flags and times, and the functions for all the times at once
   (the same object as ui_color.c).
   \modules5\ui\ui_sys\ui_funcs\ui_flags.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>
#include <debug.h>

SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_state[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_state[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_drawable[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_drawable[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_autosize[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_autosize[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_moveable[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_moveable[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_resizeable[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_resizeable[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_list_item[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_list_item[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_item_number[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_item_number[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_item_number2[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_item_number2[NUM_UI_TYPES];
SET_UI_OBJECT_TEXT_FUNCTION fn_set_ui_object_id[NUM_UI_TYPES];
GET_UI_OBJECT_TEXT_FUNCTION fn_get_ui_object_id[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_clear[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_clear[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_disabled[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_disabled[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_global[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_global[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_list_box_y_space[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_list_box_y_space[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_virtual_coords[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_virtual_coords[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_highlighted[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_highlighted[NUM_UI_TYPES];
SET_UI_OBJECT_REAL_COLOUR_FUNCTION fn_set_ui_object_start_real_colour[NUM_UI_TYPES];
GET_UI_OBJECT_REAL_COLOUR_FUNCTION fn_get_ui_object_start_real_colour[NUM_UI_TYPES];
SET_UI_OBJECT_REAL_COLOUR_FUNCTION fn_set_ui_object_end_real_colour[NUM_UI_TYPES];
GET_UI_OBJECT_REAL_COLOUR_FUNCTION fn_get_ui_object_end_real_colour[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_blur_t_value[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_blur_t_value[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_blur_t_value_increment_type[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_blur_t_value_increment_type[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_blur_time_length[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_blur_time_length[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_blur_start_time[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_blur_start_time[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_blur_offset_time[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_blur_offset_time[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_colour_t_value[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_colour_t_value[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_colour_t_value_increment_type[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_colour_t_value_increment_type[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_colour_time_length[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_colour_time_length[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_colour_start_time[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_colour_start_time[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_colour_offset_time[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_colour_offset_time[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_position_t_value[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_position_t_value[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_position_t_value_increment_type[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_position_t_value_increment_type[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_position_time_length[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_position_time_length[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_position_start_time[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_position_start_time[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_position_offset_time[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_position_offset_time[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_size_t_value[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_size_t_value[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_size_t_value_increment_type[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_size_t_value_increment_type[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_size_time_length[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_size_time_length[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_size_start_time[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_size_start_time[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_size_offset_time[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_size_offset_time[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_x_justify_offset[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_x_justify_offset[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_y_justify_offset[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_y_justify_offset[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_x_graphic_offset[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_x_graphic_offset[NUM_UI_TYPES];
SET_UI_OBJECT_FLOAT_FUNCTION fn_set_ui_object_y_graphic_offset[NUM_UI_TYPES];
GET_UI_OBJECT_FLOAT_FUNCTION fn_get_ui_object_y_graphic_offset[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_x_flip_graphic[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_x_flip_graphic[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_y_flip_graphic[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_y_flip_graphic[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_animating_blur_flag[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_animating_blur_flag[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_animating_colour_flag[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_animating_colour_flag[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_animating_position_flag[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_animating_position_flag[NUM_UI_TYPES];
SET_UI_OBJECT_INT_FUNCTION fn_set_ui_object_animating_size_flag[NUM_UI_TYPES];
GET_UI_OBJECT_INT_FUNCTION fn_get_ui_object_animating_size_flag[NUM_UI_TYPES];
SET_UI_OBJECT_SOUND_EFFECT_FUNCTION fn_set_ui_object_sound_effect[NUM_UI_TYPES];
GET_UI_OBJECT_SOUND_EFFECT_FUNCTION fn_get_ui_object_sound_effect[NUM_UI_TYPES];

// FUNCTION: 0x481250
void default_set_ui_object_flag(UI_OBJECT *obj, int flag)
{
}

// FUNCTION: 0x481260
int default_get_ui_object_flag(UI_OBJECT *obj)
{
	return 0;
}

// FUNCTION: 0x481270
void default_set_ui_object_id(UI_OBJECT *obj, wchar_t *id)
{
}

// FUNCTION: 0x481280
wchar_t *default_get_ui_object_id(UI_OBJECT *obj)
{
	return 0;
}

// FUNCTION: 0x481290
void default_set_ui_object_float_flag(UI_OBJECT *obj, float flag)
{
}

// FUNCTION: 0x4812a0
float default_get_ui_object_float_flag(UI_OBJECT *obj)
{
	return 0.0f;
}

// FUNCTION: 0x4812b0
void default_set_ui_object_real_colour(UI_OBJECT *obj, unsigned char blue, unsigned char green, unsigned char red, unsigned char alpha)
{
}

// FUNCTION: 0x4812c0
void default_get_ui_object_real_colour(UI_OBJECT *obj, unsigned char *blue, unsigned char *green, unsigned char *red, unsigned char *alpha)
{
}

// FUNCTION: 0x4812d0
void default_set_ui_object_sound_effect(UI_OBJECT *obj, void *sound_effect)
{
}

// FUNCTION: 0x4812e0
void *default_get_ui_object_sound_effect(UI_OBJECT *obj)
{
	return 0;
}

// FUNCTION: 0x4812f0
void set_ui_object_flags_default_functions(void)
{
	int i;

	/* The original leaves four tables alone: y_graphic_offset (both), get_animating_position_flag and
	   set_animating_size_flag. */
	for (i = 0; i < NUM_UI_TYPES; i++)
	{
		fn_set_ui_object_state[i] = default_set_ui_object_flag;
		fn_get_ui_object_state[i] = default_get_ui_object_flag;
		fn_set_ui_object_drawable[i] = default_set_ui_object_flag;
		fn_get_ui_object_drawable[i] = default_get_ui_object_flag;
		fn_set_ui_object_autosize[i] = default_set_ui_object_flag;
		fn_get_ui_object_autosize[i] = default_get_ui_object_flag;
		fn_set_ui_object_moveable[i] = default_set_ui_object_flag;
		fn_get_ui_object_moveable[i] = default_get_ui_object_flag;
		fn_set_ui_object_resizeable[i] = default_set_ui_object_flag;
		fn_get_ui_object_resizeable[i] = default_get_ui_object_flag;
		fn_set_ui_object_list_item[i] = default_set_ui_object_flag;
		fn_get_ui_object_list_item[i] = default_get_ui_object_flag;
		fn_set_ui_object_item_number[i] = default_set_ui_object_flag;
		fn_get_ui_object_item_number[i] = default_get_ui_object_flag;
		/* Set twice: two statements too many in the first half are what puts the original's stores in this order (which
		   table they repeat doesn't show). */
		fn_set_ui_object_item_number[i] = default_set_ui_object_flag;
		fn_get_ui_object_item_number[i] = default_get_ui_object_flag;
		fn_set_ui_object_item_number2[i] = default_set_ui_object_flag;
		fn_get_ui_object_item_number2[i] = default_get_ui_object_flag;
		fn_set_ui_object_id[i] = default_set_ui_object_id;
		fn_get_ui_object_id[i] = default_get_ui_object_id;
		fn_set_ui_object_clear[i] = default_set_ui_object_flag;
		fn_get_ui_object_clear[i] = default_get_ui_object_flag;
		fn_set_ui_object_disabled[i] = default_set_ui_object_flag;
		fn_get_ui_object_disabled[i] = default_get_ui_object_flag;
		fn_set_ui_object_global[i] = default_set_ui_object_flag;
		fn_get_ui_object_global[i] = default_get_ui_object_flag;
		fn_set_ui_object_list_box_y_space[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_list_box_y_space[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_virtual_coords[i] = default_set_ui_object_flag;
		fn_get_ui_object_virtual_coords[i] = default_get_ui_object_flag;
		fn_set_ui_object_highlighted[i] = default_set_ui_object_flag;
		fn_get_ui_object_highlighted[i] = default_get_ui_object_flag;
		fn_set_ui_object_start_real_colour[i] = default_set_ui_object_real_colour;
		fn_get_ui_object_start_real_colour[i] = default_get_ui_object_real_colour;
		fn_set_ui_object_end_real_colour[i] = default_set_ui_object_real_colour;
		fn_get_ui_object_end_real_colour[i] = default_get_ui_object_real_colour;
		fn_set_ui_object_blur_t_value[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_blur_t_value[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_blur_t_value_increment_type[i] = default_set_ui_object_flag;
		fn_get_ui_object_blur_t_value_increment_type[i] = default_get_ui_object_flag;
		fn_set_ui_object_blur_time_length[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_blur_time_length[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_blur_start_time[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_blur_start_time[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_blur_offset_time[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_blur_offset_time[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_colour_t_value[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_colour_t_value[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_colour_t_value_increment_type[i] = default_set_ui_object_flag;
		fn_get_ui_object_colour_t_value_increment_type[i] = default_get_ui_object_flag;
		fn_set_ui_object_colour_time_length[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_colour_time_length[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_colour_start_time[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_colour_start_time[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_colour_offset_time[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_colour_offset_time[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_position_t_value[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_position_t_value[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_position_t_value_increment_type[i] = default_set_ui_object_flag;
		fn_get_ui_object_position_t_value_increment_type[i] = default_get_ui_object_flag;
		fn_set_ui_object_position_time_length[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_position_time_length[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_position_start_time[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_position_start_time[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_position_offset_time[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_position_offset_time[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_size_t_value[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_size_t_value[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_size_t_value_increment_type[i] = default_set_ui_object_flag;
		fn_get_ui_object_size_t_value_increment_type[i] = default_get_ui_object_flag;
		fn_set_ui_object_size_time_length[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_size_time_length[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_size_start_time[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_size_start_time[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_size_offset_time[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_size_offset_time[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_x_justify_offset[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_x_justify_offset[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_x_graphic_offset[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_x_graphic_offset[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_y_justify_offset[i] = default_set_ui_object_float_flag;
		fn_get_ui_object_y_justify_offset[i] = default_get_ui_object_float_flag;
		fn_set_ui_object_x_flip_graphic[i] = default_set_ui_object_flag;
		fn_get_ui_object_x_flip_graphic[i] = default_get_ui_object_flag;
		fn_set_ui_object_y_flip_graphic[i] = default_set_ui_object_flag;
		fn_get_ui_object_y_flip_graphic[i] = default_get_ui_object_flag;
		fn_set_ui_object_animating_blur_flag[i] = default_set_ui_object_flag;
		fn_get_ui_object_animating_blur_flag[i] = default_get_ui_object_flag;
		fn_set_ui_object_animating_colour_flag[i] = default_set_ui_object_flag;
		fn_get_ui_object_animating_colour_flag[i] = default_get_ui_object_flag;
		fn_set_ui_object_animating_position_flag[i] = default_set_ui_object_flag;
		fn_get_ui_object_animating_size_flag[i] = default_get_ui_object_flag;
		fn_set_ui_object_sound_effect[i] = default_set_ui_object_sound_effect;
		fn_get_ui_object_sound_effect[i] = default_get_ui_object_sound_effect;
	}
}

// FUNCTION: 0x481570
void set_ui_object_t_value(UI_OBJECT *obj, float t)
{
	fn_set_ui_object_blur_t_value[obj->type](obj, t);
	fn_set_ui_object_colour_t_value[obj->type](obj, t);
	fn_set_ui_object_position_t_value[obj->type](obj, t);
	fn_set_ui_object_size_t_value[obj->type](obj, t);
}

// FUNCTION: 0x4815d0
float get_ui_object_t_value(UI_OBJECT *obj, int time_type)
{
	switch (time_type)
	{
		case UI_TIME_BLUR:
			return fn_get_ui_object_blur_t_value[obj->type](obj);
		case UI_TIME_COLOUR:
			return fn_get_ui_object_colour_t_value[obj->type](obj);
		case UI_TIME_POSITION:
			return fn_get_ui_object_position_t_value[obj->type](obj);
		case UI_TIME_SIZE:
			return fn_get_ui_object_size_t_value[obj->type](obj);
		default:
#line 517 "\modules5\ui\ui_sys\ui_funcs\ui_flags.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unhandle t_value_type %d", time_type);
			return 0.0f;
	}
}

// FUNCTION: 0x481650
void set_ui_object_t_value_increment_type(UI_OBJECT *obj, int type)
{
	fn_set_ui_object_blur_t_value_increment_type[obj->type](obj, type);
	fn_set_ui_object_colour_t_value_increment_type[obj->type](obj, type);
	fn_set_ui_object_position_t_value_increment_type[obj->type](obj, type);
	fn_set_ui_object_size_t_value_increment_type[obj->type](obj, type);
}

// FUNCTION: 0x4816a0
int get_ui_object_t_value_increment_type(UI_OBJECT *obj, int time_type)
{
	switch (time_type)
	{
		case UI_TIME_BLUR:
			return fn_get_ui_object_blur_t_value_increment_type[obj->type](obj);
		case UI_TIME_COLOUR:
			return fn_get_ui_object_colour_t_value_increment_type[obj->type](obj);
		case UI_TIME_POSITION:
			return fn_get_ui_object_position_t_value_increment_type[obj->type](obj);
		case UI_TIME_SIZE:
			return fn_get_ui_object_size_t_value_increment_type[obj->type](obj);
		default:
#line 559 "\modules5\ui\ui_sys\ui_funcs\ui_flags.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unhandle t_value_type %d", time_type);
			return -1;
	}
}

// FUNCTION: 0x481710
void set_ui_object_time_length(UI_OBJECT *obj, float time_length)
{
	fn_set_ui_object_blur_time_length[obj->type](obj, time_length);
	fn_set_ui_object_colour_time_length[obj->type](obj, time_length);
	fn_set_ui_object_position_time_length[obj->type](obj, time_length);
	fn_set_ui_object_size_time_length[obj->type](obj, time_length);
}

// FUNCTION: 0x481770
float get_ui_object_time_length(UI_OBJECT *obj, int time_type)
{
	switch (time_type)
	{
		case UI_TIME_BLUR:
			return fn_get_ui_object_blur_time_length[obj->type](obj);
		case UI_TIME_COLOUR:
			return fn_get_ui_object_colour_time_length[obj->type](obj);
		case UI_TIME_POSITION:
			return fn_get_ui_object_position_time_length[obj->type](obj);
		case UI_TIME_SIZE:
			return fn_get_ui_object_size_time_length[obj->type](obj);
		default:
#line 601 "\modules5\ui\ui_sys\ui_funcs\ui_flags.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unhandle t_value_type %d", time_type);
			return 0.0f;
	}
}

// FUNCTION: 0x4817f0
void set_ui_object_start_time(UI_OBJECT *obj, float start_time)
{
	fn_set_ui_object_blur_start_time[obj->type](obj, start_time);
	fn_set_ui_object_colour_start_time[obj->type](obj, start_time);
	fn_set_ui_object_position_start_time[obj->type](obj, start_time);
	fn_set_ui_object_size_start_time[obj->type](obj, start_time);
}

// FUNCTION: 0x481850
float get_ui_object_start_time(UI_OBJECT *obj, int time_type)
{
	switch (time_type)
	{
		case UI_TIME_BLUR:
			return fn_get_ui_object_blur_start_time[obj->type](obj);
		case UI_TIME_COLOUR:
			return fn_get_ui_object_colour_start_time[obj->type](obj);
		case UI_TIME_POSITION:
			return fn_get_ui_object_position_start_time[obj->type](obj);
		case UI_TIME_SIZE:
			return fn_get_ui_object_size_start_time[obj->type](obj);
		default:
#line 643 "\modules5\ui\ui_sys\ui_funcs\ui_flags.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unhandle t_value_type %d", time_type);
			return 0.0f;
	}
}

// FUNCTION: 0x4818d0
void set_ui_object_offset_time(UI_OBJECT *obj, float offset_time)
{
	fn_set_ui_object_blur_offset_time[obj->type](obj, offset_time);
	fn_set_ui_object_colour_offset_time[obj->type](obj, offset_time);
	fn_set_ui_object_position_offset_time[obj->type](obj, offset_time);
	fn_set_ui_object_size_offset_time[obj->type](obj, offset_time);
}

// FUNCTION: 0x481930
float get_ui_object_offset_time(UI_OBJECT *obj, int time_type)
{
	switch (time_type)
	{
		case UI_TIME_BLUR:
			return fn_get_ui_object_blur_offset_time[obj->type](obj);
		case UI_TIME_COLOUR:
			return fn_get_ui_object_colour_offset_time[obj->type](obj);
		case UI_TIME_POSITION:
			return fn_get_ui_object_position_offset_time[obj->type](obj);
		case UI_TIME_SIZE:
			return fn_get_ui_object_size_offset_time[obj->type](obj);
		default:
#line 685 "\modules5\ui\ui_sys\ui_funcs\ui_flags.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unhandle t_value_type %d", time_type);
			return 0.0f;
	}
}
