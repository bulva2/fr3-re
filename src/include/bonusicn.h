/* The icons that fly from the middle of the screen to its edge when a bonus is won or lost (seconds.c, drivskil.c). Names are ours. */
#ifndef BONUSICN_H
#define BONUSICN_H

#include <colour.h>

#define NUMBER_OF_BONUS_ICONS 8
#define BONUS_ICON_DELAY 0.4f
#define BONUS_ICON_TIME 1.0f
#define BONUS_ICON_FADE_TIME 0.325f
#define BONUS_ICON_SIZE 0.05f
#define BONUS_ICON_Y 0.148f

typedef struct
{
	int active;
	float time;
	float start_x;
	float end_x;
} BONUS_ICON;

typedef struct
{
	int next_icon;
	RGB_COLOUR colour;
} BONUS_ICON_TYPE;

/* the graphic of an icon, 0x1c bytes */
typedef struct
{
	void *graphic;
	char unknown_4[0x18];
} OVERLAY_GRAPHIC;

#endif
