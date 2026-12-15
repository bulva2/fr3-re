/* Object 188: counts the UI objects.
   \modules5\ui\ui_obj\ui_obj.c: file name from Total Immersion Racing by link order; names are FR2's. */

#include <ui_object.h>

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
