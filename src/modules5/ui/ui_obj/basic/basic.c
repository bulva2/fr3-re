/* Object 198: basic objects' shared helpers: precalculated positions and sizes, time values, copying.
   \modules5\ui\ui_obj\basic\basic.c. Names are ours, except insert_ui_object_into_parents_list (FR2). */

#include <string.h>
#include <debug.h>
#include <frametime.h>
#include <soundsys.h>
#include <ui_object.h>

int ui_time_stopped = 0;

// FUNCTION: 0x484d60
void set_ui_time_stopped(int stopped)
{
	ui_time_stopped = stopped;
}

// FUNCTION: 0x484d70
float get_ui_delta_time(void)
{
	float delta_time;

	if (ui_time_stopped)
		delta_time = 0.0f;
	else
		delta_time = frame_time;
	return delta_time;
}

// FUNCTION: 0x484db0
void update_precalculated_values(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	basic->t[UI_TIME_BLUR] = get_ui_object_bounded_blur_t_value(obj);
	basic->t[UI_TIME_COLOUR] = get_ui_object_bounded_colour_t_value(obj);
	basic->t[UI_TIME_POSITION] = get_ui_object_bounded_position_t_value(obj);
	basic->t[UI_TIME_SIZE] = get_ui_object_bounded_size_t_value(obj);
	basic->precalc_x = raw_get_basic_ui_object_x(obj);
	basic->precalc_y = raw_get_basic_ui_object_y(obj);
	basic->precalc_x_size = raw_get_basic_ui_object_x_size(obj);
	basic->precalc_y_size = raw_get_basic_ui_object_y_size(obj);
	basic->precalc_highlighted_x = raw_get_basic_ui_object_highlighted_x(obj);
	basic->precalc_highlighted_y = raw_get_basic_ui_object_highlighted_y(obj);
	basic->precalc_highlighted_x_size = raw_get_basic_ui_object_highlighted_x_size(obj);
	basic->precalc_highlighted_y_size = raw_get_basic_ui_object_highlighted_y_size(obj);
	basic->precalc_selected_x = raw_get_basic_ui_object_selected_x(obj);
	basic->precalc_selected_y = raw_get_basic_ui_object_selected_y(obj);
	basic->precalc_selected_x_size = raw_get_basic_ui_object_selected_x_size(obj);
	basic->precalc_selected_y_size = raw_get_basic_ui_object_selected_y_size(obj);
}

// FUNCTION: 0x484e70
void recursively_update_precalculated_values(UI_OBJECT *obj)
{
	BASIC_UI_OBJECT *basic = obj->data.basic;

	if (basic->child)
		recursively_update_precalculated_values(basic->child);
	if (basic->next)
		recursively_update_precalculated_values(basic->next);
	update_precalculated_values(obj);
}

// FUNCTION: 0x484ec0
void update_ui_object_sound_effect(UI_OBJECT *obj, int notify)
{
	if (fn_get_ui_object_sound_notify_on[obj->type](obj) == notify)
	{
		void *sound_effect = fn_get_ui_object_sound_effect[obj->type](obj);

		if (sound_effect)
			play_sound_instance(sound_effect, 0);
	}
}

// FUNCTION: 0x484f10
void update_basic_blur_time_value(UI_OBJECT *obj)
{
	float delta_time = get_ui_delta_time();
	BASIC_UI_OBJECT *basic;
	int time_type;

	if (delta_time > 0.5f)
		delta_time = 0.05f;
	time_type = UI_TIME_BLUR;
	basic = obj->data.basic;
	switch (basic->t_value_increment_type[time_type])
	{
		case 0:
			basic->start_time[time_type] += delta_time;
			if (basic->start_time[time_type] - basic->offset_time[time_type] > basic->time_length[time_type])
			{
				basic->t[time_type] = get_ui_object_bounded_blur_t_value(obj);
				fn_call_ui_object_time_blur_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				fn_set_ui_object_animating_blur_flag[obj->type](obj, 0);
			}
			break;
		case 1:
			basic->start_time[time_type] -= delta_time;
			if (basic->start_time[time_type] < 0.0f)
			{
				basic->t[time_type] = get_ui_object_bounded_blur_t_value(obj);
				fn_call_ui_object_time_blur_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				fn_set_ui_object_animating_blur_flag[obj->type](obj, 0);
			}
			break;
		case 2:
			basic->start_time[time_type] += delta_time;
			if (basic->start_time[time_type] - basic->offset_time[time_type] > basic->time_length[time_type])
			{
				basic->t[time_type] = get_ui_object_bounded_blur_t_value(obj);
				fn_call_ui_object_time_blur_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				fn_set_ui_object_blur_start_time[obj->type](obj, 0.0f);
				fn_set_ui_object_animating_blur_flag[obj->type](obj, 1);
			}
			break;
		case 3:
			basic->start_time[time_type] += delta_time;
			if (basic->start_time[time_type] - basic->offset_time[time_type] > basic->time_length[time_type])
			{
				basic->t[time_type] = get_ui_object_bounded_blur_t_value(obj);
				fn_call_ui_object_time_blur_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				basic->t_value_increment_type[time_type] = 4;
				fn_set_ui_object_animating_blur_flag[obj->type](obj, 1);
			}
			break;
		case 4:
			basic->start_time[time_type] -= delta_time;
			if (basic->start_time[time_type] < 0.0f)
			{
				basic->t[time_type] = get_ui_object_bounded_blur_t_value(obj);
				fn_call_ui_object_time_blur_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				basic->t_value_increment_type[time_type] = 3;
				fn_set_ui_object_blur_start_time[obj->type](obj, 0.0f);
				fn_set_ui_object_animating_blur_flag[obj->type](obj, 1);
			}
			break;
		default:
#line 276 "\modules5\ui\ui_obj\basic\basic.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unknown t_value_type %d", basic->t_value_increment_type[time_type]);
			break;
	}
}

// FUNCTION: 0x4851b0
void update_basic_colour_time_value(UI_OBJECT *obj)
{
	float delta_time = get_ui_delta_time();
	BASIC_UI_OBJECT *basic;
	int time_type;

	if (delta_time > 0.5f)
		delta_time = 0.05f;
	time_type = UI_TIME_COLOUR;
	basic = obj->data.basic;
	switch (basic->t_value_increment_type[time_type])
	{
		case 0:
			basic->start_time[time_type] += delta_time;
			if (basic->start_time[time_type] - basic->offset_time[time_type] > basic->time_length[time_type])
			{
				basic->t[time_type] = get_ui_object_bounded_colour_t_value(obj);
				fn_call_ui_object_time_colour_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				fn_set_ui_object_animating_colour_flag[obj->type](obj, 0);
			}
			break;
		case 1:
			basic->start_time[time_type] -= delta_time;
			if (basic->start_time[time_type] < 0.0f)
			{
				basic->t[time_type] = get_ui_object_bounded_colour_t_value(obj);
				fn_call_ui_object_time_colour_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				fn_set_ui_object_animating_colour_flag[obj->type](obj, 0);
			}
			break;
		case 2:
			basic->start_time[time_type] += delta_time;
			if (basic->start_time[time_type] - basic->offset_time[time_type] > basic->time_length[time_type])
			{
				basic->t[time_type] = get_ui_object_bounded_colour_t_value(obj);
				fn_call_ui_object_time_colour_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				fn_set_ui_object_colour_start_time[obj->type](obj, 0.0f);
				fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
			}
			break;
		case 3:
			basic->start_time[time_type] += delta_time;
			if (basic->start_time[time_type] - basic->offset_time[time_type] > basic->time_length[time_type])
			{
				basic->t[time_type] = get_ui_object_bounded_colour_t_value(obj);
				fn_call_ui_object_time_colour_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				basic->t_value_increment_type[time_type] = 4;
				fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
			}
			break;
		case 4:
			basic->start_time[time_type] -= delta_time;
			if (basic->start_time[time_type] < 0.0f)
			{
				basic->t[time_type] = get_ui_object_bounded_colour_t_value(obj);
				fn_call_ui_object_time_colour_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				basic->t_value_increment_type[time_type] = 3;
				fn_set_ui_object_colour_start_time[obj->type](obj, 0.0f);
				fn_set_ui_object_animating_colour_flag[obj->type](obj, 1);
			}
			break;
		default:
#line 416 "\modules5\ui\ui_obj\basic\basic.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unknown t_value_type %d", basic->t_value_increment_type[time_type]);
			break;
	}
}

// FUNCTION: 0x485470
void update_basic_position_time_value(UI_OBJECT *obj)
{
	float delta_time = get_ui_delta_time();
	BASIC_UI_OBJECT *basic;
	int time_type;

	if (delta_time > 0.5f)
		delta_time = 0.05f;
	time_type = UI_TIME_POSITION;
	basic = obj->data.basic;
	switch (basic->t_value_increment_type[time_type])
	{
		case 0:
			basic->start_time[time_type] += delta_time;
			if (basic->start_time[time_type] - basic->offset_time[time_type] > basic->time_length[time_type])
			{
				basic->t[time_type] = get_ui_object_bounded_position_t_value(obj);
				fn_call_ui_object_time_position_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
			}
			break;
		case 1:
			basic->start_time[time_type] -= delta_time;
			if (basic->start_time[time_type] < 0.0f)
			{
				basic->t[time_type] = get_ui_object_bounded_position_t_value(obj);
				fn_set_ui_object_animating_position_flag[obj->type](obj, 0);
				fn_call_ui_object_time_position_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
			}
			break;
		case 2:
			basic->start_time[time_type] += delta_time;
			if (basic->start_time[time_type] - basic->offset_time[time_type] > basic->time_length[time_type])
			{
				basic->t[time_type] = get_ui_object_bounded_position_t_value(obj);
				fn_call_ui_object_time_position_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				fn_set_ui_object_position_start_time[obj->type](obj, 0.0f);
				fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
			}
			break;
		case 3:
			basic->start_time[time_type] += delta_time;
			if (basic->start_time[time_type] - basic->offset_time[time_type] > basic->time_length[time_type])
			{
				basic->t[time_type] = get_ui_object_bounded_position_t_value(obj);
				fn_call_ui_object_time_position_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				basic->t_value_increment_type[time_type] = 4;
				fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
			}
			break;
		case 4:
			basic->start_time[time_type] -= delta_time;
			if (basic->start_time[time_type] < 0.0f)
			{
				basic->t[time_type] = get_ui_object_bounded_position_t_value(obj);
				fn_call_ui_object_time_position_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				basic->t_value_increment_type[time_type] = 3;
				fn_set_ui_object_position_start_time[obj->type](obj, 0.0f);
				fn_set_ui_object_animating_position_flag[obj->type](obj, 1);
			}
			break;
		default:
#line 559 "\modules5\ui\ui_obj\basic\basic.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unknown t_value_type %d", basic->t_value_increment_type[time_type]);
			break;
	}
}

// FUNCTION: 0x485720
void update_basic_size_time_value(UI_OBJECT *obj)
{
	float delta_time = get_ui_delta_time();
	BASIC_UI_OBJECT *basic;
	int time_type;

	if (delta_time > 0.5f)
		delta_time = 0.05f;
	time_type = UI_TIME_SIZE;
	basic = obj->data.basic;
	switch (basic->t_value_increment_type[time_type])
	{
		case 0:
			basic->start_time[time_type] += delta_time;
			if (basic->start_time[time_type] - basic->offset_time[time_type] > basic->time_length[time_type])
			{
				basic->t[time_type] = get_ui_object_bounded_size_t_value(obj);
				fn_call_ui_object_time_size_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
			}
			break;
		case 1:
			basic->start_time[time_type] -= delta_time;
			if (basic->start_time[time_type] < 0.0f)
			{
				basic->t[time_type] = get_ui_object_bounded_size_t_value(obj);
				fn_call_ui_object_time_size_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				fn_set_ui_object_animating_size_flag[obj->type](obj, 0);
			}
			break;
		case 2:
			basic->start_time[time_type] += delta_time;
			if (basic->start_time[time_type] - basic->offset_time[time_type] > basic->time_length[time_type])
			{
				basic->t[time_type] = get_ui_object_bounded_size_t_value(obj);
				fn_call_ui_object_time_size_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				fn_set_ui_object_size_start_time[obj->type](obj, 0.0f);
				fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
			}
			break;
		case 3:
			basic->start_time[time_type] += delta_time;
			if (basic->start_time[time_type] - basic->offset_time[time_type] > basic->time_length[time_type])
			{
				basic->t[time_type] = get_ui_object_bounded_size_t_value(obj);
				fn_call_ui_object_time_size_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				basic->t_value_increment_type[time_type] = 4;
				fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
			}
			break;
		case 4:
			basic->start_time[time_type] -= delta_time;
			if (basic->start_time[time_type] < 0.0f)
			{
				basic->t[time_type] = get_ui_object_bounded_size_t_value(obj);
				fn_call_ui_object_time_size_function[obj->type](obj, UI_OBJECT_STATE_OFF);
				update_ui_object_sound_effect(obj, NOTIFY_TYPE_ANIMATION_FINISHED);
				basic->t_value_increment_type[time_type] = 3;
				fn_set_ui_object_size_start_time[obj->type](obj, 0.0f);
				fn_set_ui_object_animating_size_flag[obj->type](obj, 1);
			}
			break;
		default:
#line 701 "\modules5\ui\ui_obj\basic\basic.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unknown t_value_type %d", basic->t_value_increment_type[time_type]);
			break;
	}
}

// FUNCTION: 0x4859d0
void get_ui_object_position_and_size(UI_OBJECT *obj, float *x, float *y, float *x_size, float *y_size)
{
	int state = fn_get_ui_object_state[obj->type](obj);

	if (fn_get_ui_object_highlighted[obj->type](obj))
		state = UI_OBJECT_STATE_HIGHLIGHTED;
	switch (state)
	{
		case UI_OBJECT_STATE_OFF:
			*x = fn_get_ui_object_x[obj->type](obj);
			*y = fn_get_ui_object_y[obj->type](obj);
			*x_size = fn_get_ui_object_x_size[obj->type](obj);
			*y_size = fn_get_ui_object_y_size[obj->type](obj);
			break;
		case UI_OBJECT_STATE_UNKNOWN:
		case UI_OBJECT_STATE_INVALID:
		default:
#line 763 "\modules5\ui\ui_obj\basic\basic.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid state for object");
			break;
		case UI_OBJECT_STATE_HIGHLIGHTED:
			*x = fn_get_ui_object_highlighted_x[obj->type](obj);
			*y = fn_get_ui_object_highlighted_y[obj->type](obj);
			*x_size = fn_get_ui_object_highlighted_x_size[obj->type](obj);
			*y_size = fn_get_ui_object_highlighted_y_size[obj->type](obj);
			break;
		case UI_OBJECT_STATE_ON:
			*x = fn_get_ui_object_selected_x[obj->type](obj);
			*y = fn_get_ui_object_selected_y[obj->type](obj);
			*x_size = fn_get_ui_object_selected_x_size[obj->type](obj);
			*y_size = fn_get_ui_object_selected_y_size[obj->type](obj);
			break;
	}
}

// FUNCTION: 0x485b10
float get_ui_object_start_t_value(UI_OBJECT *obj, int time_type)
{
	float t = 0.0f;
	int type = get_ui_object_t_value_increment_type(obj, time_type);

	switch (type)
	{
		case 0:
		case 2:
		case 3:
			t = 0.0f;
			break;
		case 1:
		case 4:
			t = 1.0f;
			break;
		default:
#line 806 "\modules5\ui\ui_obj\basic\basic.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unknown t_value_increment_type %d", type);
			break;
	}

	return t;
}

// FUNCTION: 0x485b90
float get_ui_object_end_t_value(UI_OBJECT *obj, int time_type)
{
	float t = 0.0f;
	int type = get_ui_object_t_value_increment_type(obj, time_type);

	switch (type)
	{
		case 0:
		case 2:
		case 3:
			t = 1.0f;
			break;
		case 1:
		case 4:
			t = 0.0f;
			break;
		default:
#line 851 "\modules5\ui\ui_obj\basic\basic.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("unknown t_value_increment_type %d", type);
			break;
	}

	return t;
}

// FUNCTION: 0x485c00
void copy_basic_ui_object(UI_OBJECT *obj, BASIC_UI_OBJECT *new_basic, UI_OBJECT *source, BASIC_UI_OBJECT *basic)
{
	wchar_t *object_id = new_basic->object_id;

	memcpy(new_basic, basic, sizeof(BASIC_UI_OBJECT));
	new_basic->association = 0;
	new_basic->parent = 0;
	new_basic->child = 0;
	new_basic->next = 0;
	new_basic->prev = 0;
	new_basic->object_id = object_id;
	if (basic->object_id)
		fn_set_ui_object_id[obj->type](obj, basic->object_id);
}

// FUNCTION: 0x485ca0
void move_ui_object_in_parents_list(UI_OBJECT *obj, UI_OBJECT *next)
{
	UI_OBJECT *parent = fn_get_ui_object_parent[obj->type](obj);
	UI_OBJECT *prev;
	UI_OBJECT *old_next = fn_get_ui_object_next[obj->type](obj);

	prev = fn_get_ui_object_prev[obj->type](obj);
	if (fn_get_ui_object_child[parent->type](parent) == obj)
		fn_set_ui_object_child[parent->type](parent, old_next);
	if (old_next)
		fn_set_ui_object_prev[old_next->type](old_next, prev);
	if (prev)
		fn_set_ui_object_next[prev->type](prev, old_next);
	fn_set_ui_object_next[obj->type](obj, 0);
	fn_set_ui_object_prev[obj->type](obj, 0);
	if (next)
	{
		prev = fn_get_ui_object_prev[next->type](next);
		fn_set_ui_object_prev[next->type](next, obj);
		if (prev)
			fn_set_ui_object_next[prev->type](prev, obj);
		else
			fn_set_ui_object_child[parent->type](parent, obj);
		fn_set_ui_object_next[obj->type](obj, next);
		fn_set_ui_object_prev[obj->type](obj, prev);
	}
	else
	{
		UI_OBJECT *child = fn_get_ui_object_child[parent->type](parent);

		fn_set_ui_object_child[parent->type](parent, obj);
		fn_set_ui_object_next[obj->type](obj, child);
		if (child)
			fn_set_ui_object_prev[child->type](child, obj);
	}
}
