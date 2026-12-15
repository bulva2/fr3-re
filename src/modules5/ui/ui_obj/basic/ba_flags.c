/* Object 201: basic objects' flags, item numbers, id and time values.
   \modules5\ui\ui_obj\basic\ba_flags.c: file name from Total Immersion Racing by link order; names are FR2's (blur: ours). */

#include <string.h>
#include <safemem.h>
#include <safestr.h>
#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x486130
void set_basic_ui_object_state(UI_OBJECT *obj, int state)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->state != state)
		basic->state = state;
}

// FUNCTION: 0x486170
int get_basic_ui_object_state(UI_OBJECT *obj)
{
	return obj->data.basic->state;
}

// FUNCTION: 0x486180
void set_basic_ui_object_drawable(UI_OBJECT *obj, int flag)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->drawable != flag)
		basic->drawable = flag;
}

// FUNCTION: 0x4861c0
int get_basic_ui_object_drawable(UI_OBJECT *obj)
{
	return obj->data.basic->drawable;
}

// FUNCTION: 0x4861d0
void set_basic_ui_object_list_item(UI_OBJECT *obj, int flag)
{
	obj->data.basic->list_item = flag;
}

// FUNCTION: 0x486200
int get_basic_ui_object_list_item(UI_OBJECT *obj)
{
	return obj->data.basic->list_item;
}

// FUNCTION: 0x486210
void set_basic_ui_object_item_number(UI_OBJECT *obj, int item_number)
{
	obj->data.basic->item_number = item_number;
}

// FUNCTION: 0x486220
int get_basic_ui_object_item_number(UI_OBJECT *obj)
{
	return obj->data.basic->item_number;
}

// FUNCTION: 0x486230
void set_basic_ui_object_item_number2(UI_OBJECT *obj, int item_number2)
{
	obj->data.basic->item_number2 = item_number2;
}

// FUNCTION: 0x486240
int get_basic_ui_object_item_number2(UI_OBJECT *obj)
{
	return obj->data.basic->item_number2;
}

// FUNCTION: 0x486250
void set_basic_ui_object_id(UI_OBJECT *obj, wchar_t *text)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (text)
	{
		int length = wcslen(text);

		if (basic->object_id)
		{
			if (wcslen(basic->object_id) < length)
			{
				safe_free(ui_memory_pool, basic->object_id);
				basic->object_id = safe_malloc_aligned_memory(ui_memory_pool, length * 2 + 2, 0);
			}
		}
		else
			basic->object_id = safe_malloc_aligned_memory(ui_memory_pool, length * 2 + 2, 0);
		safe_wcscpy(basic->object_id, length + 1, text);
	}
	else if (basic->object_id)
	{
		if (basic->object_id)	/* sic: tested twice */
			memset(basic->object_id, 0, 4);
	}
}

// FUNCTION: 0x486310
wchar_t *get_basic_ui_object_id(UI_OBJECT *obj)
{
	return obj->data.basic->object_id;
}

// FUNCTION: 0x486320
void set_basic_ui_object_clear(UI_OBJECT *obj, int flag)
{
	obj->data.basic->clear = flag;
}

// FUNCTION: 0x486350
int get_basic_ui_object_clear(UI_OBJECT *obj)
{
	return obj->data.basic->clear;
}

// FUNCTION: 0x486360
void set_basic_ui_object_disabled(UI_OBJECT *obj, int flag)
{
	obj->data.basic->disabled = flag;
}

// FUNCTION: 0x486380
int get_basic_ui_object_disabled(UI_OBJECT *obj)
{
	return obj->data.basic->disabled;
}

// FUNCTION: 0x486390
void set_basic_ui_object_virtual_coords(UI_OBJECT *obj, int flag)
{
	obj->data.basic->virtual_coords = flag;
}

// FUNCTION: 0x4863c0
int get_basic_ui_object_virtual_coords(UI_OBJECT *obj)
{
	return obj->data.basic->virtual_coords;
}

// FUNCTION: 0x4863d0
void set_basic_ui_object_highlighted(UI_OBJECT *obj, int flag)
{
	obj->data.basic->highlighted = flag;
}

// FUNCTION: 0x4863f0
int get_basic_ui_object_highlighted(UI_OBJECT *obj)
{
	return obj->data.basic->highlighted;
}

// FUNCTION: 0x486400
void set_basic_ui_object_blur_t_value(UI_OBJECT *obj, float t)
{
	obj->data.basic->t[UI_TIME_BLUR] = t;
}

// FUNCTION: 0x486420
float get_basic_ui_object_blur_t_value(UI_OBJECT *obj)
{
	return obj->data.basic->t[UI_TIME_BLUR];
}

// FUNCTION: 0x486430
void set_basic_ui_object_blur_t_value_increment_type(UI_OBJECT *obj, int t_value_increment_type)
{
	obj->data.basic->t_value_increment_type[UI_TIME_BLUR] = t_value_increment_type;
}

// FUNCTION: 0x486440
int get_basic_ui_object_blur_t_value_increment_type(UI_OBJECT *obj)
{
	return obj->data.basic->t_value_increment_type[UI_TIME_BLUR];
}

// FUNCTION: 0x486450
void set_basic_ui_object_blur_time_length(UI_OBJECT *obj, float time_length)
{
	obj->data.basic->time_length[UI_TIME_BLUR] = time_length;
}

// FUNCTION: 0x486470
float get_basic_ui_object_blur_time_length(UI_OBJECT *obj)
{
	return obj->data.basic->time_length[UI_TIME_BLUR];
}

// FUNCTION: 0x486480
void set_basic_ui_object_blur_start_time(UI_OBJECT *obj, float start_time)
{
	obj->data.basic->start_time[UI_TIME_BLUR] = start_time;
}

// FUNCTION: 0x4864a0
float get_basic_ui_object_blur_start_time(UI_OBJECT *obj)
{
	return obj->data.basic->start_time[UI_TIME_BLUR];
}

// FUNCTION: 0x4864b0
void set_basic_ui_object_blur_offset_time(UI_OBJECT *obj, float offset_time)
{
	obj->data.basic->offset_time[UI_TIME_BLUR] = offset_time;
}

// FUNCTION: 0x4864d0
float get_basic_ui_object_blur_offset_time(UI_OBJECT *obj)
{
	return obj->data.basic->offset_time[UI_TIME_BLUR];
}

// FUNCTION: 0x4864e0
void set_basic_ui_object_colour_t_value(UI_OBJECT *obj, float t)
{
	obj->data.basic->t[UI_TIME_COLOUR] = t;
}

// FUNCTION: 0x486500
float get_basic_ui_object_colour_t_value(UI_OBJECT *obj)
{
	return obj->data.basic->t[UI_TIME_COLOUR];
}

// FUNCTION: 0x486510
void set_basic_ui_object_colour_t_value_increment_type(UI_OBJECT *obj, int t_value_increment_type)
{
	obj->data.basic->t_value_increment_type[UI_TIME_COLOUR] = t_value_increment_type;
}

// FUNCTION: 0x486520
int get_basic_ui_object_colour_t_value_increment_type(UI_OBJECT *obj)
{
	return obj->data.basic->t_value_increment_type[UI_TIME_COLOUR];
}

// FUNCTION: 0x486530
void set_basic_ui_object_colour_time_length(UI_OBJECT *obj, float time_length)
{
	obj->data.basic->time_length[UI_TIME_COLOUR] = time_length;
}

// FUNCTION: 0x486550
float get_basic_ui_object_colour_time_length(UI_OBJECT *obj)
{
	return obj->data.basic->time_length[UI_TIME_COLOUR];
}

// FUNCTION: 0x486560
void set_basic_ui_object_colour_start_time(UI_OBJECT *obj, float start_time)
{
	obj->data.basic->start_time[UI_TIME_COLOUR] = start_time;
}

// FUNCTION: 0x486580
float get_basic_ui_object_colour_start_time(UI_OBJECT *obj)
{
	return obj->data.basic->start_time[UI_TIME_COLOUR];
}

// FUNCTION: 0x486590
void set_basic_ui_object_colour_offset_time(UI_OBJECT *obj, float offset_time)
{
	obj->data.basic->offset_time[UI_TIME_COLOUR] = offset_time;
}

// FUNCTION: 0x4865b0
float get_basic_ui_object_colour_offset_time(UI_OBJECT *obj)
{
	return obj->data.basic->offset_time[UI_TIME_COLOUR];
}

// FUNCTION: 0x4865c0
void set_basic_ui_object_position_t_value(UI_OBJECT *obj, float t)
{
	obj->data.basic->t[UI_TIME_POSITION] = t;
}

// FUNCTION: 0x4865e0
float get_basic_ui_object_position_t_value(UI_OBJECT *obj)
{
	return obj->data.basic->t[UI_TIME_POSITION];
}

// FUNCTION: 0x4865f0
void set_basic_ui_object_position_t_value_increment_type(UI_OBJECT *obj, int t_value_increment_type)
{
	obj->data.basic->t_value_increment_type[UI_TIME_POSITION] = t_value_increment_type;
}

// FUNCTION: 0x486600
int get_basic_ui_object_position_t_value_increment_type(UI_OBJECT *obj)
{
	return obj->data.basic->t_value_increment_type[UI_TIME_POSITION];
}

// FUNCTION: 0x486610
void set_basic_ui_object_position_time_length(UI_OBJECT *obj, float time_length)
{
	obj->data.basic->time_length[UI_TIME_POSITION] = time_length;
}

// FUNCTION: 0x486630
float get_basic_ui_object_position_time_length(UI_OBJECT *obj)
{
	return obj->data.basic->time_length[UI_TIME_POSITION];
}

// FUNCTION: 0x486640
void set_basic_ui_object_position_start_time(UI_OBJECT *obj, float start_time)
{
	obj->data.basic->start_time[UI_TIME_POSITION] = start_time;
}

// FUNCTION: 0x486660
float get_basic_ui_object_position_start_time(UI_OBJECT *obj)
{
	return obj->data.basic->start_time[UI_TIME_POSITION];
}

// FUNCTION: 0x486670
void set_basic_ui_object_position_offset_time(UI_OBJECT *obj, float offset_time)
{
	obj->data.basic->offset_time[UI_TIME_POSITION] = offset_time;
}

// FUNCTION: 0x486690
float get_basic_ui_object_position_offset_time(UI_OBJECT *obj)
{
	return obj->data.basic->offset_time[UI_TIME_POSITION];
}

// FUNCTION: 0x4866a0
void set_basic_ui_object_size_t_value(UI_OBJECT *obj, float t)
{
	obj->data.basic->t[UI_TIME_SIZE] = t;
}

// FUNCTION: 0x4866c0
float get_basic_ui_object_size_t_value(UI_OBJECT *obj)
{
	return obj->data.basic->t[UI_TIME_SIZE];
}

// FUNCTION: 0x4866d0
void set_basic_ui_object_size_t_value_increment_type(UI_OBJECT *obj, int t_value_increment_type)
{
	obj->data.basic->t_value_increment_type[UI_TIME_SIZE] = t_value_increment_type;
}

// FUNCTION: 0x4866e0
int get_basic_ui_object_size_t_value_increment_type(UI_OBJECT *obj)
{
	return obj->data.basic->t_value_increment_type[UI_TIME_SIZE];
}

// FUNCTION: 0x4866f0
void set_basic_ui_object_size_time_length(UI_OBJECT *obj, float time_length)
{
	obj->data.basic->time_length[UI_TIME_SIZE] = time_length;
}

// FUNCTION: 0x486710
float get_basic_ui_object_size_time_length(UI_OBJECT *obj)
{
	return obj->data.basic->time_length[UI_TIME_SIZE];
}

// FUNCTION: 0x486720
void set_basic_ui_object_size_start_time(UI_OBJECT *obj, float start_time)
{
	obj->data.basic->start_time[UI_TIME_SIZE] = start_time;
}

// FUNCTION: 0x486740
float get_basic_ui_object_size_start_time(UI_OBJECT *obj)
{
	return obj->data.basic->start_time[UI_TIME_SIZE];
}

// FUNCTION: 0x486750
void set_basic_ui_object_size_offset_time(UI_OBJECT *obj, float offset_time)
{
	obj->data.basic->offset_time[UI_TIME_SIZE] = offset_time;
}

// FUNCTION: 0x486770
float get_basic_ui_object_size_offset_time(UI_OBJECT *obj)
{
	return obj->data.basic->offset_time[UI_TIME_SIZE];
}

// FUNCTION: 0x486780
void set_basic_ui_object_animating_blur_flag(UI_OBJECT *obj, int flag)
{
	obj->data.basic->animating_flag[UI_TIME_BLUR] = flag;
}

// FUNCTION: 0x486790
int get_basic_ui_object_animating_blur_flag(UI_OBJECT *obj)
{
	return obj->data.basic->animating_flag[UI_TIME_BLUR];
}

// FUNCTION: 0x4867a0
void set_basic_ui_object_animating_colour_flag(UI_OBJECT *obj, int flag)
{
	obj->data.basic->animating_flag[UI_TIME_COLOUR] = flag;
}

// FUNCTION: 0x4867b0
int get_basic_ui_object_animating_colour_flag(UI_OBJECT *obj)
{
	return obj->data.basic->animating_flag[UI_TIME_COLOUR];
}

// FUNCTION: 0x4867c0
void set_basic_ui_object_animating_position_flag(UI_OBJECT *obj, int flag)
{
	obj->data.basic->animating_flag[UI_TIME_POSITION] = flag;
}

// FUNCTION: 0x4867d0
int get_basic_ui_object_animating_position_flag(UI_OBJECT *obj)
{
	return obj->data.basic->animating_flag[UI_TIME_POSITION];
}

// FUNCTION: 0x4867e0
void set_basic_ui_object_animating_size_flag(UI_OBJECT *obj, int flag)
{
	obj->data.basic->animating_flag[UI_TIME_SIZE] = flag;
}

// FUNCTION: 0x4867f0
int get_basic_ui_object_animating_size_flag(UI_OBJECT *obj)
{
	return obj->data.basic->animating_flag[UI_TIME_SIZE];
}

// FUNCTION: 0x486800
void overload_basic_ui_object_flag_functions(int type)
{
	fn_set_ui_object_state[type] = set_basic_ui_object_state;
	fn_get_ui_object_state[type] = get_basic_ui_object_state;
	fn_set_ui_object_drawable[type] = set_basic_ui_object_drawable;
	fn_get_ui_object_drawable[type] = get_basic_ui_object_drawable;
	fn_set_ui_object_list_item[type] = set_basic_ui_object_list_item;
	fn_get_ui_object_list_item[type] = get_basic_ui_object_list_item;
	fn_set_ui_object_item_number[type] = set_basic_ui_object_item_number;
	fn_get_ui_object_item_number[type] = get_basic_ui_object_item_number;
	fn_set_ui_object_item_number2[type] = set_basic_ui_object_item_number2;
	fn_get_ui_object_item_number2[type] = get_basic_ui_object_item_number2;
	fn_set_ui_object_id[type] = set_basic_ui_object_id;
	fn_get_ui_object_id[type] = get_basic_ui_object_id;
	fn_set_ui_object_clear[type] = set_basic_ui_object_clear;
	fn_get_ui_object_clear[type] = get_basic_ui_object_clear;
	fn_set_ui_object_disabled[type] = set_basic_ui_object_disabled;
	fn_get_ui_object_disabled[type] = get_basic_ui_object_disabled;
	fn_set_ui_object_virtual_coords[type] = set_basic_ui_object_virtual_coords;
	fn_get_ui_object_virtual_coords[type] = get_basic_ui_object_virtual_coords;
	fn_set_ui_object_highlighted[type] = set_basic_ui_object_highlighted;
	fn_get_ui_object_highlighted[type] = get_basic_ui_object_highlighted;
	fn_set_ui_object_blur_t_value[type] = set_basic_ui_object_blur_t_value;
	fn_get_ui_object_blur_t_value[type] = get_basic_ui_object_blur_t_value;
	fn_set_ui_object_blur_t_value_increment_type[type] = set_basic_ui_object_blur_t_value_increment_type;
	fn_get_ui_object_blur_t_value_increment_type[type] = get_basic_ui_object_blur_t_value_increment_type;
	fn_set_ui_object_blur_time_length[type] = set_basic_ui_object_blur_time_length;
	fn_get_ui_object_blur_time_length[type] = get_basic_ui_object_blur_time_length;
	fn_set_ui_object_blur_start_time[type] = set_basic_ui_object_blur_start_time;
	fn_get_ui_object_blur_start_time[type] = get_basic_ui_object_blur_start_time;
	fn_set_ui_object_blur_offset_time[type] = set_basic_ui_object_blur_offset_time;
	fn_get_ui_object_blur_offset_time[type] = get_basic_ui_object_blur_offset_time;
	fn_set_ui_object_colour_t_value[type] = set_basic_ui_object_colour_t_value;
	fn_get_ui_object_colour_t_value[type] = get_basic_ui_object_colour_t_value;
	fn_set_ui_object_colour_t_value_increment_type[type] = set_basic_ui_object_colour_t_value_increment_type;
	fn_get_ui_object_colour_t_value_increment_type[type] = get_basic_ui_object_colour_t_value_increment_type;
	fn_set_ui_object_colour_time_length[type] = set_basic_ui_object_colour_time_length;
	fn_get_ui_object_colour_time_length[type] = get_basic_ui_object_colour_time_length;
	fn_set_ui_object_colour_start_time[type] = set_basic_ui_object_colour_start_time;
	fn_get_ui_object_colour_start_time[type] = get_basic_ui_object_colour_start_time;
	fn_set_ui_object_colour_offset_time[type] = set_basic_ui_object_colour_offset_time;
	fn_get_ui_object_colour_offset_time[type] = get_basic_ui_object_colour_offset_time;
	fn_set_ui_object_position_t_value[type] = set_basic_ui_object_position_t_value;
	fn_get_ui_object_position_t_value[type] = get_basic_ui_object_position_t_value;
	fn_set_ui_object_position_t_value_increment_type[type] = set_basic_ui_object_position_t_value_increment_type;
	fn_get_ui_object_position_t_value_increment_type[type] = get_basic_ui_object_position_t_value_increment_type;
	fn_set_ui_object_position_time_length[type] = set_basic_ui_object_position_time_length;
	fn_get_ui_object_position_time_length[type] = get_basic_ui_object_position_time_length;
	fn_set_ui_object_position_start_time[type] = set_basic_ui_object_position_start_time;
	fn_get_ui_object_position_start_time[type] = get_basic_ui_object_position_start_time;
	fn_set_ui_object_position_offset_time[type] = set_basic_ui_object_position_offset_time;
	fn_get_ui_object_position_offset_time[type] = get_basic_ui_object_position_offset_time;
	fn_set_ui_object_size_t_value[type] = set_basic_ui_object_size_t_value;
	fn_get_ui_object_size_t_value[type] = get_basic_ui_object_size_t_value;
	fn_set_ui_object_size_t_value_increment_type[type] = set_basic_ui_object_size_t_value_increment_type;
	fn_get_ui_object_size_t_value_increment_type[type] = get_basic_ui_object_size_t_value_increment_type;
	fn_set_ui_object_size_time_length[type] = set_basic_ui_object_size_time_length;
	fn_get_ui_object_size_time_length[type] = get_basic_ui_object_size_time_length;
	fn_set_ui_object_size_start_time[type] = set_basic_ui_object_size_start_time;
	fn_get_ui_object_size_start_time[type] = get_basic_ui_object_size_start_time;
	fn_set_ui_object_size_offset_time[type] = set_basic_ui_object_size_offset_time;
	fn_get_ui_object_size_offset_time[type] = get_basic_ui_object_size_offset_time;
	fn_set_ui_object_animating_blur_flag[type] = set_basic_ui_object_animating_blur_flag;
	fn_get_ui_object_animating_blur_flag[type] = get_basic_ui_object_animating_blur_flag;
	fn_set_ui_object_animating_colour_flag[type] = set_basic_ui_object_animating_colour_flag;
	fn_get_ui_object_animating_colour_flag[type] = get_basic_ui_object_animating_colour_flag;
	fn_set_ui_object_animating_position_flag[type] = set_basic_ui_object_animating_position_flag;
	fn_get_ui_object_animating_position_flag[type] = get_basic_ui_object_animating_position_flag;
	fn_set_ui_object_animating_size_flag[type] = set_basic_ui_object_animating_size_flag;
	fn_get_ui_object_animating_size_flag[type] = get_basic_ui_object_animating_size_flag;
	fn_set_ui_object_sound_effect[type] = 0;
	fn_get_ui_object_sound_effect[type] = 0;
}
