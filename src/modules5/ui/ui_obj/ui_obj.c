/* Object 188: counts the UI objects.
   \modules5\ui\ui_obj\ui_obj.c: file name from Total Immersion Racing by link order; names are FR2's,
   except ui_object_type_strings (FR3 only, ours). */

#include <ui_object.h>

char *ui_object_type_strings[] =
{
	"UI_TYPE_UNKNOWN",
	"UI_TYPE_AREA",
	"UI_TYPE_BASIC",
	"UI_TYPE_BUTTON",
	"UI_TYPE_GRAPHIC",
	"UI_TYPE_TEXT",
	"UI_TYPE_SCREEN",
	"UI_TYPE_LIST_BOX",
	"NUM_UI_TYPES"
};

int ui_object_counter = 0;

// FUNCTION: 0x482310
void initialise_ui_objects(void)
{
	ui_object_counter = 0;
}

// FUNCTION: 0x482320
void deinitialise_ui_objects(void)
{
}

// FUNCTION: 0x482330
void increase_ui_object_counter(void)
{
	ui_object_counter++;
}

// FUNCTION: 0x482340
void decrease_ui_object_counter(void)
{
	ui_object_counter--;
}
