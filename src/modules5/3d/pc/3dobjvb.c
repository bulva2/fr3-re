/* \modules5\3d\pc\3dobjvb.c: the vertex and index buffers of the 3D objects. The objects of a database are put together into as few
   buffers as possible, sorted by the texture of their surfaces. Names are ours. Original range 0x443550-0x445125. */

#include <gameflow.h>
#include <camera.h>
#include <stddef.h>
#include <string.h>
#include <debug.h>
#include <memalloc.h>
#include <safemem.h>
#include <rgb.h>
#include <d3dwrap.h>
#include <pshader.h>
#include <obj3d.h>
#include <d3dinfo.h>
#include <3denvset.h>

#define MAX_BUFFERS_PER_STREAM 32
#define MAX_SURFACE_KEYS 256
#define MAX_DATABASE_BUFFERS 256
#define MAX_BUFFER_SIZE 0xffff
#define MAX_SURFACE_POINTS 256
#define NO_TEXTURE 0xffff

#define D3DFMT_INDEX16 101
#define D3DUSAGE_WRITEONLY 0x8
#define D3DUSAGE_SOFTWAREPROCESSING 0x10
#define D3DUSAGE_NPATCHES 0x40
#define VERTEX_FORMAT_NORMAL 0x112
#define VERTEX_FORMAT_COLOUR 0x142
#define VERTEX_FORMAT_COLOUR_2_TEXTURES 0x242
#define VERTEX_FORMAT_COLOUR_3_TEXTURES 0x342

typedef enum
{
	VERTEX_STREAM_COLOUR,
	VERTEX_STREAM_COLOUR_SHADER,
	VERTEX_STREAM_COLOUR_2_TEXTURES,
	VERTEX_STREAM_COLOUR_2_TEXTURES_SHADER,
	VERTEX_STREAM_COLOUR_3_TEXTURES,
	VERTEX_STREAM_COLOUR_3_TEXTURES_SHADER,
	VERTEX_STREAM_NORMAL,
	VERTEX_STREAM_NORMAL_SHADER,
	VERTEX_STREAM_NORMAL_BONES,
	VERTEX_STREAM_COLOUR_BONES,
	NUMBER_OF_VERTEX_STREAMS

} VERTEX_STREAM_TYPE;

typedef enum
{
	VERTEX_ELEMENT_POSITION,
	VERTEX_ELEMENT_COLOUR,
	VERTEX_ELEMENT_NORMAL,
	VERTEX_ELEMENT_TEXTURE_1,
	VERTEX_ELEMENT_TEXTURE_2,
	VERTEX_ELEMENT_TEXTURE_3,
	VERTEX_ELEMENT_BONES,
	VERTEX_ELEMENT_WEIGHTS

} VERTEX_ELEMENT_TYPE;

/* the optional parts of the header follow */
typedef struct
{
	unsigned short unknown_0 : 3;
	unsigned short translucent : 1;
	unsigned short additive : 1;
	unsigned short unknown_5 : 1;
	unsigned short third_texture : 1;
	unsigned short second_texture : 1;
	unsigned short unknown_8 : 8;
	unsigned short texture;
	unsigned short number_of_points;
	unsigned short number_of_strips;
	unsigned short first_vertex;
	unsigned short number_of_vertices;
	unsigned short first_index;
	unsigned short number_of_indices;

} OBJECT_3D_SURFACE;

/* the opaque or the translucent surfaces of an object */
typedef struct
{
	unsigned short number_of_surfaces;
	unsigned short has_colours : 1;
	unsigned short unknown_1 : 2;
	unsigned short has_second_texture : 1;
	unsigned short has_third_texture : 1;
	unsigned short unknown_5 : 2;
	unsigned short has_offset : 1;
	unsigned short has_bones : 1;
	unsigned short unknown_9 : 7;
	unsigned short *indices;
	OBJECT_3D_SURFACE *surfaces;
	char *points;

} OBJECT_3D_SURFACES;

/* known members only */
typedef struct
{
	char unknown_0[0x28];
	OBJECT_3D_SURFACES opaque;
	OBJECT_3D_SURFACES translucent;
	struct D3D_BUFFER *vertex_buffer;
	struct D3D_BUFFER *index_buffer;
	float x_offset;
	float z_offset;

} OBJECT_3D_GEOMETRY;

/* known members only */
typedef struct
{
	char unknown_0[0x20];
	OBJECT_3D_GEOMETRY *geometry;
	char unknown_24[0x54];
	int number_of_geometry;

} OBJECT_3D_DATABASE;

typedef struct
{
	unsigned short type : 16;
	unsigned short index;

} OBJECT_3D_TEXTURE_ID;

/* what makes two surfaces draw the same way */
typedef struct
{
	int translucent;
	int additive;
	int texture;
	int second_texture;
	int third_texture;

} SURFACE_KEY;

typedef struct GEOMETRY_LINK
{
	OBJECT_3D_GEOMETRY *geometry;
	int unknown_4;
	struct GEOMETRY_LINK *next;
	struct GEOMETRY_LINK *previous;

} GEOMETRY_LINK;

typedef struct
{
	int total_indices;
	int total_vertices;
	int indices;
	int vertices;
	int number_of_geometry;
	GEOMETRY_LINK *head;
	GEOMETRY_LINK *tail;

} STREAM_BUFFER;

typedef struct
{
	int type;
	int sort_surfaces;
	int current_buffer;
	int number_of_buffers;
	STREAM_BUFFER buffers[MAX_BUFFERS_PER_STREAM];
	int index_format;
	int vertex_format;
	struct D3D_BUFFER *index_buffer;
	struct D3D_BUFFER *vertex_buffer;
	int index_usage;
	int vertex_usage;
	unsigned short *index_ptr;
	char *vertex_ptr;
	SURFACE_KEY *key;

} VERTEX_STREAM;

typedef struct
{
	float x;
	float y;
	float z;

} VECTOR3;

typedef struct
{
	float u;
	float v;

} TEXTURE_COORDINATE;

extern char *object_3d_surface_point_diffuse;
extern char *current_object_3d_surface_point_shadow_texture_list;
extern char *current_object_3d_surface_point_dark_texture_list;
extern char *current_object_3d_surface_blend_factor_list;
extern unsigned short *current_object_3d_faces;
extern char *current_object_3d_surface_points;
extern char *current_object_3d_surface_point_texture_list;
extern char *object_3d_surface_point_bone_list;
extern char *current_object_3d_surface_point_normals;
extern RGB_COLOUR object_3d_surface_rgba;
extern unsigned short *current_object_3d_strip_data;
extern OBJECT_3D_TEXTURE_ID current_object_3d_surface_dark_texture;
extern OBJECT_3D_TEXTURE_ID current_object_3d_surface_shadow_texture;
extern OBJECT_3D_SURFACE *current_object_3d_surface;

extern int get_renderer_type(void);
extern void set_d3d_pipeline_type(int a);
extern void set_vertex_shader(int a);
extern void set_d3d_vertex_format(int vertex_format);
extern void set_d3d_indices(struct D3D_BUFFER *indices, int base_vertex);
extern void set_d3d_stream(int stream, struct D3D_BUFFER *vertices, int vertex_size);
extern OBJECT_3D_SURFACE *get_object_3d_next_surface(OBJECT_3D_SURFACE *surface);
extern OBJECT_3D_SURFACE *read_object_3d_surface_header(OBJECT_3D_SURFACE *surface);
extern void set_object_3d_surface_streams(int has_colours, char **points);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *v);

void add_geometry_to_stream(VERTEX_STREAM *stream, GEOMETRY_LINK *link);
int geometry_fits_in_stream(VERTEX_STREAM *stream, int number_of_vertices, int number_of_indices);
void create_stream_buffers(VERTEX_STREAM *stream);
void get_surface_key(SURFACE_KEY *key, OBJECT_3D_SURFACE *surface);
int surface_keys_equal(SURFACE_KEY *key1, SURFACE_KEY *key2);
int add_geometry_surface_keys(OBJECT_3D_GEOMETRY *geometry, SURFACE_KEY *keys, int number_of_keys, int maximum_keys);
void get_geometry_size(VERTEX_STREAM *stream, OBJECT_3D_GEOMETRY *geometry, int *number_of_vertices, int *number_of_indices);
int strips_to_triangle_list(unsigned short *indices, int number_of_indices, int first_index, int first_vertex);
void check_surface_points(void);
void set_vertex_position(VECTOR3 *position, VECTOR3 *point, OBJECT_3D_GEOMETRY *geometry);
void set_vertex_colour(RGB_COLOUR *vertex_colour, signed char *colour, OBJECT_3D_GEOMETRY *geometry);
void set_vertex_normal(VECTOR3 *vertex_normal, signed char *normal, OBJECT_3D_GEOMETRY *geometry);
void set_vertex_texture(TEXTURE_COORDINATE *vertex_texture, int clear, short *texture, int has_texture);
void set_vertex_bones(VECTOR *vertex_bones, unsigned char *bones, OBJECT_3D_GEOMETRY *geometry);
void set_vertex_weights(VECTOR *vertex_weights, VECTOR *weights, OBJECT_3D_GEOMETRY *geometry);
void *get_vertex_element(char *vertices, int type, int element, int vertex);
void add_geometry_to_buffers(VERTEX_STREAM *stream, OBJECT_3D_GEOMETRY *geometry, int *number_of_vertices, int *number_of_indices);
int get_index_size(int type);
int get_vertex_size(int type);
int get_geometry_stream_type(OBJECT_3D_GEOMETRY *geometry);
int geometry_uses_fixed_pipeline(OBJECT_3D_GEOMETRY *geometry);
int geometry_has_bones(OBJECT_3D_GEOMETRY *geometry);

int vb_unread_value = 0;

int number_of_vb_triangles;
int vb_degenerate_triangles;
TEXTURE *vb_specular_texture;
TEXTURE *vb_reflection_texture;

// FUNCTION: 0x443550
void set_vb_unread_value(int x)
{
	vb_unread_value = x;
}

/* Puts the geometry of a database into vertex and index buffers. */
// FUNCTION: 0x443560
void create_object_3d_database_buffers(MEMORY_POOL pool, OBJECT_3D_DATABASE *database)
{
	VERTEX_STREAM streams[NUMBER_OF_VERTEX_STREAMS];
	int type;
	int loop2;
	GEOMETRY_LINK *links;
	int added_indices;
	int added_vertices;
	VERTEX_STREAM *stream;
	SURFACE_KEY keys[MAX_SURFACE_KEYS];
	int number_of_keys;
	int loop;
	int number_of_indices;
	int number_of_vertices;

	for (loop = 0; loop < NUMBER_OF_VERTEX_STREAMS; loop++)
	{
		streams[loop].type = loop;
		streams[loop].sort_surfaces = 0;
		streams[loop].current_buffer = 0;
		streams[loop].number_of_buffers = 1;
		for (loop2 = 0; loop2 < MAX_BUFFERS_PER_STREAM; loop2++)
		{
			streams[loop].buffers[loop2].total_indices = 0;
			streams[loop].buffers[loop2].total_vertices = 0;
			streams[loop].buffers[loop2].indices = 0;
			streams[loop].buffers[loop2].vertices = 0;
			streams[loop].buffers[loop2].number_of_geometry = 0;
			streams[loop].buffers[loop2].head = NULL;
			streams[loop].buffers[loop2].tail = NULL;
		}
		streams[loop].index_format = D3DFMT_INDEX16;
		streams[loop].vertex_format = 0;
		streams[loop].index_buffer = NULL;
		streams[loop].vertex_buffer = NULL;
		streams[loop].index_usage = D3DUSAGE_NPATCHES | D3DUSAGE_WRITEONLY;
		streams[loop].vertex_usage = D3DUSAGE_WRITEONLY;
		streams[loop].index_ptr = NULL;
		streams[loop].vertex_ptr = NULL;
	}
	switch (get_renderer_type())
	{
		case 1:
		case 2:
			streams[VERTEX_STREAM_NORMAL_SHADER].index_usage |= D3DUSAGE_SOFTWAREPROCESSING;
			streams[VERTEX_STREAM_NORMAL_SHADER].vertex_usage |= D3DUSAGE_SOFTWAREPROCESSING;
			streams[VERTEX_STREAM_NORMAL_BONES].index_usage |= D3DUSAGE_SOFTWAREPROCESSING;
			streams[VERTEX_STREAM_NORMAL_BONES].vertex_usage |= D3DUSAGE_SOFTWAREPROCESSING;
			streams[VERTEX_STREAM_COLOUR_BONES].index_usage |= D3DUSAGE_SOFTWAREPROCESSING;
			streams[VERTEX_STREAM_COLOUR_BONES].vertex_usage |= D3DUSAGE_SOFTWAREPROCESSING;
			streams[VERTEX_STREAM_COLOUR_SHADER].index_usage |= D3DUSAGE_SOFTWAREPROCESSING;
			streams[VERTEX_STREAM_COLOUR_SHADER].vertex_usage |= D3DUSAGE_SOFTWAREPROCESSING;
			break;
	}
	streams[VERTEX_STREAM_NORMAL].vertex_format = VERTEX_FORMAT_NORMAL;
	streams[VERTEX_STREAM_COLOUR].vertex_format = VERTEX_FORMAT_COLOUR;
	streams[VERTEX_STREAM_COLOUR_2_TEXTURES].vertex_format = VERTEX_FORMAT_COLOUR_2_TEXTURES;
	streams[VERTEX_STREAM_COLOUR_3_TEXTURES].vertex_format = VERTEX_FORMAT_COLOUR_3_TEXTURES;
	if (!d3d.rendered_textures)
	{
		streams[VERTEX_STREAM_NORMAL_SHADER].vertex_format = VERTEX_FORMAT_NORMAL;
		streams[VERTEX_STREAM_COLOUR_SHADER].vertex_format = VERTEX_FORMAT_COLOUR;
		streams[VERTEX_STREAM_COLOUR_2_TEXTURES_SHADER].vertex_format = VERTEX_FORMAT_COLOUR_2_TEXTURES;
		streams[VERTEX_STREAM_COLOUR_3_TEXTURES_SHADER].vertex_format = VERTEX_FORMAT_COLOUR_3_TEXTURES;
	}
	streams[VERTEX_STREAM_COLOUR].sort_surfaces = 1;
	streams[VERTEX_STREAM_COLOUR_SHADER].sort_surfaces = 1;
	streams[VERTEX_STREAM_COLOUR_2_TEXTURES].sort_surfaces = 1;
	streams[VERTEX_STREAM_COLOUR_2_TEXTURES_SHADER].sort_surfaces = 1;
	streams[VERTEX_STREAM_COLOUR_3_TEXTURES].sort_surfaces = 1;
	streams[VERTEX_STREAM_COLOUR_3_TEXTURES_SHADER].sort_surfaces = 1;
	vb_degenerate_triangles = 0;
	number_of_vb_triangles = 0;
	number_of_keys = 0;
	links = safe_malloc_aligned_memory(pool, database->number_of_geometry * sizeof(GEOMETRY_LINK), 0);
	for (loop = 0; loop < database->number_of_geometry; loop++)
	{
		links[loop].geometry = &database->geometry[loop];
		links[loop].next = NULL;
		links[loop].previous = NULL;
		links[loop].unknown_4 = 0;
		stream = &streams[0] + get_geometry_stream_type(&database->geometry[loop]);
		if (stream->sort_surfaces)
			number_of_keys = add_geometry_surface_keys(&database->geometry[loop], keys, number_of_keys, MAX_SURFACE_KEYS);
		database->geometry[loop].index_buffer = NULL;
		database->geometry[loop].vertex_buffer = NULL;
	}
	if (!number_of_keys)
		number_of_keys++;
	for (loop = 0; loop < database->number_of_geometry; loop++)
	{
		stream = &streams[0] + get_geometry_stream_type(&database->geometry[loop]);
		stream->key = NULL;
		get_geometry_size(stream, &database->geometry[loop], &number_of_vertices, &number_of_indices);
		if (number_of_vertices)
		{
			if (!geometry_fits_in_stream(stream, number_of_vertices, number_of_indices))
			{
				stream->current_buffer++;
				stream->number_of_buffers++;
			}
			add_geometry_to_stream(stream, &links[loop]);
			stream->buffers[stream->current_buffer].indices += number_of_indices;
			stream->buffers[stream->current_buffer].vertices += number_of_vertices;
			stream->buffers[stream->current_buffer].total_indices += number_of_indices;
			stream->buffers[stream->current_buffer].total_vertices += number_of_vertices;
		}
	}
	for (loop = 0; loop < NUMBER_OF_VERTEX_STREAMS; loop++)
	{
		stream = &streams[loop];
		stream->current_buffer = 0;
		stream->buffers[0].indices = 0;
		stream->buffers[0].vertices = 0;
		stream->index_buffer = NULL;
		stream->vertex_buffer = NULL;
		stream->index_ptr = NULL;
		stream->vertex_ptr = NULL;
		for (loop2 = 0; loop2 < stream->number_of_buffers; loop2++)
		{
			stream->current_buffer = loop2;
			if (stream->buffers[loop2].total_indices || stream->buffers[loop2].total_vertices)
			{
				create_stream_buffers(stream);
				if (stream->sort_surfaces)
				{
					int key_loop;

					for (key_loop = 0; key_loop < number_of_keys; key_loop++)
					{
						GEOMETRY_LINK *link;

						stream->key = &keys[key_loop];
						link = stream->buffers[loop2].head;
						while (link)
						{
							OBJECT_3D_GEOMETRY *geometry = link->geometry;

							get_geometry_size(stream, geometry, &number_of_vertices, &number_of_indices);
							if (number_of_vertices)
							{
								geometry->index_buffer = stream->index_buffer;
								geometry->vertex_buffer = stream->vertex_buffer;
								add_geometry_to_buffers(stream, geometry, &added_vertices, &added_indices);
								stream->buffers[stream->current_buffer].indices += number_of_indices;
								stream->buffers[stream->current_buffer].vertices += number_of_vertices;
							}
							link = link->next;
						}
					}
				}
				else
				{
					GEOMETRY_LINK *link = stream->buffers[loop2].head;

					while (link)
					{
						OBJECT_3D_GEOMETRY *geometry = link->geometry;

						stream->key = NULL;
						get_geometry_size(stream, geometry, &number_of_vertices, &number_of_indices);
						if (number_of_vertices)
						{
							geometry->index_buffer = stream->index_buffer;
							geometry->vertex_buffer = stream->vertex_buffer;
							add_geometry_to_buffers(stream, geometry, &added_vertices, &added_indices);
							stream->buffers[stream->current_buffer].indices += number_of_indices;
							stream->buffers[stream->current_buffer].vertices += number_of_vertices;
						}
						link = link->next;
					}
				}
				if (stream->buffers[stream->current_buffer].indices)
				{
					unlock_d3d_index_buffer(stream->index_buffer);
					stream->index_ptr = NULL;
					stream->index_buffer = NULL;
				}
				if (stream->buffers[stream->current_buffer].vertices)
				{
					unlock_d3d_vertex_buffer(stream->vertex_buffer);
					stream->vertex_ptr = NULL;
					stream->vertex_buffer = NULL;
				}
			}
		}
	}
	if (links)
		safe_free(pool, links);
	set_d3d_indices(NULL, 0);
	set_d3d_pipeline_type(1);
	set_d3d_vertex_format(VERTEX_FORMAT_COLOUR);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	set_d3d_stream(0, NULL, 0);
}

// FUNCTION: 0x443bd0
void add_geometry_to_stream(VERTEX_STREAM *stream, GEOMETRY_LINK *link)
{
	link->next = NULL;
	link->previous = stream->buffers[stream->current_buffer].tail;
	if (stream->buffers[stream->current_buffer].tail)
		stream->buffers[stream->current_buffer].tail->next = link;
	else
		stream->buffers[stream->current_buffer].head = link;
	stream->buffers[stream->current_buffer].tail = link;
	stream->buffers[stream->current_buffer].number_of_geometry++;
}

// FUNCTION: 0x443c40
int geometry_fits_in_stream(VERTEX_STREAM *stream, int number_of_vertices, int number_of_indices)
{
	int fits = 1;

	if (stream->buffers[stream->current_buffer].indices + number_of_indices >= MAX_BUFFER_SIZE)
		fits = 0;
	if (stream->buffers[stream->current_buffer].vertices + number_of_vertices >= MAX_BUFFER_SIZE)
		fits = 0;
	return fits;
}

// FUNCTION: 0x443c90
void create_stream_buffers(VERTEX_STREAM *stream)
{
	int element_size;
	int type;
	int format;
	int size;

	if (stream->index_ptr || stream->index_buffer)
	{
		unlock_d3d_index_buffer(stream->index_buffer);
		stream->index_ptr = NULL;
		stream->index_buffer = NULL;
	}
	type = stream->type;
	format = stream->index_format;
	element_size = get_index_size(type);
	size = stream->buffers[stream->current_buffer].total_indices * element_size;
	stream->index_buffer = create_d3d_index_buffer(size, stream->index_usage, format, 0);
	stream->index_ptr = lock_d3d_index_buffer(stream->index_buffer, 0, size, 0);
	stream->buffers[stream->current_buffer].indices = 0;
	if (stream->vertex_ptr || stream->vertex_buffer)
	{
		unlock_d3d_vertex_buffer(stream->vertex_buffer);
		stream->vertex_ptr = NULL;
		stream->vertex_buffer = NULL;
	}
	format = stream->vertex_format;
	element_size = get_vertex_size(stream->type);
	size = stream->buffers[stream->current_buffer].total_vertices * element_size;
	stream->vertex_buffer = create_d3d_vertex_buffer(size, stream->vertex_usage, format, 0);
	stream->vertex_ptr = lock_d3d_vertex_buffer(stream->vertex_buffer, 0, size, 0);
	stream->buffers[stream->current_buffer].vertices = 0;
}

/* Several objects share a buffer, so the buffers are collected first. */
// FUNCTION: 0x443dc0
void destroy_object_3d_database_buffers(MEMORY_POOL pool, OBJECT_3D_DATABASE *database)
{
	struct D3D_BUFFER *index_buffers[MAX_DATABASE_BUFFERS];
	struct D3D_BUFFER *vertex_buffers[MAX_DATABASE_BUFFERS];
	int number_of_vertex_buffers;
	int loop;
	int loop2;
	int found;
	int number_of_index_buffers;

	set_d3d_indices(NULL, 0);
	set_d3d_pipeline_type(1);
	set_d3d_vertex_format(VERTEX_FORMAT_COLOUR);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	set_d3d_stream(0, NULL, 0);
	number_of_index_buffers = 0;
	number_of_vertex_buffers = 0;
	for (loop = database->number_of_geometry - 1; loop >= 0; loop--)
	{
		OBJECT_3D_GEOMETRY *geometry = &database->geometry[loop];

		if (geometry->index_buffer)
		{
			found = 0;
			for (loop2 = 0; loop2 < number_of_index_buffers; loop2++)
			{
				if (index_buffers[loop2] == geometry->index_buffer)
				{
					found = 1;
					break;
				}
			}
			if (!found)
				index_buffers[number_of_index_buffers++] = geometry->index_buffer;
		}
		if (geometry->vertex_buffer)
		{
			found = 0;
			for (loop2 = 0; loop2 < number_of_vertex_buffers; loop2++)
			{
				if (vertex_buffers[loop2] == geometry->vertex_buffer)
				{
					found = 1;
					break;
				}
			}
			if (!found)
				vertex_buffers[number_of_vertex_buffers++] = geometry->vertex_buffer;
		}
		geometry->index_buffer = NULL;
		geometry->vertex_buffer = NULL;
	}
	for (loop = 0; loop < number_of_index_buffers; loop++)
		release_d3d_index_buffer(index_buffers[loop]);
	for (loop = 0; loop < number_of_vertex_buffers; loop++)
		release_d3d_vertex_buffer(vertex_buffers[loop]);
}

// FUNCTION: 0x443f60
void get_surface_key(SURFACE_KEY *key, OBJECT_3D_SURFACE *surface)
{
	key->translucent = surface->translucent;
	key->additive = surface->additive;
	key->texture = surface->texture;
	key->second_texture = -1;
	if (surface->second_texture)
		key->second_texture = current_object_3d_surface_dark_texture.index;
	key->third_texture = -1;
	if (surface->third_texture)
		key->third_texture = current_object_3d_surface_shadow_texture.index;
}

// FUNCTION: 0x443fd0
int surface_keys_equal(SURFACE_KEY *key1, SURFACE_KEY *key2)
{
	return memcmp(key1, key2, sizeof(SURFACE_KEY)) == 0;
}

/* Adds the kinds of surface of an object that aren't in the list yet. */
// FUNCTION: 0x444000
int add_geometry_surface_keys(OBJECT_3D_GEOMETRY *geometry, SURFACE_KEY *keys, int number_of_keys, int maximum_keys)
{
	int key_loop;
	int found;
	int surface_loop;
	int loop;
	OBJECT_3D_SURFACES *surfaces;
	SURFACE_KEY key;

	for (loop = 0; loop < 2; loop++)
	{
		surfaces = &geometry->opaque;
		if (loop == 1)
			surfaces = &geometry->translucent;
		current_object_3d_surface = surfaces->surfaces;
		for (surface_loop = 0; surface_loop < surfaces->number_of_surfaces; surface_loop++)
		{
			read_object_3d_surface_header(current_object_3d_surface);
			found = 0;
			get_surface_key(&key, current_object_3d_surface);
			for (key_loop = 0; key_loop < number_of_keys; key_loop++)
			{
				if (memcmp(&keys[key_loop], &key, sizeof(SURFACE_KEY)) == 0)
					found = 1;
			}
			if (!found)
				{
					keys[number_of_keys] = key;
					number_of_keys++;
				}
			current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
		}
	}
	return number_of_keys;
}

// FUNCTION: 0x444120
void get_geometry_size(VERTEX_STREAM *stream, OBJECT_3D_GEOMETRY *geometry, int *number_of_vertices, int *number_of_indices)
{
	int surface_vertices;
	int loop;
	int total_vertices;
	int use_surface;
	int surface_indices;
	SURFACE_KEY key;
	int total_indices;
	int surface_loop;
	OBJECT_3D_SURFACES *surfaces;

	total_indices = 0;
	total_vertices = 0;
	for (loop = 0; loop < 2; loop++)
	{
		surfaces = &geometry->opaque;
		if (loop == 1)
			surfaces = &geometry->translucent;
		current_object_3d_faces = surfaces->indices;
		current_object_3d_surface = surfaces->surfaces;
		for (surface_loop = 0; surface_loop < surfaces->number_of_surfaces; surface_loop++)
		{
			check_surface_points();
			surface_indices = strips_to_triangle_list(NULL, 0, 0, 0);
			use_surface = 1;
			surface_vertices = current_object_3d_surface->number_of_points;
			use_surface = 1;
			if (stream->key)
			{
				read_object_3d_surface_header(current_object_3d_surface);
				get_surface_key(&key, current_object_3d_surface);
				if (!surface_keys_equal(stream->key, &key))
					use_surface = 0;
			}
			if (use_surface)
			{
				total_vertices += surface_vertices;
				total_indices += surface_indices;
			}
			current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
		}
	}
	*number_of_indices = total_indices;
	*number_of_vertices = total_vertices;
}

/* The triangle strips of a surface as a list of triangles; without a buffer it only counts. */
// FUNCTION: 0x444240
int strips_to_triangle_list(unsigned short *indices, int number_of_indices, int first_index, int first_vertex)
{
	unsigned short b;
	int clockwise;
	int strip_loop;
	unsigned short c;
	int loop;
	unsigned short a;

	for (strip_loop = 0; strip_loop < current_object_3d_surface->number_of_strips; strip_loop++)
	{
		clockwise = 1;
		current_object_3d_strip_data = current_object_3d_faces + 1;
		a = current_object_3d_strip_data[0];
		b = current_object_3d_strip_data[1];
		for (loop = 0; loop < *current_object_3d_faces - 2; loop++)
		{
			c = current_object_3d_strip_data[loop + 2];
			if (a == b || a == c || b == c)
				vb_degenerate_triangles++;
			else
			{
				if (indices)
				{
					indices[first_index + number_of_indices] = a + first_vertex;
					if (clockwise)
					{
						indices[first_index + number_of_indices + 1] = first_vertex + b;
						indices[first_index + number_of_indices + 2] = c + first_vertex;
					}
					else
					{
						indices[first_index + number_of_indices + 1] = c + first_vertex;
						indices[first_index + number_of_indices + 2] = first_vertex + b;
					}
				}
				number_of_indices += 3;
				number_of_vb_triangles++;
			}
			clockwise = !clockwise;
			a = b;
			b = c;
		}
		current_object_3d_faces += *current_object_3d_faces + 1;
	}
	return number_of_indices;
}

/* source uncertain (docs/uncertain-matches.md) */
// FUNCTION: 0x444380
void check_surface_points(void)
{
	int length;
	int point;
	char used[MAX_SURFACE_POINTS];
	int loop;
	int strip_loop;
	unsigned short *strips;

	strips = current_object_3d_faces;
	memset(used, 0, sizeof(used));
	for (strip_loop = 0; strip_loop < current_object_3d_surface->number_of_strips; strip_loop++)
	{
		current_object_3d_strip_data = current_object_3d_faces + 1;
		for (loop = 0; loop < *current_object_3d_faces; loop++)
		{
			int index = current_object_3d_strip_data[loop];

			used[index] = 1;
		}
		length = *current_object_3d_faces;
		current_object_3d_faces += length + 1;
	}
	for (point = 0; point < current_object_3d_surface->number_of_points; point++)
	{
		if (!used[point])
		{
#line 1181 "\modules5\3d\pc\3dobjvb.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Surface point not referenced");
		}
	}
	current_object_3d_faces = strips;
}

// FUNCTION: 0x444490
void set_vertex_position(VECTOR3 *position, VECTOR3 *point, OBJECT_3D_GEOMETRY *geometry)
{
	position->x = point->x;
	position->y = point->y;
	position->z = point->z;
	if (geometry->opaque.has_offset)
	{
		position->x += geometry->x_offset;
		position->z += geometry->z_offset;
	}
}

// FUNCTION: 0x4444c0
void set_vertex_colour(RGB_COLOUR *vertex_colour, signed char *colour, OBJECT_3D_GEOMETRY *geometry)
{
	int r = colour[0];
	int g = colour[1];
	int b = colour[2];

	if (r < 0)
		r += 255;
	if (g < 0)
		g += 255;
	if (b < 0)
		b += 255;
	vertex_colour->r = r;
	vertex_colour->g = g;
	vertex_colour->b = b;
	vertex_colour->a = object_3d_surface_rgba.a;
}

// FUNCTION: 0x444520
void set_vertex_normal(VECTOR3 *vertex_normal, signed char *normal, OBJECT_3D_GEOMETRY *geometry)
{
	VECTOR v;

	v.x = normal[0] / 127.0f;
	v.y = normal[1] / 127.0f;
	v.z = normal[2] / 127.0f;
	v.w = 0.0f;
	vector_xyz_safe_normalise_function(&v, &v);
	vertex_normal->x = v.x;
	vertex_normal->y = v.y;
	vertex_normal->z = v.z;
}

// FUNCTION: 0x444590
void set_vertex_texture(TEXTURE_COORDINATE *vertex_texture, int clear, short *texture, int has_texture)
{
	if (clear)
	{
		vertex_texture->u = 0.5f;
		vertex_texture->v = 0.5f;
	}
	if (has_texture)
	{
		vertex_texture->u = texture[0] / 2048.0f;
		vertex_texture->v = texture[1] / 2048.0f;
	}
}

// FUNCTION: 0x4445c0
void set_vertex_bones(VECTOR *vertex_bones, unsigned char *bones, OBJECT_3D_GEOMETRY *geometry)
{
	vertex_bones->x = (float)(bones[0] * 4);
	vertex_bones->y = (float)(bones[1] * 4);
	vertex_bones->z = (float)(bones[2] * 4);
	vertex_bones->w = (float)(bones[3] * 4);
}

// FUNCTION: 0x444610
void set_vertex_weights(VECTOR *vertex_weights, VECTOR *weights, OBJECT_3D_GEOMETRY *geometry)
{
	vertex_weights->x = weights->x;
	vertex_weights->y = weights->y;
	vertex_weights->z = weights->z;
	vertex_weights->w = weights->w;
}

/* Where an element of a vertex is, for each type of vertex. */
// FUNCTION: 0x4446c0
void *get_vertex_element(char *vertices, int type, int element, int vertex)
{
	char *element_ptr;

	switch (type)
	{
		case VERTEX_STREAM_COLOUR:
		case VERTEX_STREAM_COLOUR_SHADER:
			element_ptr = get_vertex_size(type) * vertex + vertices;
			switch (element)
			{
				case VERTEX_ELEMENT_POSITION:
					return element_ptr;
				case VERTEX_ELEMENT_COLOUR:
					return element_ptr + 0xc;
				case VERTEX_ELEMENT_TEXTURE_1:
					return element_ptr + 0x10;
				default:
#line 1358 "\modules5\3d\pc\3dobjvb.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Illegal element type on vertex stream");
					break;
			}
			break;
		case VERTEX_STREAM_COLOUR_2_TEXTURES:
		case VERTEX_STREAM_COLOUR_2_TEXTURES_SHADER:
			element_ptr = get_vertex_size(type) * vertex + vertices;
			switch (element)
			{
				case VERTEX_ELEMENT_POSITION:
					return element_ptr;
				case VERTEX_ELEMENT_COLOUR:
					return element_ptr + 0xc;
				case VERTEX_ELEMENT_TEXTURE_1:
					return element_ptr + 0x10;
				case VERTEX_ELEMENT_TEXTURE_2:
					return element_ptr + 0x18;
				default:
#line 1383 "\modules5\3d\pc\3dobjvb.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Illegal element type on vertex stream");
					break;
			}
			break;
		case VERTEX_STREAM_COLOUR_3_TEXTURES:
		case VERTEX_STREAM_COLOUR_3_TEXTURES_SHADER:
			element_ptr = get_vertex_size(type) * vertex + vertices;
			switch (element)
			{
				case VERTEX_ELEMENT_POSITION:
					return element_ptr;
				case VERTEX_ELEMENT_COLOUR:
					return element_ptr + 0xc;
				case VERTEX_ELEMENT_TEXTURE_1:
					return element_ptr + 0x10;
				case VERTEX_ELEMENT_TEXTURE_2:
					return element_ptr + 0x18;
				case VERTEX_ELEMENT_TEXTURE_3:
					return element_ptr + 0x20;
				default:
#line 1409 "\modules5\3d\pc\3dobjvb.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Illegal element type on vertex stream");
					break;
			}
			break;
		case VERTEX_STREAM_NORMAL:
		case VERTEX_STREAM_NORMAL_SHADER:
			element_ptr = get_vertex_size(type) * vertex + vertices;
			switch (element)
			{
				case VERTEX_ELEMENT_POSITION:
					return element_ptr;
				case VERTEX_ELEMENT_NORMAL:
					return element_ptr + 0xc;
				case VERTEX_ELEMENT_TEXTURE_1:
					return element_ptr + 0x18;
				default:
#line 1433 "\modules5\3d\pc\3dobjvb.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Illegal element type on vertex stream");
					break;
			}
			break;
		case VERTEX_STREAM_NORMAL_BONES:
			element_ptr = get_vertex_size(type) * vertex + vertices;
			switch (element)
			{
				case VERTEX_ELEMENT_POSITION:
					return element_ptr;
				case VERTEX_ELEMENT_NORMAL:
					return element_ptr + 0xc;
				case VERTEX_ELEMENT_TEXTURE_1:
					return element_ptr + 0x18;
				case VERTEX_ELEMENT_WEIGHTS:
					return element_ptr + 0x20;
				case VERTEX_ELEMENT_BONES:
					return element_ptr + 0x30;
				default:
#line 1458 "\modules5\3d\pc\3dobjvb.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Illegal element type on vertex stream");
			}
		case VERTEX_STREAM_COLOUR_BONES:
			element_ptr = get_vertex_size(type) * vertex + vertices;
			switch (element)
			{
				case VERTEX_ELEMENT_POSITION:
					return element_ptr;
				case VERTEX_ELEMENT_COLOUR:
					return element_ptr + 0xc;
				case VERTEX_ELEMENT_TEXTURE_1:
					return element_ptr + 0x10;
				case VERTEX_ELEMENT_WEIGHTS:
					return element_ptr + 0x18;
				case VERTEX_ELEMENT_BONES:
					return element_ptr + 0x28;
				default:
#line 1481 "\modules5\3d\pc\3dobjvb.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Illegal element type on vertex stream");
			}
		default:
#line 1490 "\modules5\3d\pc\3dobjvb.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown vertex stream type: %d", type);
			break;
	}
	return NULL;
}

/* Writes the surfaces of an object into the buffers and tells the surfaces where they are. */
// FUNCTION: 0x4448a0
void add_geometry_to_buffers(VERTEX_STREAM *stream, OBJECT_3D_GEOMETRY *geometry, int *number_of_vertices, int *number_of_indices)
{
	void *element;
	int first_vertex;
	int first_index;
	OBJECT_3D_SURFACES *surfaces;
	int surface_vertices;
	int surface_loop;
	int surface_indices;
	char *points;
	char *vertices;
	int vertex_loop;
	int use_surface;
	int loop;

	*number_of_indices = 0;
	*number_of_vertices = 0;
	first_vertex = stream->buffers[stream->current_buffer].vertices;
	first_index = stream->buffers[stream->current_buffer].indices;
	for (loop = 0; loop < 2; loop++)
	{
		surfaces = &geometry->opaque;
		if (loop == 1)
			surfaces = &geometry->translucent;
		current_object_3d_faces = surfaces->indices;
		current_object_3d_surface = surfaces->surfaces;
		points = surfaces->points;
		for (surface_loop = 0; surface_loop < surfaces->number_of_surfaces; surface_loop++)
		{
			use_surface = 1;
			if (stream->key)
			{
				SURFACE_KEY key;

				read_object_3d_surface_header(current_object_3d_surface);
				get_surface_key(&key, current_object_3d_surface);
				if (!surface_keys_equal(stream->key, &key))
					use_surface = 0;
			}
			set_object_3d_surface_streams(surfaces->has_colours, &points);
			if (use_surface)
			{
				surface_vertices = current_object_3d_surface->number_of_points;
				vertices = stream->vertex_ptr + get_vertex_size(stream->type) * first_vertex;
				for (vertex_loop = 0; vertex_loop < surface_vertices; vertex_loop++)
				{
					element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_POSITION, vertex_loop);
					set_vertex_position(element,
						(VECTOR3 *)(current_object_3d_surface_points + vertex_loop * sizeof(VECTOR3)), geometry);
					element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_TEXTURE_1, vertex_loop);
					set_vertex_texture(element, 1,
						(short *)(current_object_3d_surface_point_texture_list + vertex_loop * 4), current_object_3d_surface->texture != NO_TEXTURE);
					switch (stream->type)
					{
						case VERTEX_STREAM_COLOUR:
						case VERTEX_STREAM_COLOUR_SHADER:
							element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_COLOUR, vertex_loop);
							set_vertex_colour(element,
								(signed char *)(current_object_3d_surface_point_normals + vertex_loop * 4), geometry);
							break;
						case VERTEX_STREAM_COLOUR_2_TEXTURES:
						case VERTEX_STREAM_COLOUR_2_TEXTURES_SHADER:
							element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_COLOUR, vertex_loop);
							set_vertex_colour(element,
								(signed char *)(current_object_3d_surface_point_normals + vertex_loop * 4), geometry);
							element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_TEXTURE_2, vertex_loop);
							set_vertex_texture(element, 1, (short *)(current_object_3d_surface_point_dark_texture_list + vertex_loop * 4), current_object_3d_surface->second_texture);
							set_vertex_texture(element, 0, (short *)(current_object_3d_surface_point_shadow_texture_list + vertex_loop * 4), current_object_3d_surface->third_texture);
							break;
						case VERTEX_STREAM_COLOUR_3_TEXTURES:
						case VERTEX_STREAM_COLOUR_3_TEXTURES_SHADER:
							element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_COLOUR, vertex_loop);
							set_vertex_colour(element,
								(signed char *)(current_object_3d_surface_point_normals + vertex_loop * 4), geometry);
							element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_TEXTURE_2, vertex_loop);
							set_vertex_texture(element, 1,
								(short *)(current_object_3d_surface_point_dark_texture_list + vertex_loop * 4), current_object_3d_surface->second_texture);
							element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_TEXTURE_3, vertex_loop);
							set_vertex_texture(element, 1,
								(short *)(current_object_3d_surface_point_shadow_texture_list + vertex_loop * 4), current_object_3d_surface->third_texture);
							break;
						case VERTEX_STREAM_NORMAL:
						case VERTEX_STREAM_NORMAL_SHADER:
							element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_NORMAL, vertex_loop);
							set_vertex_normal(element,
								(signed char *)(object_3d_surface_point_diffuse + vertex_loop * 4), geometry);
							break;
						case VERTEX_STREAM_NORMAL_BONES:
							element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_BONES, vertex_loop);
							set_vertex_bones(element,
								(unsigned char *)(object_3d_surface_point_bone_list + vertex_loop * 4), geometry);
							element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_WEIGHTS, vertex_loop);
							set_vertex_weights(element,
								(VECTOR *)(current_object_3d_surface_blend_factor_list + vertex_loop * sizeof(VECTOR)), geometry);
							element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_NORMAL, vertex_loop);
							set_vertex_normal(element,
								(signed char *)(object_3d_surface_point_diffuse + vertex_loop * 4), geometry);
							break;
						case VERTEX_STREAM_COLOUR_BONES:
							element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_BONES, vertex_loop);
							set_vertex_bones(element,
								(unsigned char *)(object_3d_surface_point_bone_list + vertex_loop * 4), geometry);
							element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_WEIGHTS, vertex_loop);
							set_vertex_weights(element,
								(VECTOR *)(current_object_3d_surface_blend_factor_list + vertex_loop * sizeof(VECTOR)), geometry);
							element = get_vertex_element(vertices, stream->type, VERTEX_ELEMENT_COLOUR, vertex_loop);
							set_vertex_colour(element,
								(signed char *)(current_object_3d_surface_point_normals + vertex_loop * 4), geometry);
							break;
					}
				}
				surface_indices = strips_to_triangle_list(stream->index_ptr, 0, first_index, first_vertex);
				current_object_3d_surface->first_vertex = first_vertex;
				current_object_3d_surface->number_of_vertices = surface_vertices;
				current_object_3d_surface->first_index = first_index;
				current_object_3d_surface->number_of_indices = surface_indices;
				first_vertex += surface_vertices;
				first_index += surface_indices;
				*number_of_indices += surface_indices;
				*number_of_vertices += surface_vertices;
			}
			else
				surface_indices = strips_to_triangle_list(NULL, 0, first_index, first_vertex);
			current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
		}
	}
}

// FUNCTION: 0x444d80
void vb_stub_444d80(void)
{
}

// FUNCTION: 0x444d90
void vb_stub_444d90(void)
{
}

// FUNCTION: 0x444da0
void *lock_geometry_vertex_buffer(OBJECT_3D_GEOMETRY *geometry)
{
	return lock_d3d_vertex_buffer(geometry->vertex_buffer, 0, 0, 0);
}

// FUNCTION: 0x444dc0
void unlock_geometry_vertex_buffer(OBJECT_3D_GEOMETRY *geometry)
{
	unlock_d3d_vertex_buffer(geometry->vertex_buffer);
}

// FUNCTION: 0x444dd0
int get_index_size(int type)
{
	return sizeof(unsigned short);
}

// FUNCTION: 0x444e00
int get_vertex_size(int type)
{
	switch (type)
	{
		case VERTEX_STREAM_COLOUR:
		case VERTEX_STREAM_COLOUR_SHADER:
			return 0x18;
		case VERTEX_STREAM_COLOUR_2_TEXTURES:
		case VERTEX_STREAM_COLOUR_2_TEXTURES_SHADER:
			return 0x20;
		case VERTEX_STREAM_COLOUR_3_TEXTURES:
		case VERTEX_STREAM_COLOUR_3_TEXTURES_SHADER:
			return 0x28;
		case VERTEX_STREAM_NORMAL:
		case VERTEX_STREAM_NORMAL_SHADER:
			return 0x20;
		case VERTEX_STREAM_NORMAL_BONES:
			return 0x40;
		case VERTEX_STREAM_COLOUR_BONES:
			return 0x38;
		default:
#line 1817 "\modules5\3d\pc\3dobjvb.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Trying to get the size of an unknown stream type: %s", type);
			return 0;
	}
}

// FUNCTION: 0x444e70
int get_geometry_stream_type(OBJECT_3D_GEOMETRY *geometry)
{
	if (geometry->opaque.has_colours)
	{
		if (!geometry_uses_fixed_pipeline(geometry))
		{
			if (geometry_has_bones(geometry))
				return VERTEX_STREAM_COLOUR_BONES;
			if (geometry->opaque.has_second_texture && geometry->opaque.has_third_texture)
				return VERTEX_STREAM_COLOUR_3_TEXTURES_SHADER;
			else if (geometry->opaque.has_second_texture || geometry->opaque.has_third_texture)
				return VERTEX_STREAM_COLOUR_2_TEXTURES_SHADER;
			else
				return VERTEX_STREAM_COLOUR_SHADER;
		}
		else
		{
			if (geometry->opaque.has_second_texture && geometry->opaque.has_third_texture)
				return VERTEX_STREAM_COLOUR_3_TEXTURES;
			else if (geometry->opaque.has_second_texture || geometry->opaque.has_third_texture)
				return VERTEX_STREAM_COLOUR_2_TEXTURES;
			else
				return VERTEX_STREAM_COLOUR;
		}
	}
	else
	{
		if (geometry_uses_fixed_pipeline(geometry))
			return VERTEX_STREAM_NORMAL;
		else if (geometry_has_bones(geometry))
			return VERTEX_STREAM_NORMAL_BONES;
		else
			return VERTEX_STREAM_NORMAL_SHADER;
	}
}

// FUNCTION: 0x444f50
int geometry_uses_fixed_pipeline(OBJECT_3D_GEOMETRY *geometry)
{
	if (geometry->opaque.has_bones)
		return 0;
	switch (get_renderer_type())
	{
		case 1:
		case 2:
			return 1;
		case 3:
		case 4:
			return 0;
		default:
#line 1955 "\modules5\3d\pc\3dobjvb.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown rendering system");
			return 0;
	}
}

// FUNCTION: 0x444fa0
int geometry_has_bones(OBJECT_3D_GEOMETRY *geometry)
{
	return geometry->opaque.has_bones != 0;
}

/* Sets the buffers of an object for the fixed pipeline. */
// FUNCTION: 0x444fb0
void set_geometry_buffers(int unused, OBJECT_3D_GEOMETRY *geometry, int *second_texture_stage, int *third_texture_stage)
{
	int vertex_format;
	int vertex_size;

	set_d3d_indices(geometry->index_buffer, 0);
	if (geometry->opaque.has_colours)
	{
		if (geometry->opaque.has_second_texture && geometry->opaque.has_third_texture)
		{
			if (second_texture_stage)
				*second_texture_stage = 1;
			if (third_texture_stage)
				*third_texture_stage = 2;
			vertex_size = 0x28;
			vertex_format = VERTEX_FORMAT_COLOUR_3_TEXTURES;
		}
		else if (geometry->opaque.has_second_texture || geometry->opaque.has_third_texture)
		{
			if (second_texture_stage)
				*second_texture_stage = 1;
			if (third_texture_stage)
				*third_texture_stage = 1;
			vertex_size = 0x20;
			vertex_format = VERTEX_FORMAT_COLOUR_2_TEXTURES;
		}
		else
		{
			vertex_size = 0x18;
			vertex_format = VERTEX_FORMAT_COLOUR;
		}
	}
	else
	{
		vertex_size = 0x20;
		vertex_format = VERTEX_FORMAT_NORMAL;
	}
	set_d3d_pipeline_type(1);
	set_d3d_vertex_format(vertex_format);
	set_vertex_shader(-1);
	set_pixel_shader(-1);
	set_d3d_stream(0, geometry->vertex_buffer, vertex_size);
}

/* Sets the buffers of an object for a vertex shader. */
// FUNCTION: 0x445070
int set_geometry_shader_buffers(OBJECT_3D_GEOMETRY *geometry)
{
	int vertex_size;

	set_d3d_indices(geometry->index_buffer, 0);
	if (geometry->opaque.has_colours)
	{
		if (geometry->opaque.has_bones)
			vertex_size = 0x38;
		else if (geometry->opaque.has_second_texture && geometry->opaque.has_third_texture)
			vertex_size = 0x28;
		else if (geometry->opaque.has_second_texture || geometry->opaque.has_third_texture)
			vertex_size = 0x20;
		else
			vertex_size = 0x18;
	}
	else
	{
		if (geometry->opaque.has_bones)
			vertex_size = 0x40;
		else
			vertex_size = 0x20;
	}
	set_d3d_stream(0, geometry->vertex_buffer, vertex_size);
	return vertex_size;
}

// FUNCTION: 0x4450f0
void set_vb_reflection_texture(TEXTURE *texture)
{
	vb_reflection_texture = texture;
	texture->field_b_1 = 0;
	texture->field_b_3 = 0;
	texture->field_b_5 = 3;
}

// FUNCTION: 0x445110
void set_vb_specular_texture(TEXTURE *texture)
{
	vb_specular_texture = texture;
}

// FUNCTION: 0x445120
void draw_object_3d_triangles(int first_vertex, int number_of_vertices, int first_index, int number_of_indices)
{
	draw_d3d_triangle_list(first_vertex, number_of_vertices, first_index, number_of_indices);
}
