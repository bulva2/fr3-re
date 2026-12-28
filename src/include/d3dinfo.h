/* d3dinfo.h: the Direct3D objects and what the graphics card can do, kept in d3d.c. Our name. */

#ifndef D3DINFO_H
#define D3DINFO_H

typedef struct
{
	struct D3D_OBJECT *object;
	struct D3D_DEVICE *device;
	struct D3D_SURFACE *front_buffer;
	struct D3D_SURFACE *back_buffer;
	struct D3D_SURFACE *zbuffer;
	struct D3D_SURFACE *target;
	struct D3D_SURFACE *target_zbuffer;
	struct D3D_LEVEL_TEXTURE *target_texture;
	int windowed;
	int rendered_textures;		/* environment maps or shadows are drawn into textures */
	int x_28;
	int mixed_vertex_processing;
	int back_buffer_alpha;
	int number_of_bits;
	int software_vertex_processing;		/* only software vertex processing */
	int x_3c;
	int no_gpu_sync;		/* don't wait for the graphics card */
	int adapter_format;
	int back_buffer_format;
	int device_lost;
	int compressed_textures;
	int shaders;
	int pixel_shaders;
	int pixel_shaders_2;
	int hardware_transform;
	int colour_write;
	int alpha_flip;
	int destination_alpha;
	int windowed_alpha;
	int mip_filter;
	int render_to_argb;
	int large_textures;
	int simultaneous_textures;
	int depth_24_stencil_8;
	int depth_16;
	int non_square_textures;
	int odd_sized_textures;
	int multiply_add;
	int three_textures;
	int maximum_texture_width;
	int maximum_texture_height;
	int blend_operation;
	int x_a8;
	int occlusion_query;
} D3D_INFO;

extern D3D_INFO d3d;

#endif
