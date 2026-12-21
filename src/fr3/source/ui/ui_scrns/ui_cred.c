/* \fr3\source\ui\ui_scrns\ui_cred.c (name after the others; original path unknown): the credits (UI\CRED.UI), a list box that
   scrolls up. Names of the first and third function from FR2, the others ours. Original range 0x4afcc0-0x4b0931. */

#include <rgb.h>
#include <ui_object.h>
#include <ui_sys.h>
#include <translat.h>
#include <ui_inter.h>

extern void func_4a2a30(UI_OBJECT *obj, int a, int b);
extern void func_4a36a0(UI_OBJECT *obj, int text);
extern void func_4a5980(UI_OBJECT *obj);
extern int data_5918ac;

void credits_screen_notify_function(UI_OBJECT *obj, int arg);
void credits_button_function(UI_OBJECT *obj, int arg);

UI_OBJECT *credits_screen = 0;

// FUNCTION: 0x4afcc0
void initialise_ui_credits_screens(void)
{
	credits_screen = get_screen_ui_object(L"UI\\CRED.UI");
	fn_set_ui_object_function[credits_screen->type](credits_screen, credits_screen_notify_function);
	fn_set_ui_object_notify_on[credits_screen->type](credits_screen, 3);
	func_4a2a30(credits_screen, 1, 0);
}

// FUNCTION: 0x4afd10
void credits_screen_notify_function(UI_OBJECT *obj, int arg)
{
	if (fn_get_ui_object_drawable[obj->type](obj))
	{
		UI_OBJECT *button;
		UI_OBJECT *list;
		UI_OBJECT *item;
		RGB_COLOUR name_colour;
		RGB_COLOUR heading_colour;
		float height;

		name_colour.r = 50;
		name_colour.g = 50;
		name_colour.b = 50;
		name_colour.a = 255;
		heading_colour.r = 50;
		heading_colour.g = 50;
		heading_colour.b = 50;
		heading_colour.a = 255;
		button = get_ui_object(credits_screen, L"BUTTON1");
		list = get_ui_object(credits_screen, L"LISTBOX");
		fn_set_ui_object_function[button->type](button, credits_button_function);
		func_4a5980(button);
		fn_set_ui_object_position_t_value_increment_type[list->type](list, 2);
		ui_object_destroy_list_items(list);
		fn_set_ui_object_virtual_y[list->type](list, 0.0f);
		add_to_pop_up_list(get_text(0x16f), list, 0, 0, 3, heading_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x16b), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Kevin Bezant", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Steve Hart", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x162), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Terry Watts", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x160), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"James Morris", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Mika Valimaa", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Simon Davies", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Gavin Clark", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Steven Crow", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Marco Segers", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Paul Amesbury", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Andy Debus", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Kam Chana", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Matt Nightingale", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Dan Zelcs", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Rick Nath", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x16c), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Todd Gibbs", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Dave Proctor", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Dave Lomas", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Jeff Sheard", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Graham Blackwood", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Dan Clarke", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Mark Petty", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Ioannis Venetsanopoulos", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Konstantinos Patarisis", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Jason Turner", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x168), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Lisa Hill", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x161), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Alive Interactive", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x57c), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Gavin Clark", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Richard Hughes", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x574), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Muddy Funkers", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Paul Stroud", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Tim Follin", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x575), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Sam Toms", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Richard Jacques", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Greg Hill - Soundwave Concepts", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x576), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Phillip Morris - Allinthegame Ltd", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x577), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Tina Stewart", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Steffan Boje", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x578), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Aletta Lohmeyer", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x165), list, 0, 0, 3, heading_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x579), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Simon Prytherch", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x57a), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Steve Metcalf", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x57b), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Dave Cleaveley", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x57d), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Steve Frazer", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x57e), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Mark Jones", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x57f), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Olivier Banal", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Philip Octave", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Ryan Kalis", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Darren T Bennett", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x580), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Dr Dave Pringle", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x581), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Roger Cheung", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x166), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Mark Cook", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Paul Benjamin", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Doug Johns", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x16b), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"A J Bond", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x582), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Jayshree Mistry", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Tom Hodge", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Rob Cubbon", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x17c), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Jimmy Lamorticelli", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Tricia Gray", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Tadasu Hasegawa", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Yuko Hayashi", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x17b), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"Philipe Dao", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Stephanie Mueller", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Mark Wardenga", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Laura Maestri", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Alison Ryan", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(get_text(0x174), list, 0, 0, 2, heading_colour);
		add_to_pop_up_list(L"The Beanstalk Group", list, 0, 0, 2, name_colour);
		add_to_pop_up_list(L"Mark Klocek", list, 0, 0, 2, name_colour);
		item = add_to_pop_up_list(L"", list, 0, 0, 2, name_colour);
		height = fn_get_ui_object_y[item->type](item);
		height += fn_get_ui_object_y_size[item->type](item);
		height /= fn_get_ui_object_y_size[fn_get_ui_object_parent[list->type](list)->type](fn_get_ui_object_parent[list->type](list));
		fn_set_ui_object_virtual_y_start[list->type](list, 1.0f);
		fn_set_ui_object_virtual_y_end[list->type](list, -height);
		set_ui_object_time_length(list, height * 15.0f);
		reset_time_values(list);
		func_4a36a0(credits_screen, 0x640);
	}
	else
		ui_object_destroy_list_items(get_ui_object(credits_screen, L"LISTBOX"));
}

// FUNCTION: 0x4b0910
UI_OBJECT *get_ui_credits_screen(void)
{
	return credits_screen;
}

// FUNCTION: 0x4b0920
void credits_button_function(UI_OBJECT *obj, int arg)
{
	reset_ui_object(obj);
	data_5918ac = 9;
}
