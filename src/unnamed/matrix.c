/* Object 85 (original file name unknown, \\modules5\\maths): matrices. Names, parameters and most locals are FR2's, the packed
   rotations' names are ours. A matrix is a VIEWPOINT here: three axes and the position, one VECTOR a row. */

#include <math.h>
#include <vector.h>
#include <matrix.h>

#define PI 3.14159265359

// FUNCTION: 0x42c1a0
void set_zero_matrix(VIEWPOINT *m)
{
	m->xv.x = 0.0f;
	m->xv.y = 0.0f;
	m->xv.z = 0.0f;
	m->xv.w = 0.0f;
	m->yv.x = 0.0f;
	m->yv.y = 0.0f;
	m->yv.z = 0.0f;
	m->yv.w = 0.0f;
	m->zv.x = 0.0f;
	m->zv.y = 0.0f;
	m->zv.z = 0.0f;
	m->zv.w = 0.0f;
	m->position.x = 0.0f;
	m->position.y = 0.0f;
	m->position.z = 0.0f;
	m->position.w = 0.0f;
}

// FUNCTION: 0x42c210
void copy_matrix(VIEWPOINT *d, VIEWPOINT *s)
{
	d->xv.x = s->xv.x;
	d->xv.y = s->xv.y;
	d->xv.z = s->xv.z;
	d->xv.w = s->xv.w;
	d->yv.x = s->yv.x;
	d->yv.y = s->yv.y;
	d->yv.z = s->yv.z;
	d->yv.w = s->yv.w;
	d->zv.x = s->zv.x;
	d->zv.y = s->zv.y;
	d->zv.z = s->zv.z;
	d->zv.w = s->zv.w;
	d->position.x = s->position.x;
	d->position.y = s->position.y;
	d->position.z = s->position.z;
	d->position.w = s->position.w;
}

// FUNCTION: 0x42c280
void set_3d_identity_matrix(VIEWPOINT *m)
{
	m->xv.x = 1.0f;
	m->xv.y = 0.0f;
	m->xv.z = 0.0f;
	m->yv.x = 0.0f;
	m->yv.y = 1.0f;
	m->yv.z = 0.0f;
	m->zv.x = 0.0f;
	m->zv.y = 0.0f;
	m->zv.z = 1.0f;
}

// FUNCTION: 0x42c2c0
void set_4d_identity_matrix(VIEWPOINT *m)
{
	m->xv.x = 1.0f;
	m->xv.y = 0.0f;
	m->xv.z = 0.0f;
	m->xv.w = 0.0f;
	m->yv.x = 0.0f;
	m->yv.y = 1.0f;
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

// FUNCTION: 0x42c330
void get_4d_transpose_matrix(VIEWPOINT *result, VIEWPOINT *source)
{
	result->xv.x = source->xv.x;
	result->yv.x = source->xv.y;
	result->zv.x = source->xv.z;
	result->position.x = source->xv.w;
	result->xv.y = source->yv.x;
	result->yv.y = source->yv.y;
	result->zv.y = source->yv.z;
	result->position.y = source->yv.w;
	result->xv.z = source->zv.x;
	result->yv.z = source->zv.y;
	result->zv.z = source->zv.z;
	result->position.z = source->zv.w;
	result->xv.w = source->position.x;
	result->yv.w = source->position.y;
	result->zv.w = source->position.z;
	result->position.w = source->position.w;
}

// FUNCTION: 0x42c3a0
void multiply_3d_matrix_vector(VECTOR *result, VIEWPOINT *m, VECTOR *v)
{
	float t[3];

	t[0] = v->x * m->xv.x;
	t[0] += v->y * m->yv.x;
	t[0] += v->z * m->zv.x;
	t[1] = v->x * m->xv.y;
	t[1] += v->y * m->yv.y;
	t[1] += v->z * m->zv.y;
	t[2] = v->x * m->xv.z;
	t[2] += v->y * m->yv.z;
	t[2] += v->z * m->zv.z;
	result->x = t[0];
	result->y = t[1];
	result->z = t[2];
}

// FUNCTION: 0x42c440
void multiply_4d_matrix_vector(VECTOR *result, VIEWPOINT *m, VECTOR *v)
{
	float x = v->x;
	float y = v->y;
	float z = v->z;
	float w = v->w;
	float sum = x * m->xv.x;

	sum += y * m->yv.x;
	sum += z * m->zv.x;
	sum += w * m->position.x;
	result->x = sum;
	sum = x * m->xv.y;
	sum += y * m->yv.y;
	sum += z * m->zv.y;
	sum += w * m->position.y;
	result->y = sum;
	sum = x * m->xv.z;
	sum += y * m->yv.z;
	sum += z * m->zv.z;
	sum += w * m->position.z;
	result->z = sum;
	sum = x * m->xv.w;
	sum += y * m->yv.w;
	sum += z * m->zv.w;
	sum += w * m->position.w;
	result->w = sum;
}

// FUNCTION: 0x42c560
void multiply_3d_transpose_matrix_vector(VECTOR *result, VIEWPOINT *m, VECTOR *v)
{
	float t[3];

	t[0] = v->x * m->xv.x;
	t[0] += v->y * m->xv.y;
	t[0] += v->z * m->xv.z;
	t[1] = v->x * m->yv.x;
	t[1] += v->y * m->yv.y;
	t[1] += v->z * m->yv.z;
	t[2] = v->x * m->zv.x;
	t[2] += v->y * m->zv.y;
	t[2] += v->z * m->zv.z;
	result->x = t[0];
	result->y = t[1];
	result->z = t[2];
}

// FUNCTION: 0x42c600
void multiply_4d_transpose_matrix_vector(VECTOR *result, VIEWPOINT *m, VECTOR *v)
{
	float t[4];

	t[0] = v->x * m->xv.x;
	t[0] += v->y * m->xv.y;
	t[0] += v->z * m->xv.z;
	t[0] += v->w * m->xv.w;
	t[1] = v->x * m->yv.x;
	t[1] += v->y * m->yv.y;
	t[1] += v->z * m->yv.z;
	t[1] += v->w * m->yv.w;
	t[2] = v->x * m->zv.x;
	t[2] += v->y * m->zv.y;
	t[2] += v->z * m->zv.z;
	t[2] += v->w * m->zv.w;
	t[3] = v->x * m->position.x;
	t[3] += v->y * m->position.y;
	t[3] += v->z * m->position.z;
	t[3] += v->w * m->position.w;
	result->x = t[0];
	result->y = t[1];
	result->z = t[2];
	result->w = t[3];
}

// FUNCTION: 0x42c710
void multiply_4d_matrix_matrix(VIEWPOINT *result, VIEWPOINT *a, VIEWPOINT *b)
{
	multiply_4d_matrix_vector(&result->xv, b, &a->xv);
	multiply_4d_matrix_vector(&result->yv, b, &a->yv);
	multiply_4d_matrix_vector(&result->zv, b, &a->zv);
	multiply_4d_matrix_vector(&result->position, b, &a->position);
}

// FUNCTION: 0x42c750
void multiply_4d_matrix_transpose_matrix(VIEWPOINT *result, VIEWPOINT *source1, VIEWPOINT *source2)
{
	VIEWPOINT transpose;

	get_4d_transpose_matrix(&transpose, source2);
	multiply_4d_matrix_vector(&result->xv, &transpose, &source1->xv);
	multiply_4d_matrix_vector(&result->yv, &transpose, &source1->yv);
	multiply_4d_matrix_vector(&result->zv, &transpose, &source1->zv);
	multiply_4d_matrix_vector(&result->position, &transpose, &source1->position);
}

// FUNCTION: 0x42c7b0
void get_3d_inverse_matrix(VIEWPOINT *result, VIEWPOINT *m)
{
	VIEWPOINT temp;
	float determinant;

	set_zero_matrix(&temp);
	temp.xv.x = m->yv.y * m->zv.z - m->yv.z * m->zv.y;
	temp.yv.x = m->xv.y * m->zv.z - m->xv.z * m->zv.y;
	temp.zv.x = m->xv.y * m->yv.z - m->xv.z * m->yv.y;
	temp.xv.y = m->yv.x * m->zv.z - m->yv.z * m->zv.x;
	temp.yv.y = m->xv.x * m->zv.z - m->xv.z * m->zv.x;
	temp.zv.y = m->xv.x * m->yv.z - m->xv.z * m->yv.x;
	temp.xv.z = m->yv.x * m->zv.y - m->yv.y * m->zv.x;
	temp.yv.z = m->xv.x * m->zv.y - m->xv.y * m->zv.x;
	temp.zv.z = m->xv.x * m->yv.y - m->xv.y * m->yv.x;
	determinant = m->xv.x * temp.xv.x - m->yv.x * temp.yv.x + m->zv.x * temp.zv.x;
	result->xv.x = temp.xv.x / determinant;
	result->xv.y = -temp.yv.x / determinant;
	result->xv.z = temp.zv.x / determinant;
	result->yv.x = -temp.xv.y / determinant;
	result->yv.y = temp.yv.y / determinant;
	result->yv.z = -temp.zv.y / determinant;
	result->zv.x = temp.xv.z / determinant;
	result->zv.y = -temp.yv.z / determinant;
	result->zv.z = temp.zv.z / determinant;
}

// FUNCTION: 0x42c8d0
void get_3d_matrix_from_unit_vector(VIEWPOINT *result, VECTOR *v)
{
	float heading;
	float pitch;
	float x = v->x;
	float y = v->y;
	float z = v->z;

	heading = (float)atan2(x, z);
	pitch = (float)asin(y);
	get_3d_transformation_matrix(result, heading, pitch, 0.0f);
}

// FUNCTION: 0x42c920
void get_4d_matrix_from_unit_vector(VIEWPOINT *result, VECTOR *v)
{
	float heading;
	float pitch;
	float x = v->x;
	float y = v->y;
	float z = v->z;
	float position_x = result->position.x;
	float position_y = result->position.y;
	float position_z = result->position.z;

	heading = (float)atan2(x, z);
	pitch = (float)asin(y);
	get_4d_transformation_matrix(result, heading, pitch, 0.0f, position_x, position_y, position_z);
}

// FUNCTION: 0x42c990
void get_3d_matrix_from_unit_vector_and_roll(VIEWPOINT *result, VECTOR *v, float roll)
{
	float heading;
	float pitch;
	float x = v->x;
	float y = v->y;
	float z = v->z;

	heading = (float)atan2(x, z);
	pitch = (float)asin(y);
	get_3d_transformation_matrix(result, heading, pitch, roll);
}

// FUNCTION: 0x42c9e0
void get_4d_matrix_from_unit_vector_and_roll(VIEWPOINT *result, VECTOR *v, float roll)
{
	float heading;
	float pitch;
	float x = v->x;
	float y = v->y;
	float z = v->z;

	heading = (float)atan2(x, z);
	pitch = (float)asin(y);
	get_4d_transformation_matrix(result, heading, pitch, roll, 0.0f, 0.0f, 0.0f);
}

// FUNCTION: 0x42ca40
void get_3d_skew_matrix(VIEWPOINT *skew, VECTOR *v)
{
	float x = v->x;
	float y = v->y;
	float z = v->z;

	skew->xv.x = 0.0f;
	skew->xv.y = -z;
	skew->xv.z = y;
	skew->xv.w = 0.0f;
	skew->yv.x = z;
	skew->yv.y = 0.0f;
	skew->yv.z = -x;
	skew->yv.w = 0.0f;
	skew->zv.x = -y;
	skew->zv.y = x;
	skew->zv.z = 0.0f;
	skew->zv.w = 0.0f;
	skew->position.x = 0.0f;
	skew->position.y = 0.0f;
	skew->position.z = 0.0f;
	skew->position.w = 1.0f;
}

// FUNCTION: 0x42cad0
void get_4d_arbitrary_rotation_matrix(VIEWPOINT *m, VECTOR *v, float angle)
{
	float x;
	float y;
	float z;
	float cosine;
	float sine;
	float n1_sin;
	float n2_sin;
	float n3_sin;
	float n1_n1;
	float n1_n2;
	float n1_n3;
	float n2_n3;
	float n2_n2;
	float n3_n3;
	float n1_n2_cos;
	float n1_n3_cos;
	float n2_n3_cos;
	float one_minus_n1_n1_cos;
	float one_minus_n2_n2_cos;
	float one_minus_n3_n3_cos;

	get_sin_cos_pair(angle, &sine, &cosine);
	x = v->x;
	y = v->y;
	z = v->z;
	n1_sin = x * sine;
	n2_sin = y * sine;
	n3_sin = z * sine;
	n1_n1 = x * x;
	n1_n2 = x * y;
	n1_n3 = x * z;
	n2_n3 = y * z;
	n2_n2 = y * y;
	n3_n3 = z * z;
	n1_n2_cos = n1_n2 * cosine;
	n1_n3_cos = n1_n3 * cosine;
	n2_n3_cos = n2_n3 * cosine;
	one_minus_n1_n1_cos = (1.0f - n1_n1) * cosine;
	one_minus_n2_n2_cos = (1.0f - n2_n2) * cosine;
	one_minus_n3_n3_cos = (1.0f - n3_n3) * cosine;
	m->xv.x = n1_n1 + one_minus_n1_n1_cos;
	m->xv.y = n1_n2 - n1_n2_cos - n3_sin;
	m->xv.z = n1_n3 - n1_n3_cos + n2_sin;
	m->xv.w = 0.0f;
	m->yv.x = n1_n2 - n1_n2_cos + n3_sin;
	m->yv.y = n2_n2 + one_minus_n2_n2_cos;
	m->yv.z = n2_n3 - n2_n3_cos - n1_sin;
	m->yv.w = 0.0f;
	m->zv.x = n1_n3 - n1_n3_cos - n2_sin;
	m->zv.y = n2_n3 - n2_n3_cos + n1_sin;
	m->zv.z = n3_n3 + one_minus_n3_n3_cos;
	m->zv.w = 0.0f;
	m->position.x = 0.0f;
	m->position.y = 0.0f;
	m->position.z = 0.0f;
	m->position.w = 1.0f;
}

// FUNCTION: 0x42cc60
unsigned int pack_matrix_rotation(VIEWPOINT *m)
{
	float pitch;
	float roll;
	float heading_angle = atan2(m->zv.x, m->zv.z);
	float pitch_angle = asin(m->zv.y);
	float roll_angle = atan2(-m->xv.y, m->yv.y);
	unsigned int packed_heading;
	unsigned int packed_pitch;
	unsigned int packed_roll;
	float heading = heading_angle - -PI;

	heading /= 2.0 * PI;
	pitch = pitch_angle - (-PI / 2.0);
	pitch /= PI;
	roll = roll_angle - -PI;
	roll /= 2.0 * PI;
	heading *= 2047.0f;
	pitch *= 1023.0f;
	roll *= 2047.0f;
	packed_heading = (unsigned int)heading;
	packed_pitch = (unsigned int)pitch;
	packed_roll = (unsigned int)roll;
	packed_heading &= 0x7ff;
	packed_pitch &= 0x3ff;
	packed_roll &= 0x7ff;
	packed_heading <<= 21;
	packed_pitch <<= 11;
	return packed_heading | packed_pitch | packed_roll;
}

// FUNCTION: 0x42cd40
void unpack_matrix_rotation(VIEWPOINT *m, unsigned int packed)
{
	float heading;
	float pitch;
	float roll;
	unsigned int packed_heading = packed >> 21;
	unsigned int packed_pitch = packed >> 11;
	unsigned int packed_roll = packed;

	packed_heading &= 0x7ff;
	packed_pitch &= 0x3ff;
	packed_roll &= 0x7ff;
	heading = packed_heading;
	pitch = packed_pitch;
	roll = packed_roll;
	heading /= 2047.0f;
	roll /= 2047.0f;
	pitch /= 1023.0f;
	heading *= 2.0 * PI;
	heading += -PI;
	pitch *= PI;
	pitch += -PI / 2.0;
	roll *= 2.0 * PI;
	roll += -PI;
	get_4d_transformation_matrix(m, heading, pitch, roll, 0.0f, 0.0f, 0.0f);
}
