/* \modules5\3d\3dview.c: the view of a 3d environment: viewpoint, viewport, view cone, light and fog modes, and where a point
   of the world is on the screen. Names are FR2's, except the last function's. Original range 0x4357a0-0x435e67. */

#include <math.h>
#include <debug.h>
#include <screen.h>
#include <3dview.h>
#include <3dlight.h>
#include <matrix.h>

#define PI 3.14159265359
#define RAD(angle) ((angle) * PI / 180.0)
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

extern void set_3d_clip_extents(float yonder, float hither, float xmin, float ymin, float xmax, float ymax, float zbuffer_zmin,
	float zbuffer_zmax);
extern void set_fog_values(int enabled, RGB_COLOUR colour, float start, float end, float unused1, float unused2);
extern void get_4d_projection_matrix(MATRIX4 *matrix, float hither, float yonder, float width_view_angle, float height_view_angle);
extern void initialise_3d_visibility_viewcone(void);
extern void setup_environment_lights_in_scene(ENV_3D *env);

float current_3d_viewangle_distance_conversion_factor;		/* never used; FR2's file has it */
VIEWPOINT *visual_3d_vp;

// FUNCTION: 0x4357a0
void set_3d_viewpoint(ENV_3D *env, VIEWPOINT *vp)
{
	env->vp = vp;
	if (env == active_3d_environment)
		visual_3d_vp = vp;
}

// FUNCTION: 0x4357c0
void set_3d_viewport(ENV_3D *env, float xmin, float ymin, float xmax, float ymax)
{
	env->xmin = xmin;
	env->ymin = ymin;
	env->xmax = xmax;
	env->ymax = ymax;
}

// FUNCTION: 0x4357f0
void set_3d_view_distances(ENV_3D *env, float yonder, float hither, float zbuffer_zmin, float zbuffer_zmax)
{
	env->yonder = yonder;
	env->hither = hither;
	env->zbuffer_zmin = zbuffer_zmin;
	env->zbuffer_zmax = zbuffer_zmax;
}

// FUNCTION: 0x435820
void set_3d_origin(ENV_3D *env, float xorigin, float yorigin)
{
	env->xorigin = xorigin;
	env->yorigin = yorigin;
}

// FUNCTION: 0x435850
void set_3d_viewcone(ENV_3D *env, float width, float height, float width_view_angle, float height_view_angle, int approximation)
{
	float screensize_factor;
	float tan_width_angle;
	float tan_height_angle;

	tan_width_angle = (float)tan(width_view_angle * 0.5f);
	tan_height_angle = (float)tan(height_view_angle * 0.5f);
	env->width_factor = width / (tan_width_angle * 2.0f);
	env->height_factor = height / (tan_height_angle * 2.0f);
	env->width_view_angle = width_view_angle;
	env->height_view_angle = height_view_angle;
	switch (approximation)
	{
		case 1:
			env->approximation_factor = -1.0f;
			break;
		case 2:
		case 3:
			if (approximation == 3 && width_view_angle > RAD(70.0))
				env->approximation_factor = 1.0f;
			else
				env->approximation_factor = tan_width_angle / (float)tan(RAD(35.0));
			break;
		case 4:
		case 5:
			screensize_factor = (get_screen_width(main_screen) / width + get_screen_height(main_screen) / height) * 0.5f;
			screensize_factor = CLAMP(screensize_factor, 0.1f, 2.0f);
			if (approximation == 5 && width_view_angle > RAD(70.0))
				env->approximation_factor = screensize_factor;
			else
				env->approximation_factor = tan_width_angle / (float)tan(RAD(35.0)) * screensize_factor;
			break;
		default:
#line 201 "\modules5\3d\3dview.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown approximation method");
			break;
	}
}

// FUNCTION: 0x4359e0
void set_3d_lightmode(ENV_3D *env, int mode)
{
	switch (mode)
	{
		case LIGHTMODE_3D_1:
		case LIGHTMODE_3D_2:
			break;
		default:
#line 226 "\modules5\3d\3dview.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Trying to set an unknown light mode for 3d environment");
			break;
	}
	env->lightmode = mode;
}

// FUNCTION: 0x435a20
void set_3d_fogmode(ENV_3D *env, int mode)
{
	env->fogmode = mode;
	switch (mode)
	{
		case FOGMODE_3D_1:
		case FOGMODE_3D_2:
			break;
		default:
#line 255 "\modules5\3d\3dview.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown fogmode in set_3d_fogmode");
			break;
	}
}

// FUNCTION: 0x435a60
void set_3d_fog_distances(ENV_3D *env, float fog_start, float fog_end)
{
	env->fog_start = fog_start;
	env->fog_end = fog_end;
	switch (env->fogmode)
	{
		case FOGMODE_3D_1:
		case FOGMODE_3D_2:
			break;
		default:
#line 290 "\modules5\3d\3dview.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown fogmode");
			break;
	}
}

// FUNCTION: 0x435ab0
VIEWPOINT *get_3d_viewpoint(ENV_3D *env)
{
	return env->vp;
}

// FUNCTION: 0x435ac0
void get_3d_viewport(ENV_3D *env, float *xmin, float *ymin, float *xmax, float *ymax)
{
	*xmin = env->xmin;
	*ymin = env->ymin;
	*xmax = env->xmax;
	*ymax = env->ymax;
}

// FUNCTION: 0x435ae0
void get_3d_view_distances(ENV_3D *env, float *yonder, float *hither)
{
	*yonder = env->yonder;
	*hither = env->hither;
}

// FUNCTION: 0x435af0
void get_3d_origin(ENV_3D *env, float *xorigin, float *yorigin)
{
	*xorigin = env->xorigin;
	*yorigin = env->yorigin;
}

// FUNCTION: 0x435b00
int get_3d_lightmode(ENV_3D *env)
{
	return env->lightmode;
}

// FUNCTION: 0x435b10
int get_3d_fogmode(ENV_3D *env)
{
	return env->fogmode;
}

// FUNCTION: 0x435b20
void get_3d_fog_distances(ENV_3D *env, float *fog_start, float *fog_end)
{
	*fog_start = env->fog_start;
	*fog_end = env->fog_end;
}

// FUNCTION: 0x435b30
void realise_3d_clip_extents(ENV_3D *env)
{
	set_3d_clip_extents(env->yonder, env->hither, env->xmin, env->ymin, env->xmax, env->ymax, env->zbuffer_zmin, env->zbuffer_zmax);
}

// FUNCTION: 0x435b50
void realise_3d_lightmode(ENV_3D *env)
{
	reset_light_3d_sources_in_3d_scene();
	set_3d_ambient_light_level(env->ambient_light.r, env->ambient_light.g, env->ambient_light.b, env->ambient_light.a);
	setup_environment_lights_in_scene(env);
	shadows_strength = env->shadows_strength;
	shadows_enabled = env->shadows_enabled;
	if (shadows_strength < 0.004f)
		shadows_enabled = 0;
}

// FUNCTION: 0x435bb0
void realise_3d_viewpoint(ENV_3D *env)
{
	visual_3d_vp = env->vp;
	if (visual_3d_vp)
		initialise_3d_visibility_viewcone();
}

// FUNCTION: 0x435bd0
void realise_3d_fogmode(ENV_3D *env)
{
	if (env->fogmode == FOGMODE_3D_1)
		set_fog_values(1, env->fog_colour, env->fog_start, env->fog_end, 0.0f, 255.0f);
	else
		set_fog_values(0, env->fog_colour, env->fog_start, env->fog_end, 0.0f, 255.0f);
}

// FUNCTION: 0x435c10
int get_2d_screen_coordinates_from_3d_world_position(VECTOR *screen, VECTOR world)
{
	float viewport_y;
	VECTOR position;
	float viewport_x;
	float x;
	MATRIX4 projection;
	float y;
	float q;
	VECTOR relative_position;
	float viewport_width;
	VECTOR view_position;
	float viewport_height;

	get_4d_projection_matrix(&projection, active_3d_environment->hither, active_3d_environment->yonder,
		active_3d_environment->width_view_angle, active_3d_environment->height_view_angle);
	viewport_x = active_3d_environment->xmin;
	viewport_y = active_3d_environment->ymin;
	viewport_width = active_3d_environment->xmax - viewport_x + 0.99f;
	viewport_height = active_3d_environment->ymax - viewport_y + 0.99f;
	relative_position.x = world.x - visual_3d_vp->position.x;
	relative_position.y = world.y - visual_3d_vp->position.y;
	relative_position.z = world.z - visual_3d_vp->position.z;
	relative_position.w = 0;
	multiply_4d_transpose_matrix_vector(&view_position, visual_3d_vp, &relative_position);
	if (view_position.z <= 1.0f)
		return 0;
	view_position.w = 0;
	multiply_4d_matrix_vector(&position, &projection, &view_position);
	q = 1.0f / position.w;
	x = position.x * (q * (viewport_width * 0.5f));
	y = position.y * (q * (-viewport_height * 0.5f));
	x += viewport_x + viewport_width * 0.5f;
	y += viewport_y + viewport_height * 0.5f;
	screen->x = x;
	screen->y = y;
	screen->z = q;
	screen->w = position.w;
	return 1;
}

// FUNCTION: 0x435d60
int get_2d_screen_coordinates_from_3d_view_position(VECTOR *screen, VECTOR view_position)
{
	float y;
	float viewport_y;
	float q;
	MATRIX4 projection;
	float x;
	float viewport_x;
	float viewport_height;
	float viewport_width;
	VECTOR position;

	get_4d_projection_matrix(&projection, active_3d_environment->hither, active_3d_environment->yonder,
		active_3d_environment->width_view_angle, active_3d_environment->height_view_angle);
	viewport_x = active_3d_environment->xmin;
	viewport_y = active_3d_environment->ymin;
	viewport_width = active_3d_environment->xmax - viewport_x + 0.99f;
	viewport_height = active_3d_environment->ymax - viewport_y + 0.99f;
	if (view_position.z <= 1.0f)
		return 0;
	view_position.w = 0;
	multiply_4d_matrix_vector(&position, &projection, &view_position);
	q = 1.0f / position.w;
	x = position.x * (q * (viewport_width * 0.5f));
	y = -viewport_height * 0.5f * q * position.y;
	x += viewport_x + viewport_width * 0.5f;
	y += viewport_y + viewport_height * 0.5f;
	screen->x = x;
	screen->y = y;
	screen->z = q;
	screen->w = position.w;
	return 1;
}
