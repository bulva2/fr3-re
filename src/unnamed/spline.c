/* Object 82 (FR2 and TIR: \modules3\maths\spline.c; FR3's path unknown): interpolants, spline indices and Catmull-Rom
   splines. Names are FR2's where it has them. */

#include <vector.h>
#include <matrix.h>

/* FR2's normalise_interpolant; mb_intrp.c and ob_creat.c still call it by address. */
// FUNCTION: 0x42af00
float func_42af00(float interpolant)
{
	float normalised_interpolant = interpolant;

	while (normalised_interpolant >= 1.0f)
		normalised_interpolant -= 1.0f;
	while (normalised_interpolant < 0.0f)
		normalised_interpolant += 1.0f;
	return normalised_interpolant;
}

// FUNCTION: 0x42af50
void get_spline_indices_from_base_index(int *indices, int max_index)
{
	if (indices[1] > 0)
	{
		indices[0] = indices[1] - 1;
		if (indices[1] < max_index - 2)
		{
			indices[2] = indices[1] + 1;
			indices[3] = indices[1] + 2;
		}
		else if (indices[1] < max_index - 1)
		{
			indices[2] = indices[1] + 1;
			indices[3] = 0;
		}
		else
		{
			indices[2] = 0;
			indices[3] = 1;
		}
	}
	else
	{
		indices[0] = max_index - 1;
		indices[2] = 1;
		indices[3] = 2;
	}
}

// FUNCTION: 0x42afc0
void get_clamped_spline_indices_from_base_index(int *indices, int max_index)
{
	if (indices[1] > 0)
	{
		indices[0] = indices[1] - 1;
		if (indices[1] < max_index - 2)
		{
			indices[2] = indices[1] + 1;
			indices[3] = indices[1] + 2;
		}
		else if (indices[1] < max_index - 1)
		{
			indices[2] = indices[1] + 1;
			indices[3] = indices[1] + 1;
		}
		else
		{
			indices[2] = indices[0];
			indices[3] = indices[0];
		}
	}
	else
	{
		indices[0] = 0;
		indices[2] = 1;
		if (max_index > 2)
			indices[3] = 2;
		else
			indices[3] = 1;
	}
}

// FUNCTION: 0x42b030
VECTOR get_hermite_weights(float u)
{
	VECTOR weights;
	float u_squared = u * u;
	float u_cubed = u_squared * u;

	weights.x = 2.0f * u_cubed - 3.0f * u_squared + 1.0f;
	weights.y = -2.0f * u_cubed + 3.0f * u_squared;
	weights.z = u_cubed - 2.0f * u_squared + u;
	weights.w = u_cubed - u_squared;
	return weights;
}

// FUNCTION: 0x42b0a0
void get_1d_float_from_catmull_rom_spline(float *value, float p1, float p2, float p3, float p4, float u)
{
	VECTOR weights;
	float t1 = (p3 - p1) * 0.5f;
	float t2 = (p4 - p2) * 0.5f;

	weights = get_hermite_weights(u);
	/* source uncertain (docs/uncertain-matches.md): the (double) decides which of the first two products comes first */
	*value = (float)((double)p2 * weights.x) + p3 * weights.y + t1 * weights.z + t2 * weights.w;
}

// FUNCTION: 0x42b110
void get_3d_vector_from_hermite_spline(VECTOR *vertex, VECTOR *t1, VECTOR *p1, VECTOR *p2, VECTOR *t2, float u)
{
	VECTOR mat[4];
	VECTOR weights;

	weights = get_hermite_weights(u);
	mat[0].x = p1->x;
	mat[0].y = p1->y;
	mat[0].z = p1->z;
	mat[0].w = p1->w;
	mat[1].x = p2->x;
	mat[1].y = p2->y;
	mat[1].z = p2->z;
	mat[1].w = p2->w;
	mat[2].x = t1->x;
	mat[2].y = t1->y;
	mat[2].z = t1->z;
	mat[2].w = t1->w;
	mat[3].x = t2->x;
	mat[3].y = t2->y;
	mat[3].z = t2->z;
	mat[3].w = t2->w;
	multiply_4d_matrix_vector(vertex, mat, &weights);
}

// FUNCTION: 0x42b1b0
void get_3d_vector_from_catmull_rom_spline(VECTOR *vertex, VECTOR *p1, VECTOR *p2, VECTOR *p3, VECTOR *p4, float u)
{
	VECTOR mat[4];
	VECTOR weights;
	float t1_x;
	float t2_x;
	float t1_y;
	float t2_y;
	float t1_z;
	float t2_z;
	float t1_w;
	float t2_w;

	t1_x = p3->x - p1->x;
	t1_x *= 0.5f;
	t1_y = p3->y - p1->y;
	t1_y *= 0.5f;
	t1_z = p3->z - p1->z;
	t1_z *= 0.5f;
	t1_w = p3->w - p1->w;
	t1_w *= 0.5f;
	t2_x = p4->x - p2->x;
	t2_x *= 0.5f;
	t2_y = p4->y - p2->y;
	t2_y *= 0.5f;
	t2_z = p4->z - p2->z;
	t2_z *= 0.5f;
	t2_w = p4->w - p2->w;
	t2_w *= 0.5f;
	weights = get_hermite_weights(u);
	mat[0].x = p2->x;
	mat[0].y = p2->y;
	mat[0].z = p2->z;
	mat[0].w = p2->w;
	mat[1].x = p3->x;
	mat[1].y = p3->y;
	mat[1].z = p3->z;
	mat[1].w = p3->w;
	mat[2].x = t1_x;
	mat[2].y = t1_y;
	mat[2].z = t1_z;
	mat[2].w = t1_w;
	mat[3].x = t2_x;
	mat[3].y = t2_y;
	mat[3].z = t2_z;
	mat[3].w = t2_w;
	multiply_4d_matrix_vector(vertex, mat, &weights);
}

// FUNCTION: 0x42b2e0
void get_3d_vector_from_bezier_spline(VECTOR *vertex, VECTOR p1, VECTOR p2, VECTOR p3, VECTOR p4, float u)
{
	VECTOR mat[4];
	VECTOR weights;
	float u_squared;
	float u_cubed;
	float three_u;
	float three_u_squared;
	float three_u_cubed;
	float w0;
	float w1;
	float w2;

	mat[0].x = p1.x;
	mat[0].y = p1.y;
	mat[0].z = p1.z;
	mat[0].w = p1.w;
	mat[1].x = p2.x;
	mat[1].y = p2.y;
	mat[1].z = p2.z;
	mat[1].w = p2.w;
	mat[2].x = p3.x;
	mat[2].y = p3.y;
	mat[2].z = p3.z;
	mat[2].w = p3.w;
	mat[3].x = p4.x;
	mat[3].y = p4.y;
	mat[3].z = p4.z;
	mat[3].w = p4.w;
	u_squared = u * u;
	u_cubed = u_squared * u;
	three_u = 3.0f * u;
	three_u_squared = 3.0f * u_squared;
	three_u_cubed = 3.0f * u_cubed;
	w0 = 1.0f - three_u + three_u_squared - u_cubed;
	w1 = three_u - 6.0f * u_squared + three_u_cubed;
	w2 = three_u_squared - three_u_cubed;
	weights.x = w0;
	weights.y = w1;
	weights.z = w2;
	weights.w = u_cubed;
	multiply_4d_matrix_vector(vertex, mat, &weights);
}
