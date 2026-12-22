/* \modules5\graphics\pc\clip.c. Header name is ours. */
#ifndef CLIP_H
#define CLIP_H

#include <vertex.h>

extern int clip_3d_coord;
extern float clip_hither;
extern float clip_hither_reciprocal;
extern float clip_yonder;
extern float clip_yonder_reciprocal;
extern int number_of_xmin_coordinates_inserted;
extern int number_of_xmax_coordinates_inserted;
extern int number_of_ymin_coordinates_inserted;
extern int number_of_ymax_coordinates_inserted;

extern void initialise_3d_clip_system(void);
extern void reset_clip_statistics(void);
extern void report_clip_statistics(void);
extern void set_3d_clip_extents(float yonder, float hither, float xmin, float ymin, float xmax, float ymax, float zbuffer_zmin,
	float zbuffer_zmax);
extern VERTEX *clip_3d_polygon(VERTEX *polygon, int outcode);
extern int generate_3d_outcode(float i, float j);
extern int generate_3d_j_outcode(float j);

#endif
