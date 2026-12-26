/* \modules5\3d\pc\3deffect.c: the effects drawn over a finished 3d scene. Header name is ours. */
#ifndef _3DEFFECT_H
#define _3DEFFECT_H

#include <rgb.h>

/* bits */
typedef enum
{
	EFFECT_3D_HEAT_HAZE = 1,
	EFFECT_3D_DEPTH_OF_FIELD = 2
} EFFECTS_3D;

typedef struct
{
	int x1;
	int y1;
	int x2;
	int y2;
} SCREEN_RECTANGLE;

extern void func_44ad50(void);
extern void func_44add0(void);
extern void func_44ade0(float delta_time);
extern void func_44ae50(int effects);
extern void func_44ae90(int effects);
extern void func_44aeb0(int effects);
extern void func_44bd00(float strength);
extern void func_44bd10(float depth);
extern void func_44be30(float strength);
extern void func_44be50(float depth);
extern void func_44c560(SCREEN_RECTANGLE *source, SCREEN_RECTANGLE *offset, SCREEN_RECTANGLE *destination, RGB_COLOUR colour);
extern void func_44c990(RGB_COLOUR colour);
extern void func_44ca60(void);
extern void func_44ca70(void);
extern void func_44cc40(RGB_COLOUR bloom_colour);

#endif
