/* The particle effects of a track (\modules5\track\trackpt.c). Header name is ours. */
#ifndef TRACKPT_H
#define TRACKPT_H

typedef struct
{
	unsigned int type : 8;
	unsigned int unknown_8 : 4;
	unsigned int database : 4;
	unsigned int number : 16;
} OBJECT_3D_ID_BITS;

typedef struct
{
	void **types;
	void **emitters;
	int number_of_emitters;
	struct SCENE *scene;
	OBJECT_3D_ID_BITS id;
} TRACK_PARTICLES;

extern void initialise_track_particles(TRACK_PARTICLES *particles, char *filename);

#endif
