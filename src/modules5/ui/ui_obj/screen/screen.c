/* Object 216: the stack of open screens.
   \modules5\ui\ui_obj\screen\screen.c: file name from Total Immersion Racing; names are FR2's, except move_screen_to_stack_head and
   copy_screen_ui_object (FR3 only, ours). */

#include <ui_object.h>

static UI_OBJECT *screen_stack_head;
static UI_OBJECT *screen_stack_tail;
UI_OBJECT *current_screen;
static int screen_stack_size = 0;

// FUNCTION: 0x48b2c0
void push_ui_screen(UI_OBJECT *this_screen)
{
	UI_OBJECT *stack_search = screen_stack_head;

	current_screen = this_screen;

	while (stack_search)
	{
		if (stack_search == this_screen)
		{
			UI_OBJECT_NOTIFY_FUNCTION function;
			int first_screen = 1;

			stack_search = screen_stack_head;

			while (stack_search != this_screen)
			{
				pop_ui_screen(SCREEN_POP_STACK_MAINTANANCE);
				if (first_screen)
				{
					function = fn_get_ui_object_function[stack_search->type](stack_search);
					if (function)
						function(stack_search, (int)&stack_search->data.screen->screen_id);
					first_screen = 0;
				}
				stack_search = stack_search->stack_next;
			}

			recursively_autosize_object(this_screen);
			function = fn_get_ui_object_function[this_screen->type](this_screen);
			if (function)
				function(this_screen, (int)&this_screen->data.screen->screen_id);
			return;
		}
		stack_search = stack_search->stack_next;
	}

	this_screen->stack_next = screen_stack_head;
	if (!screen_stack_head)
	{
		SCREEN_UI_OBJECT *screen;
		UI_OBJECT_NOTIFY_FUNCTION function;

		screen_stack_head = this_screen;
		this_screen->stack_prev = 0;
		screen_stack_tail = this_screen;
		this_screen->stack_id = screen_stack_size++;
		screen = this_screen->data.screen;
		fn_set_ui_object_drawable[this_screen->type](this_screen, 1);
		recursively_autosize_object(this_screen);
		function = fn_get_ui_object_function[this_screen->type](this_screen);
		if (function && (fn_get_ui_object_notify_on[this_screen->type](this_screen) == NOTIFY_TYPE_DISPLAYED || fn_get_ui_object_notify_on[this_screen->type](this_screen) == NOTIFY_TYPE_BUTTON_EITHER))
			function(this_screen, (int)&screen->screen_id);
	}
	else
	{
		SCREEN_UI_OBJECT *screen;
		UI_OBJECT_NOTIFY_FUNCTION function;

		screen = screen_stack_head->data.screen;
		fn_set_ui_object_drawable[screen_stack_head->type](screen_stack_head, 0);
		function = fn_get_ui_object_function[screen_stack_head->type](screen_stack_head);
		if (function && (fn_get_ui_object_notify_on[screen_stack_head->type](screen_stack_head) == NOTIFY_TYPE_REMOVED || fn_get_ui_object_notify_on[screen_stack_head->type](screen_stack_head) == NOTIFY_TYPE_BUTTON_EITHER))
			function(screen_stack_head, (int)&screen->screen_id);
		screen_stack_head->stack_prev = this_screen;
		screen_stack_head = this_screen;
		this_screen->stack_id = screen_stack_size++;
		screen = this_screen->data.screen;
		fn_set_ui_object_drawable[this_screen->type](this_screen, 1);
		this_screen->stack_prev = 0;
		recursively_autosize_object(this_screen);
		function = fn_get_ui_object_function[this_screen->type](this_screen);
		if (function && (fn_get_ui_object_notify_on[this_screen->type](this_screen) == NOTIFY_TYPE_DISPLAYED || fn_get_ui_object_notify_on[this_screen->type](this_screen) == NOTIFY_TYPE_BUTTON_EITHER))
			function(this_screen, (int)&screen->screen_id);
	}
}

// FUNCTION: 0x48b4e0
void pop_ui_screen(int type)
{
	UI_OBJECT *obj;
	UI_OBJECT_NOTIFY_FUNCTION function;
	SCREEN_UI_OBJECT *screen;

	if (!screen_stack_head)
		return;
	obj = screen_stack_head;
	screen_stack_head = obj->stack_next;
	fn_set_ui_object_drawable[obj->type](obj, 0);
	screen = obj->data.screen;
	function = fn_get_ui_object_function[obj->type](obj);
	if (function && (fn_get_ui_object_notify_on[obj->type](obj) == NOTIFY_TYPE_REMOVED || fn_get_ui_object_notify_on[obj->type](obj) == NOTIFY_TYPE_BUTTON_EITHER) && type == SCREEN_POP_ACTUAL)
		function(obj, (int)&screen->screen_id);
	if (screen_stack_head)
	{
		UI_OBJECT_NOTIFY_FUNCTION function;

		screen_stack_head->stack_prev = 0;
		fn_set_ui_object_drawable[screen_stack_head->type](screen_stack_head, 1);
		current_screen = screen_stack_head;
		recursively_autosize_object(current_screen);
		function = fn_get_ui_object_function[current_screen->type](current_screen);
		if (function && (fn_get_ui_object_notify_on[current_screen->type](current_screen) == NOTIFY_TYPE_DISPLAYED || fn_get_ui_object_notify_on[current_screen->type](current_screen) == NOTIFY_TYPE_BUTTON_EITHER) && type == SCREEN_POP_ACTUAL)
			function(current_screen, (int)&current_screen->data.screen->screen_id);
	}
	else
		screen_stack_tail = 0;
	screen_stack_size--;
}

/* Moves a screen to the head of the stack. */
// FUNCTION: 0x48b610
void move_screen_to_stack_head(UI_OBJECT *screen)
{
	if (screen != screen_stack_head)
	{
		UI_OBJECT *prev = screen->stack_prev;
		UI_OBJECT *next = screen->stack_next;

		if (prev)
			prev->stack_next = next;
		if (next)
			next->stack_prev = prev;
		if (screen_stack_head)
		{
			screen_stack_head->stack_next = screen;
			screen->stack_next = 0;
			screen->stack_prev = screen_stack_head;
			screen_stack_head = screen;
		}
		else
		{
			screen_stack_head = screen;
			screen->stack_next = 0;
			screen->stack_prev = 0;
		}
	}
}

// FUNCTION: 0x48b670
UI_OBJECT *get_ui_screen_stack_head(void)
{
	return screen_stack_head;
}

// FUNCTION: 0x48b680
UI_OBJECT *get_ui_screen_stack_tail(void)
{
	return screen_stack_tail;
}

// FUNCTION: 0x48b690
void copy_screen_ui_object(UI_OBJECT *obj, SCREEN_UI_OBJECT *new_screen, UI_OBJECT *source, SCREEN_UI_OBJECT *screen)
{
	copy_area_ui_object(obj, &new_screen->area, source, &screen->area);
}
