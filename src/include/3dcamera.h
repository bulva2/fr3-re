/* Cameras of 3D objects and their keyframe animations (3dcamera.c). Names from FR2, member names partly ours. */
#ifndef OBJECT_3D_CAMERA_H
#define OBJECT_3D_CAMERA_H

#include <vector.h>

/* the curve from one keyframe to the next, as Maya's animation code keeps it */
typedef struct
{
	unsigned char is_step : 1;
	unsigned char is_weighted : 1;
	unsigned char is_linear : 1;
	float fX1;
	float fX4;
	float fCoeff[4];
	float fPolyY[4];
} ANIMATION_CURVE;

typedef struct
{
	float time;
	float value;
	ANIMATION_CURVE curve;
} OBJECT_3D_KEYFRAME;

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

typedef struct
{
	unsigned short number_of_keyframes;
	unsigned short current_keyframe;
	unsigned short data_4;
	unsigned short type;
	OBJECT_3D_KEYFRAME *keyframes;
} OBJECT_3D_ANIMATION_CHANNEL;

typedef struct
{
	int number_of_channels;
	OBJECT_3D_ANIMATION_CHANNEL *channels;
} OBJECT_3D_ANIMATION;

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

#endif
