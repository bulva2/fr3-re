/* Object 179: fills the function tables of every type of UI object.
   \modules5\ui\ui_sys\ui_funcs\ui_func.c: file name and names are FR2's. */

#include <ui_object.h>
#include <ui_sys.h>

// FUNCTION: 0x480f70
void initialise_ui_global_functions(void)
{
	set_ui_object_create_default_functions();
	set_ui_object_draw_default_functions();
	set_ui_object_position_default_functions();
	set_ui_object_size_default_functions();
	set_ui_object_flags_default_functions();
	set_ui_object_colour_default_functions();
	set_ui_object_links_default_functions();
	set_ui_object_function_default_functions();
	set_ui_object_notify_on_default_functions();
	set_ui_object_update_default_functions();
	set_ui_object_text_default_functions();
	set_ui_object_graphic_default_functions();
	initialise_area_ui_object_functions(UI_TYPE_AREA);
	initialise_basic_ui_object_functions(UI_TYPE_BASIC);
	initialise_button_ui_object_functions(UI_TYPE_BUTTON);
	initialise_graphic_ui_object_functions(UI_TYPE_GRAPHIC);
	initialise_text_ui_object_functions(UI_TYPE_TEXT);
	initialise_screen_ui_object_functions(UI_TYPE_SCREEN);
	initialise_list_ui_object_functions(UI_TYPE_LIST_BOX);
}
