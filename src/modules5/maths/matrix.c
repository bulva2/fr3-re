/* \\modules5\\maths\\matrix.c: building matrices from angles, normals and quaternions, projections, products. Names, parameters and most
   locals are FR2's; the pitch and roll matrices' names are ours. */

#include <math.h>
#include <debug.h>
#include <vector.h>
#include <matrix.h>

extern void debug_printf(const char *format, ...);
extern void vector_xyz_normalise_function(VECTOR *result, VECTOR *vector);
extern void vector_xyz_safe_normalise_function(VECTOR *result, VECTOR *vector);
extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *a, VECTOR *b);

// FUNCTION: 0x429eb0
void debug_log_matrix(char *string, VIEWPOINT *mat)
{
	int i;

#line 21 "\modules5\maths\matrix.c"
	set_error_location(__FILE__, __LINE__, 0); debug_printf(string);
	for (i = 0; i < 4; i++)
	{
		float x = ((float (*)[4])mat)[i][0];
		float y = ((float (*)[4])mat)[i][1];
		float z = ((float (*)[4])mat)[i][2];
		float w = ((float (*)[4])mat)[i][3];

#line 30 "\modules5\maths\matrix.c"
		set_error_location(__FILE__, __LINE__, 0); debug_printf("%f %f %f %f", x, y, z, w);
	}
}

// FUNCTION: 0x429f50
void get_3d_transformation_matrix(VIEWPOINT *m, float heading, float pitch, float roll)
{
	float sinh;
	float cosh;
	float sinp;
	float cosp;
	float sinr;
	float cosr;
	float sinrsinh;
	float sinrcosh;
	float cosrsinh;
	float cosrcosh;

	get_sin_cos_pair(heading, &sinh, &cosh);
	get_sin_cos_pair(pitch, &sinp, &cosp);
	get_sin_cos_pair(roll, &sinr, &cosr);
	sinrsinh = sinr * sinh;
	sinrcosh = sinr * cosh;
	cosrcosh = cosr * cosh;
	cosrsinh = cosr * sinh;
	m->xv.x = sinrsinh * sinp + cosrcosh;
	m->xv.y = -sinr * cosp;
	m->xv.z = sinrcosh * sinp - cosrsinh;
	m->xv.w = 0.0f;
	m->yv.x = sinrcosh - cosrsinh * sinp;
	m->yv.y = cosr * cosp;
	m->yv.z = -sinrsinh - cosrcosh * sinp;
	m->yv.w = 0.0f;
	m->zv.x = cosp * sinh;
	m->zv.y = sinp;
	m->zv.z = cosp * cosh;
	m->zv.w = 0.0f;
	m->position.x = 0.0f;
	m->position.y = 0.0f;
	m->position.z = 0.0f;
	m->position.w = 1.0f;
}

// FUNCTION: 0x42a040
void get_3d_transformation_heading_pitch_matrix(VIEWPOINT *m, float heading, float pitch)
{
	float sinh;
	float cosh;
	float sinp;
	float cosp;

	get_sin_cos_pair(heading, &sinh, &cosh);
	get_sin_cos_pair(pitch, &sinp, &cosp);
	m->xv.x = cosh;
	m->xv.y = 0.0f;
	m->xv.z = -sinh;
	m->xv.w = 0.0f;
	m->yv.x = -(sinh * sinp);
	m->yv.y = cosp;
	m->yv.z = -(cosh * sinp);
	m->yv.w = 0.0f;
	m->zv.x = cosp * sinh;
	m->zv.y = sinp;
	m->zv.z = cosp * cosh;
	m->zv.w = 0.0f;
	m->position.x = 0.0f;
	m->position.y = 0.0f;
	m->position.z = 0.0f;
	m->position.w = 1.0f;
}

// FUNCTION: 0x42a0f0
void get_3d_transformation_heading_matrix(VIEWPOINT *m, float heading)
{
	float sinh;
	float cosh;

	get_sin_cos_pair(heading, &sinh, &cosh);
	m->xv.x = cosh;
	m->xv.y = 0.0f;
	m->xv.z = -sinh;
	m->xv.w = 0.0f;
	m->yv.x = 0.0f;
	m->yv.y = 1.0f;
	m->yv.z = 0.0f;
	m->yv.w = 0.0f;
	m->zv.x = sinh;
	m->zv.y = 0.0f;
	m->zv.z = cosh;
	m->zv.w = 0.0f;
	m->position.x = 0.0f;
	m->position.y = 0.0f;
	m->position.z = 0.0f;
	m->position.w = 1.0f;
}

// FUNCTION: 0x42a180
void get_3d_transformation_pitch_matrix(VIEWPOINT *m, float pitch)
{
	float sinp;
	float cosp;

	get_sin_cos_pair(pitch, &sinp, &cosp);
	m->xv.x = 1.0f;
	m->xv.y = 0.0f;
	m->xv.z = 0.0f;
	m->xv.w = 0.0f;
	m->yv.x = 0.0f;
	m->yv.y = cosp;
	m->yv.z = -sinp;
	m->yv.w = 0.0f;
	m->zv.x = 0.0f;
	m->zv.y = sinp;
	m->zv.z = cosp;
	m->zv.w = 0.0f;
	m->position.x = 0.0f;
	m->position.y = 0.0f;
	m->position.z = 0.0f;
	m->position.w = 1.0f;
}

// FUNCTION: 0x42a210
void get_3d_transformation_roll_matrix(VIEWPOINT *m, float roll)
{
	float sinr;
	float cosr;

	get_sin_cos_pair(roll, &sinr, &cosr);
	m->xv.x = cosr;
	m->xv.y = -sinr;
	m->xv.z = 0.0f;
	m->xv.w = 0.0f;
	m->yv.x = sinr;
	m->yv.y = cosr;
	m->yv.z = 0.0f;
	m->yv.w = 0.0f;
	m->zv.x = 0.0f;
	m->zv.y = 0.0f;
	m->zv.z = 1.0f;
	m->zv.w = 0.0f;
	m->position.x = 0.0f;
	m->position.y = 0.0f;
	m->position.z = 0.0f;
	m->position.w = 1.0f;
}

// FUNCTION: 0x42a2a0
void get_4d_transformation_matrix(VIEWPOINT *m, float heading, float pitch, float roll, float x, float y, float z)
{
	float sinh;
	float cosh;
	float sinp;
	float cosp;
	float sinr;
	float cosr;
	float sinrsinh;
	float sinrcosh;
	float cosrsinh;
	float cosrcosh;

	if (heading == 0.0f)
	{
		sinh = 0.0f;
		cosh = 1.0f;
	}
	else
		get_sin_cos_pair(heading, &sinh, &cosh);
	if (pitch == 0.0f)
	{
		sinp = 0.0f;
		cosp = 1.0f;
	}
	else
		get_sin_cos_pair(pitch, &sinp, &cosp);
	if (roll == 0.0f)
	{
		sinr = 0.0f;
		cosr = 1.0f;
	}
	else
		get_sin_cos_pair(roll, &sinr, &cosr);
	sinrsinh = sinr * sinh;
	sinrcosh = sinr * cosh;
	cosrcosh = cosr * cosh;
	cosrsinh = cosr * sinh;
	m->xv.x = sinrsinh * sinp + cosrcosh;
	m->xv.y = -sinr * cosp;
	m->xv.z = sinrcosh * sinp - cosrsinh;
	m->xv.w = 0.0f;
	m->yv.x = sinrcosh - cosrsinh * sinp;
	m->yv.y = cosr * cosp;
	m->yv.z = -sinrsinh - cosrcosh * sinp;
	m->yv.w = 0.0f;
	m->zv.x = cosp * sinh;
	m->zv.y = sinp;
	m->zv.z = cosp * cosh;
	m->zv.w = 0.0f;
	m->position.x = x;
	m->position.y = y;
	m->position.z = z;
	m->position.w = 1.0f;
}

// FUNCTION: 0x42a3f0
void get_4d_projection_matrix(VIEWPOINT *m, float near_plane, float far_plane, float fov_width, float fov_height)
{
	float h;
	float w;
	float Q;

	w = 1.0f / (float)tan(fov_width * 0.5f);
	h = 1.0f / (float)tan(fov_height * 0.5f);
	Q = far_plane / (far_plane - near_plane);
	set_zero_matrix(m);
	m->xv.x = w;
	m->yv.y = h;
	m->zv.z = Q;
	m->zv.w = 1.0f;
	m->position.z = -Q * near_plane;
}

// FUNCTION: 0x42a470
void get_4d_fov_projection_matrix(VIEWPOINT *m, float fov_width, float fov_height)
{
	float h;
	float w;

	w = 1.0f / (float)tan(fov_width * 0.5f);
	h = 1.0f / (float)tan(fov_height * 0.5f);
	set_zero_matrix(m);
	m->xv.x = w;
	m->yv.y = h;
	m->position.z = 1.0f;
	m->zv.w = 1.0f;
}

// FUNCTION: 0x42a4d0
void get_4d_viewport_matrix(VIEWPOINT *m, float width, float height, float zmin, float zmax, float near_plane, float far_plane)
{
	set_zero_matrix(m);
	m->xv.x = width * 0.5f;
	m->yv.y = -height * 0.5f;
	m->zv.z = (far_plane * near_plane * (zmax - zmin)) / (far_plane - near_plane);
	m->position.x = (4096.0f - width) * 0.5f + width * 0.5f;
	m->position.y = (4096.0f - height) * 0.5f + height * 0.5f;
	m->position.z = (zmin * far_plane - zmax * near_plane) / (far_plane - near_plane);
	m->position.w = 1.0f;
}

// FUNCTION: 0x42a580
void multiply_3d_matrix_matrix(VIEWPOINT *result, VIEWPOINT *a, VIEWPOINT *b)
{
	multiply_3d_matrix_vector(&result->xv, b, &a->xv);
	multiply_3d_matrix_vector(&result->yv, b, &a->yv);
	multiply_3d_matrix_vector(&result->zv, b, &a->zv);
}

// FUNCTION: 0x42a5b0
void multiply_3d_matrix_transpose_matrix(VIEWPOINT *result, VIEWPOINT *a, VIEWPOINT *b)
{
	VIEWPOINT transpose;

	get_4d_transpose_matrix(&transpose, b);
	multiply_3d_matrix_vector(&result->xv, &transpose, &a->xv);
	multiply_3d_matrix_vector(&result->yv, &transpose, &a->yv);
	multiply_3d_matrix_vector(&result->zv, &transpose, &a->zv);
}

// FUNCTION: 0x42a600
void orthonormalize_3d_matrix(VIEWPOINT *attitude)
{
	VECTOR xv;
	VECTOR yv;

	vector_xyz_safe_normalise_function(&attitude->zv, &attitude->zv);
	vector_xyz_cross_product_function(&yv, &attitude->zv, &attitude->xv);
	vector_xyz_safe_normalise_function(&yv, &yv);
	yv.w = 0.0f;
	vector_xyz_cross_product_function(&xv, &yv, &attitude->zv);
	vector_xyz_safe_normalise_function(&xv, &xv);
	xv.w = 0.0f;
	attitude->xv.x = xv.x;
	attitude->xv.y = xv.y;
	attitude->xv.z = xv.z;
	attitude->xv.w = xv.w;
	attitude->yv.x = yv.x;
	attitude->yv.y = yv.y;
	attitude->yv.z = yv.z;
	attitude->yv.w = yv.w;
}

// FUNCTION: 0x42a690
void get_3d_transformation_matrix_from_face_normal_and_heading_function(VIEWPOINT *result, VECTOR *normal, float heading)
{
	float x;
	float y;
	float z;
	float sine;
	float cosine;

	x = normal->x;
	y = normal->y;
	z = normal->z;
	if ((float)fabs(y) > 0.0001f)
	{
		result->yv.x = x;
		result->yv.y = y;
		result->yv.z = z;
		result->yv.w = 0.0f;
		get_sin_cos_pair(heading, &sine, &cosine);
		result->zv.x = sine;
		result->zv.y = -(x * sine + z * cosine) / y;
		result->zv.z = cosine;
		result->zv.w = 0.0f;
		vector_xyz_normalise_function(&result->zv, &result->zv);
		vector_xyz_cross_product_function(&result->xv, &result->yv, &result->zv);
	}
	else
		set_3d_identity_matrix(result);
}

// FUNCTION: 0x42a740
void convert_quaternion_to_matrix(VIEWPOINT *result, VECTOR *q)
{
	float wx;
	float wy;
	float wz;
	float xx;
	float yy;
	float yz;
	float xy;
	float xz;
	float zz;
	float x2;
	float y2;
	float z2;
	float x = q->x;
	float y = q->y;
	float z = q->z;
	float w = q->w;

	x2 = x + x;
	y2 = y + y;
	z2 = z + z;
	xx = x * x2;
	xy = x * y2;
	xz = x * z2;
	yy = y * y2;
	yz = y * z2;
	zz = z * z2;
	wx = w * x2;
	wy = w * y2;
	wz = w * z2;
	result->xv.x = 1.0f - (yy + zz);
	result->xv.y = xy - wz;
	result->xv.z = xz + wy;
	result->xv.w = 0.0f;
	result->yv.x = xy + wz;
	result->yv.y = 1.0f - (xx + zz);
	result->yv.z = yz - wx;
	result->yv.w = 0.0f;
	result->zv.x = xz - wy;
	result->zv.y = yz + wx;
	result->zv.z = 1.0f - (xx + yy);
	result->zv.w = 0.0f;
	vector_xyz_normalise_function(&result->xv, &result->xv);
	vector_xyz_normalise_function(&result->yv, &result->yv);
	vector_xyz_normalise_function(&result->zv, &result->zv);
}

// FUNCTION: 0x42a890
void convert_matrix_to_quaternion(VECTOR *result, VIEWPOINT *mat)
{
	float tr;
	float q[4];
	float m[3][3];
	int i;
	int j;
	int k;
	float s;
	int nxt[3] = {1, 2, 0};

	tr = mat->xv.x + mat->yv.y + mat->zv.z;
	if (!(tr > 0.0f))
	{
		m[0][0] = mat->xv.x;
		m[0][1] = mat->xv.y;
		m[0][2] = mat->xv.z;
		m[1][0] = mat->yv.x;
		m[1][1] = mat->yv.y;
		m[1][2] = mat->yv.z;
		m[2][0] = mat->zv.x;
		m[2][1] = mat->zv.y;
		m[2][2] = mat->zv.z;
		i = 0;
		if (m[1][1] > m[0][0])
			i = 1;
		if (m[2][2] > m[i][i])
			i = 2;
		j = nxt[i];
		k = nxt[j];
		s = (float)sqrt(m[i][i] - (m[j][j] + m[k][k]) + 1.0f);
		q[i] = s * 0.5f;
		if (s != 0.0f)
			s = 0.5f / s;
		q[3] = (m[k][j] - m[j][k]) * s;
		q[j] = (m[j][i] + m[i][j]) * s;
		q[k] = (m[k][i] + m[i][k]) * s;
		result->x = q[0];
		result->y = q[1];
		result->z = q[2];
		result->w = q[3];
	}
	else
	{
		s = (float)sqrt(tr + 1.0f);
		q[3] = s * 0.5f;
		s = 0.5f / s;
		q[0] = mat->zv.y - mat->yv.z;
		q[1] = mat->xv.z - mat->zv.x;
		q[2] = mat->yv.x - mat->xv.y;
		result->x = q[0];
		result->y = q[1];
		result->z = q[2];
		result->w = 0.0f;
		result->x *= s;
		result->y *= s;
		result->z *= s;
		result->w = q[3];
	}
}
