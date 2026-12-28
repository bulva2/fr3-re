/* Keyframe animations of 3D objects. Names from FR2 and Maya's animEngine; header name is ours. */
#ifndef _3DANIM_H
#define _3DANIM_H

/* a curve as Maya's animation code keeps it (3dcamera.c) */
typedef struct
{
	unsigned int is_step : 1;
	unsigned int is_weighted : 1;
	unsigned int is_linear : 1;
	float fX1;
	float fX4;
	float fCoeff[4];
	float fPolyY[4];
} ANIMATION_CURVE;

/* the file has a keyframe's tangents, the game needs the curve from it to the next keyframe */
typedef struct
{
	float time;
	float value;
	union
	{
		struct
		{
			float tan_in_x;
			float tan_in_y;
			float tan_out_x;
			float tan_out_y;
		} tangents;
		ANIMATION_CURVE curve;
	} data;
} OBJECT_3D_ANIMATION_KEYFRAME;

typedef struct
{
	unsigned short number_of_keyframes;
	unsigned short current_keyframe;
	unsigned short weighted_tangents;
	unsigned short type;
	OBJECT_3D_ANIMATION_KEYFRAME *keyframes;
} OBJECT_3D_ANIMATION_CHANNEL;

typedef struct
{
	int number_of_channels;
	OBJECT_3D_ANIMATION_CHANNEL *channels;
} OBJECT_3D_ANIMATION;

#endif
