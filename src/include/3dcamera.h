/* Cameras of 3D objects and their keyframe animations (3dcamera.c). Names from FR2, member names partly ours. */
#ifndef OBJECT_3D_CAMERA_H
#define OBJECT_3D_CAMERA_H

#include <vector.h>
#include <3danim.h>

enum
{
	OBJECT_3D_ANIMATION_CHANNEL_X,
	OBJECT_3D_ANIMATION_CHANNEL_Y,
	OBJECT_3D_ANIMATION_CHANNEL_Z,
	OBJECT_3D_ANIMATION_CHANNEL_HEADING,
	OBJECT_3D_ANIMATION_CHANNEL_PITCH,
	OBJECT_3D_ANIMATION_CHANNEL_ROLL,
	OBJECT_3D_ANIMATION_CHANNEL_FOCAL_LENGTH
};

typedef struct CAMERA_DATA_STRUCT
{
	float x;
	float y;
	float z;
	float heading;
	float pitch;
	float roll;
	float focal_length;
	int position_control;
	int orientation_control;
	int zoom_control;
	char data_28[0x14];
	float min_field_of_view;
	float max_field_of_view;
	char data_44[0x18];
	float animation_timelength;
	OBJECT_3D_ANIMATION *animation;
	char *text;
} OBJECT_3D_CAMERA;

extern float get_object_3d_camera_animation_timelength(OBJECT_3D_CAMERA *camera);
extern float get_object_3d_camera_viewpoint(OBJECT_3D_CAMERA *camera, float time, VIEWPOINT *vp);
extern void get_object_3d_camera_animated_viewpoint(OBJECT_3D_CAMERA *camera, float time, VIEWPOINT *vp);
extern int get_object_3d_camera_zoom_control(OBJECT_3D_CAMERA *camera);
extern int get_object_3d_camera_position_control(OBJECT_3D_CAMERA *camera);
extern int get_object_3d_camera_orientation_control(OBJECT_3D_CAMERA *camera);
extern float get_object_3d_camera_min_field_of_view_in_radians(OBJECT_3D_CAMERA *camera);
extern float get_object_3d_camera_max_field_of_view_in_radians(OBJECT_3D_CAMERA *camera);
extern char *get_object_3d_camera_text(OBJECT_3D_CAMERA *camera);

extern void engine_bezier_create(ANIMATION_CURVE *animCurve, float *x, float *y);
extern void engine_hermite_create(ANIMATION_CURVE *animCurve, float *x, float *y);
extern float get_object_3d_animation_channel_value(OBJECT_3D_ANIMATION_CHANNEL *channel, float t);

#endif
