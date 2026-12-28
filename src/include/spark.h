/* spark.c: sparks: particles thrown up where a car touches
   something, which fall, bounce on the ground once they reach it and are drawn as streaks. Header name is ours. */
#ifndef SPARK_H
#define SPARK_H

#include <vector.h>

extern void set_spark_texture(void *texture);
extern void initialise_sparks(void);
extern void update_sparks(float delta_time);
extern void add_sparks(VECTOR *position, VECTOR *normal, VECTOR *velocity, VECTOR *ground, float unused);
extern void draw_sparks(void);

#endif
