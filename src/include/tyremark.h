/* The tyremark system: the marks tyres leave on the track (src/unnamed/tyremark.c). Header name is ours; names are FR2's. */
#ifndef TYREMARK_H
#define TYREMARK_H

#include <rgb.h>
#include <vector.h>

typedef struct TEXTURE TEXTURE;

enum TYREMARK_TYPES
{
	TYREMARK_TYPE_NONE,
	TYREMARK_TYPE_SKID,
	TYREMARK_TYPE_DENT,
	NUMBER_OF_TYREMARK_TYPES
};

/* A piece of a tyremark: a strip of up to eight pairs of vertices. The member names are ours. */
typedef struct TYREMARK_STRUCT
{
	VECTOR centre;
	float xmin;
	float ymin;
	float zmin;
	float xmax;
	float ymax;
	float zmax;
	float radius;
	int data_2c;
	int number_of_vertices;
	int type;
	struct TYREMARK_STRUCT **sector_list;		/* the list of the track's sector it is in */
	struct TYREMARK_STRUCT *pred;
	struct TYREMARK_STRUCT *succ;
	struct TYREMARK_STRUCT *type_succ;			/* the next one to draw with the same texture */
	int data_48;
	int first_vertex;
	int data_50;
	RGB_COLOUR colour;
} TYREMARK;

extern void initialise_tyremark_system(int number_of_track_surface_types);
extern void set_tyremark_surface_wheel_effect(int surface_type, int noskid_effect, int skid_effect);
extern int get_tyremark_surface_wheel_effect(int surface_type, int skidding);
extern void reset_tyremark_system(int max_segments);
extern TYREMARK *add_to_tyremark(TYREMARK *segment, VECTOR *positionl, VECTOR *positionr, RGB_COLOUR col);
extern void move_tyremark(TYREMARK *segment, VECTOR *positionl, VECTOR *positionr);
extern TYREMARK *start_tyremark(int effect_id, VECTOR *pos, RGB_COLOUR colour, TYREMARK **sector_skidlist);
extern void set_tyremark_texture(TEXTURE *texture, int effect_id);
extern TEXTURE *get_tyremark_texture(int effect_id);
extern void render_tyremarks(void);
extern void insert_sector_tyremarks(TYREMARK *sector_segment);
extern void clear_sector_tyremarks(void);

#endif
