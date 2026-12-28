/* The particle effects of a track (\modules5\track\trackpt.c). Header name is ours. */
#ifndef TRACKPT_H
#define TRACKPT_H

#include <objectid.h>
typedef struct
{
	void **types;
	void **emitters;
	int number_of_emitters;
	struct SCENE *scene;
	OBJECT_3D_ID_BITS id;
} TRACK_PARTICLES;

extern void initialise_track_particles(TRACK_PARTICLES *particles, char *filename);

extern void find_track_particle_effects(void);
extern void destroy_track_particle_emitters(void);

#endif
