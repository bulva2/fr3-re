/* \fr3\source\app3d\debug3d.c: the 3D database with objects for debugging. Original range 0x5179c0-0x517b42. Names are FR2's. */

#include <gamepool.h>
#include <debug.h>
#include <obj3d.h>

#define DEBUG_3D_MEMORY_POOL 0x17

object_3d_id_number debug_3d_database_id = INVALID_OBJECT_3D_ID;

// FUNCTION: 0x5179c0
void initialise_debug_3d_database_system(void)
{
	debug_3d_database_id = INVALID_OBJECT_3D_ID;
}

// FUNCTION: 0x5179d0
void load_debug_3d_database(void)
{
	if (OBJECT_3D_ID_VALID(debug_3d_database_id))
	{
#line 31 "\fr3\source\app3d\debug3d.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to load a debug 3d database, there is already one loaded");
	}
	set_vb_unread_value(1);
	debug_3d_database_id = load_object_3d_database(get_game_memory_pool(DEBUG_3D_MEMORY_POOL), "3ddata\\debug");
	set_vb_unread_value(0);
}

// FUNCTION: 0x517a60
void unload_debug_3d_database(void)
{
	if (OBJECT_3D_ID_VALID(debug_3d_database_id))
	{
		unload_object_3d_database(get_game_memory_pool(DEBUG_3D_MEMORY_POOL), debug_3d_database_id, 0);
		debug_3d_database_id = INVALID_OBJECT_3D_ID;
	}
}

// FUNCTION: 0x517ad0
object_3d_id_number get_debug_3d_database_id(void)
{
	if (!OBJECT_3D_ID_VALID(debug_3d_database_id))
	{
#line 71 "\fr3\source\app3d\debug3d.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to get the debug 3d database id, it isn't loaded");
	}
	return debug_3d_database_id;
}
