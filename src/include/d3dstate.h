/* \modules5\graphics\pc\d3dstate.c: the render states, textures and materials of the Direct3D device. Header name is ours. */
#ifndef D3DSTATE_H
#define D3DSTATE_H

#include <d3d9.h>
#include <obj3d.h>
#include <rgb.h>

extern void initialise_d3d_state(void);
extern void set_d3d_alpha_fog_zbuffer(int alpha, int fog, int zbuffer, int zbuffer_write);
extern void set_d3d_lines_drawn_last(int a);
extern void set_d3d_zbuffer_test(int on);
extern void set_texture_clamp_mode(int stage, int wrap);
extern void set_d3d_texture_magnification_filter(int bilinear);
extern void set_d3d_texture_minification_filter(int bilinear);
extern void set_d3d_texture_mipmap_filter(int on);
extern void begin_d3d_statistics(int flag);
extern void end_d3d_statistics(int flag);
extern void set_d3d_material(unsigned long diffuse, unsigned long specular);
extern void set_d3d_emissive_material(RGB_COLOUR emissive);
extern void set_d3d_flat_shading(void);
extern void set_d3d_gouraud_shading(void);
extern void set_d3d_flat_texture_shading(TEXTURE *texture);
extern void set_d3d_gouraud_texture_shading(TEXTURE *texture);
extern void force_d3d_indices(D3D_BUFFER *indices, int base_vertex);
extern void force_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_indices(D3D_BUFFER *indices, int base_vertex);
extern void set_d3d_vertex_format(int vertex_format);
extern void set_d3d_stream(int stream, D3D_BUFFER *vertices, int vertex_size);
extern void set_d3d_render_state(int state, unsigned long value);
extern void set_d3d_float_render_state(int state, float value);
extern void set_d3d_texture(int stage, void *texture);
extern void set_d3d_sampler_state(int stage, int state, unsigned long value);
extern void set_d3d_texture_stage_state(int stage, int state, unsigned long value);
extern int set_d3d_render_state_without_flush(int state, unsigned long value);
extern void set_d3d_texture_without_flush(int stage, TEXTURE *texture);
extern void set_d3d_sampler_state_without_flush(int stage, int state, unsigned long value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, unsigned long value);
extern unsigned long get_d3d_render_state(int state);
extern void triangle_indices_added_stub(void);
extern void point_indices_added_stub(void);
extern void set_d3d_pipeline_type(int a);

#endif
