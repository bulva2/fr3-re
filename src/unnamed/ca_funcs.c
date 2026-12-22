/* Object 347: small function(s) at 0x4d2cc0; original names and file unknown (names are addresses). */

#include <entity.h>

extern void overload_camera_create_functions(void);
extern void overload_camera_destroy_functions(void);
extern void overload_camera_list_functions(void);
extern void overload_camera_update_functions(void);

// FUNCTION: 0x4d2cc0
void overload_camera_functions(void)
{
	overload_mobile_functions(ENTITY_TYPE_CAMERA);
	overload_camera_create_functions();
	overload_camera_destroy_functions();
	overload_camera_list_functions();
	overload_camera_update_functions();
}
