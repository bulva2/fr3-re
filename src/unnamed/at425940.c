/* Original names and file unknown: the depth range used for the z buffer, and clearing it through Direct3D 8. */

#include <d3dinfo.h>
#include <string.h>

/* declared first: it puts these in the symbol block the original has (BSS order) */
extern double depth_centre;
extern double depth_lower;
extern double depth_maximum;
extern double depth_multiplier;
extern double depth_add;

typedef struct D3D_DEVICE D3D_DEVICE;

typedef struct
{
	void *methods[43];
	long (__stdcall *Clear)(D3D_DEVICE *device, unsigned long count, void *rects, unsigned long flags, unsigned long colour,
		float z, unsigned long stencil);
} D3D_DEVICE_VTBL;

struct D3D_DEVICE
{
	D3D_DEVICE_VTBL *lpVtbl;
};

extern int d3d_device_ready;

int depth_compare_function = 4;
int depth_unread_compare_function = 2;
double depth_z_bias;
double depth_near_bias; /* nothing reads it */
double depth_centre;
double depth_lower;
double depth_maximum;
double depth_multiplier;
double depth_add;

// FUNCTION: 0x425940
void set_depth_buffer_range(float near_z, float far_z, float minimum, float maximum)
{
	float offset;

	depth_multiplier = far_z * near_z * (maximum - minimum) / (far_z - near_z);
	offset = (minimum - maximum) * far_z / (far_z - near_z) + maximum;
	depth_add = offset;
	depth_maximum = offset + (maximum - minimum) * 4.0f / 65535.0;
	depth_centre = depth_add;
	depth_lower = depth_add - (maximum - minimum) * 4.0f / 65535.0;
	depth_z_bias = depth_add + (maximum - minimum) * 6.0f / 65535.0;
}

// FUNCTION: 0x4259e0
void clear_depth_buffer(void)
{
	if (d3d.device && d3d_device_ready)
		d3d.device->lpVtbl->Clear(d3d.device, 0, 0, 2, -1, 1.0f, 0);
}

// FUNCTION: 0x425a20
void clear_depth_buffer_to_z(float z)
{
	d3d.device->lpVtbl->Clear(d3d.device, 0, 0, 2, -1, (float)(depth_multiplier / z + depth_add), 0);
}
