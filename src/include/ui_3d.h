/* \fr3\source\ui\ui_3d.c: a 3D model shown in a widget. It is loaded in the background and drawn once it's there. Header name and
   function names are ours. */
#ifndef UI_3D_H
#define UI_3D_H

#include <obj3d.h>
#include <rgb.h>
#include <ui_object.h>
#include <vector.h>
#include <app3d.h>

/* The parts of an object_3d_id_number. */
typedef struct
{
	unsigned int database : 8;
	unsigned int type : 4;
	unsigned int scene : 4;
	unsigned int number : 16;
} UI_3D_ID_PARTS;

typedef union
{
	object_3d_id_number number;
	UI_3D_ID_PARTS parts;
} UI_3D_ID;

typedef struct UI_3D_OBJECT_STRUCT
{
	UI_OBJECT *obj;
	UI_3D_ID database_id;
	int loading;
	int loaded;
	INSTANCE_3D *instance;
	INSTANCE_3D *shadow_instance;
	float x;
	float y;
	float z;
	float heading;								/* the angles are in degrees */
	float pitch;
	float roll;
	float camera_x;
	float camera_y;
	float camera_z;
	float camera_heading;
	float camera_pitch;
	float camera_roll;
	char name[128];
	char path[128];
	int is_car;
	void (*loaded_function)(struct UI_3D_OBJECT_STRUCT *object);
	void (*draw_function)(struct UI_3D_OBJECT_STRUCT *object);
	struct DATABASE_CAR_STRUCT *car;
	int livery;
	int use_misc_database;
	RGB_COLOUR ambient_colour;
	RGB_COLOUR light_colour;
	int translucent;
	int translucency;
	int reflection;
	float light_pitch;
	float light_heading;
	int centred;
} UI_3D_OBJECT;

extern UI_3D_OBJECT *create_ui_3d_object(UI_OBJECT *obj);
extern void destroy_ui_3d_object(UI_3D_OBJECT *object);
extern void unload_ui_3d_object(UI_3D_OBJECT *object);
extern int get_ui_3d_object_loaded(UI_3D_OBJECT *object);
extern void reset_ui_3d_object(UI_3D_OBJECT *object);
extern void set_ui_3d_object_name(UI_3D_OBJECT *object, char *name, int is_car, int use_misc_database);
extern void set_ui_3d_object_path(UI_3D_OBJECT *object, char *path);
extern void set_ui_3d_object_loaded_function(UI_3D_OBJECT *object, void (*function)(UI_3D_OBJECT *object));
extern void set_ui_3d_object_draw_function(UI_3D_OBJECT *object, void (*function)(UI_3D_OBJECT *object));
extern void set_ui_3d_object_car(UI_3D_OBJECT *object, struct DATABASE_CAR_STRUCT *car);
extern void ui_3d_stub_4a6e90(void);
extern void set_ui_3d_object_ambient_colour(UI_3D_OBJECT *object, int r, int g, int b, int a);
extern void set_ui_3d_object_light_colour(UI_3D_OBJECT *object, int r, int g, int b, int a);
extern void set_ui_3d_object_translucency(UI_3D_OBJECT *object, int translucent, int translucency);
extern void set_ui_3d_object_reflection(UI_3D_OBJECT *object, int reflection);
extern void set_ui_3d_object_light_heading(UI_3D_OBJECT *object, float heading);
extern void set_ui_3d_object_light_pitch(UI_3D_OBJECT *object, float pitch);
extern void set_ui_3d_object_centred(UI_3D_OBJECT *object, int centred);

#endif
