/* \modules5\graphics\pc\vshader.c: loading the vertex shaders and vertex declarations, selecting them and keeping the shaders'
   constants. Header name is ours. */
#ifndef VSHADER_H
#define VSHADER_H

#include <vector.h>

extern void initialise_vertex_shaders(void);
extern void release_vertex_shaders(void);
extern void set_vertex_shader_constants(int first, int count);
extern void get_vertex_shader_constant(VECTOR *constant, int index);
extern void set_vertex_shader(int shader);
extern void set_vertex_declaration(int declaration);

#endif
