/* Object 113 of docs/file-map.md: cameras of 3D objects and their keyframe animations. The curves are Maya's own animation
   curve code (the animEngine example of its developer kit), which gave most of the function names; FR2 and TIR have them too. */
#include <math.h>
#include <debug.h>
#include <matrix.h>
#include <3dcamera.h>

#define PI 3.1415927f
#define ONE_THIRD 0.33333333f
#define TWO_THIRDS 0.66666667f
#define FOUR_THIRDS (4.0 / 3.0)
#define TOLERANCE 0.000001f
#define MAXIMUM_TANGENT 5729577.9f

typedef struct
{
	float *p;
	int deg;
} AG_POLYNOMIAL;

extern void get_3d_transformation_heading_matrix(VIEWPOINT *m, float angle);
extern void get_4d_matrix_from_rotation_order(VIEWPOINT *m, int rotation_order, float heading, float pitch, float roll, float x, float y, float z);

/* keeps the two inner points of a curve inside the ellipse where time can't run backwards */
// FUNCTION: 0x437260
void constrain_inside_bounds(float *x1, float *x2)
{
	float b;
	float c;
	float discr;
	float root;

	if (*x1 < FOUR_THIRDS)
	{
		b = *x1 - 2.0f;
		c = *x1 - 1.0f;
		discr = sqrt(b * b - 4.0f * c * c);
		root = (-b + discr) * 0.5f;
		if (*x2 > root)
			*x2 = root;
		else
		{
			root = (-b - discr) * 0.5f;
			if (*x2 < root)
				*x2 = root;
		}
	}
	else
	{
		*x1 = 4.0f / 3.0f;
		*x2 = 1.0f / 3.0f;
	}
}

// FUNCTION: 0x437310
void check_monotonic(float *x1, float *x2)
{
	*x2 = 1.0f - *x2;
	if (*x1 < 0.0f)
		*x1 = 0.0f;
	if (*x2 < 0.0f)
		*x2 = 0.0f;
	if (*x1 > 1.0f || *x2 > 1.0f)
	{
		float d = *x1 * (*x1 - 2.0f + *x2) + *x2 * (*x2 - 2.0f) + 1.0f;

		if (d > 0.0f)
			constrain_inside_bounds(x1, x2);
	}
	*x2 = 1.0f - *x2;
}

// FUNCTION: 0x437390
void bezier_to_power(float a1, float b1, float c1, float d1, float *a2, float *b2, float *c2, float *d2)
{
	float a = b1 - a1;
	float b = c1 - b1;
	float c = d1 - c1;
	float d = b - a;

	*a2 = c - b - d;
	*b2 = d + d + d;
	*c2 = a + a + a;
	*d2 = a1;
}

/* the value of a polynomial */
// FUNCTION: 0x437400
float ag_horner1(float *P, int deg, float s)
{
	float h = P[deg];

	while (--deg >= 0)
		h = s * h + P[deg];
	return h;
}

/* finds the root between a and b */
// FUNCTION: 0x437440
float ag_zeroin2(float a, float b, float fa, float fb, float tol, AG_POLYNOMIAL *pars)
{
	int test;
	float c;
	float d;
	float e;
	float fc;
	float del;
	float m;
	float r;
	float p;
	float q;
	float machtol = 0.0001f;
	float s;

label1:
	c = a;
	fc = fa;
	d = b - a;
	e = d;
label2:
	if ((float)fabs(fc) < (float)fabs(fb))
	{
		a = b;
		b = c;
		c = a;
		fa = fb;
		fb = fc;
		fc = fa;
	}
	del = 2.0f * machtol * (float)fabs(b) + 0.5f * tol;
	m = 0.5f * (c - b);
	test = ((float)fabs(m) > del) && (fb != 0.0f);
	if (test)
	{
		if ((float)fabs(e) < del || (float)fabs(fa) <= (float)fabs(fb))
		{
			d = m;
			e = d;
		}
		else
		{
			s = fb / fa;
			if (a == c)
			{
				p = 2.0f * m * s;
				q = 1.0f - s;
			}
			else
			{
				q = fa / fc;
				r = fb / fc;
				p = s * (2.0f * m * q * (q - r) - (b - a) * (r - 1.0f));
				q = (q - 1.0f) * (r - 1.0f) * (s - 1.0f);
			}
			if (p > 0.0f)
				q = -q;
			else
				p = -p;
			s = e;
			e = d;
			if (2.0f * p < 3.0f * m * q - (float)fabs(del * q) && p < (float)fabs(0.5f * s * q))
				d = p / q;
			else
			{
				d = m;
				e = d;
			}
		}
		a = b;
		fa = fb;
		if ((float)fabs(d) > del)
			b += d;
		else if (m > 0.0)
			b += del;
		else
			b -= del;
		fb = ag_horner1(pars->p, pars->deg, b);
		if (fb * (fc / (float)fabs(fc)) > 0.0f)
			goto label1;
		else
			goto label2;
	}
	return b;
}

// FUNCTION: 0x4376c0
float ag_zeroin(float a, float b, float tol, AG_POLYNOMIAL *pars)
{
	float fa = ag_horner1(pars->p, pars->deg, a);
	float fb;

	if ((float)fabs(fa) < 0.0f)
		return a;
	fb = ag_horner1(pars->p, pars->deg, b);
	if ((float)fabs(fb) < 0.0f)
		return b;
	return ag_zeroin2(a, b, fa, fb, tol, pars);
}

/* finds the roots of a polynomial between a and b: -1 if it is zero everywhere, or their number */
// FUNCTION: 0x437750
int poly_zeroes(float *Poly, int deg, float a, int a_closed, float b, int b_closed, float *Roots)
{
	int i;
	int left_ok;
	int nr;
	int ndr;
	int skip;
	float e;
	float f;
	float s;
	float pe;
	float ps;
	float tol;
	float *p;
	float p_x[22];
	float *d;
	float d_x[22];
	float *dr;
	float dr_x[22];
	AG_POLYNOMIAL ply;

	e = 0.0f;
	pe = 0.0f;
	f = 0.0f;
	for (i = 0; i < deg + 1; i++)
		f += (float)fabs(Poly[i]);
	tol = 0.0f;
	if (f <= tol)
		return -1;
	p = p_x;
	d = d_x;
	dr = dr_x;
	for (i = 0; i < deg + 1; i++)
		p[i] = 1.0f / f * Poly[i];
	while ((float)fabs(p[deg]) < tol)
		deg--;
	nr = 0;
	if (deg == 0)
		return nr;
	if (deg == 1)
	{
		int right_ok;

		Roots[0] = -p[0] / p[1];
		left_ok = a_closed ? (a < Roots[0] + tol) : (a < Roots[0] - tol);
		right_ok = b_closed ? (b > Roots[0] - tol) : (b > Roots[0] + tol);
		nr = (left_ok && right_ok) ? 1 : 0;
		if (nr)
		{
			if (a_closed && Roots[0] < a)
				Roots[0] = a;
			else if (b_closed && Roots[0] > b)
				Roots[0] = b;
		}
		return nr;
	}
	else
	{
		ply.p = p;
		ply.deg = deg;
		for (i = 1; i <= deg; i++)
			d[i - 1] = i * p[i];
		ndr = poly_zeroes(d, deg - 1, a, 0, b, 0, dr);
		if (ndr == -1)
			return 0;
		for (i = skip = 0; i <= ndr; i++)
		{
			if (nr > deg)
				return nr;
			if (i == 0)
			{
				s = a;
				ps = ag_horner1(p, deg, s);
				if ((float)fabs(ps) <= tol && a_closed)
					Roots[nr++] = a;
			}
			else
			{
				s = e;
				ps = pe;
			}
			if (i == ndr)
			{
				e = b;
				skip = 0;
			}
			else
				e = dr[i];
			pe = ag_horner1(p, deg, e);
			if (skip)
				skip = 0;
			else
			{
				if (fabs(pe) < tol)
				{
					if (i != ndr || b_closed)
					{
						Roots[nr++] = e;
						skip = 1;
					}
				}
				else if ((ps < 0 && pe > 0) || (ps > 0 && pe < 0))
				{
					Roots[nr++] = ag_zeroin(s, e, 0.0f, &ply);
					if (nr > 1 && Roots[nr - 2] >= Roots[nr - 1] - tol)
					{
						Roots[nr - 2] = (Roots[nr - 2] + Roots[nr - 1]) * 0.5f;
						nr--;
					}
				}
			}
		}
	}
	return nr;
}

// FUNCTION: 0x437ae0
void engine_bezier_create(ANIMATION_CURVE *animCurve, float *x, float *y)
{
	float rangeX = x[3] - x[0];
	float dx1;
	float dx2;
	float nX1;
	float nX2;
	float oldX1;
	float oldX2;

	if (rangeX == 0.0f)
		return;
	dx1 = x[1] - x[0];
	dx2 = x[2] - x[0];
	nX1 = dx1 / rangeX;
	nX2 = dx2 / rangeX;
	if (nX1 == ONE_THIRD && nX2 == TWO_THIRDS)
		animCurve->is_linear = 1;
	else
		animCurve->is_linear = 0;
	oldX1 = nX1;
	oldX2 = nX2;
	if (nX1 < 0.0f)
		nX1 = 0.0f;
	if (nX2 > 1.0f)
		nX2 = 1.0f;
	if (nX1 > 1.0f || nX2 < -1.0f)
		check_monotonic(&nX1, &nX2);
	if (nX1 != oldX1)
	{
		x[1] = x[0] + nX1 * rangeX;
		if (oldX1 != 0.0f)
			y[1] = y[0] + (y[1] - y[0]) * nX1 / oldX1;
	}
	if (nX2 != oldX2)
	{
		x[2] = x[0] + nX2 * rangeX;
		if (oldX2 != 1.0f)
			y[2] = y[3] - (y[3] - y[2]) * (1.0f - nX2) / (1.0f - oldX2);
	}
	animCurve->fX1 = x[0];
	animCurve->fX4 = x[3];
	bezier_to_power(0.0f, nX1, nX2, 1.0f, &animCurve->fCoeff[3], &animCurve->fCoeff[2], &animCurve->fCoeff[1], &animCurve->fCoeff[0]);
	bezier_to_power(y[0], y[1], y[2], y[3], &animCurve->fPolyY[3], &animCurve->fPolyY[2], &animCurve->fPolyY[1], &animCurve->fPolyY[0]);
}

// FUNCTION: 0x437c60
float engine_bezier_evaluate(ANIMATION_CURVE *animCurve, float time)
{
	float t;
	float s;
	float poly[4];
	float roots[5];

	if (animCurve->fX1 == time)
		s = 0.0f;
	else if (animCurve->fX4 == time)
		s = 1.0f;
	else
		s = (time - animCurve->fX1) / (animCurve->fX4 - animCurve->fX1);
	if (animCurve->is_linear)
		t = s;
	else
	{
		int numRoots;

		poly[3] = animCurve->fCoeff[3];
		poly[2] = animCurve->fCoeff[2];
		poly[1] = animCurve->fCoeff[1];
		poly[0] = animCurve->fCoeff[0] - s;
		numRoots = poly_zeroes(poly, 3, 0.0f, 1, 1.0f, 1, roots);
		if (numRoots == 1)
			t = roots[0];
		else
			t = 0.0f;
	}
	return t * (t * (t * animCurve->fPolyY[3] + animCurve->fPolyY[2]) + animCurve->fPolyY[1]) + animCurve->fPolyY[0];
}

// FUNCTION: 0x437d20
void engine_hermite_create(ANIMATION_CURVE *animCurve, float *x, float *y)
{
	float dx;
	float dy;
	float tan_x;
	float m1;
	float m2;
	float length;
	float d1;
	float d2;

	animCurve->fX1 = x[0];
	dx = x[3] - x[0];
	dy = y[3] - y[0];
	m1 = m2 = MAXIMUM_TANGENT;
	tan_x = x[1] - x[0];
	if (tan_x != 0.0f)
		m1 = (y[1] - y[0]) / tan_x;
	tan_x = x[3] - x[2];
	if (tan_x != 0.0f)
		m2 = (y[3] - y[2]) / tan_x;
	if ((float)fabs(dx) < TOLERANCE)
		dx = 1.0f;
	length = 1.0f / (dx * dx);
	d1 = dx * m1;
	d2 = dx * m2;
	animCurve->fCoeff[0] = (d1 + d2 - dy - dy) * length / dx;
	animCurve->fCoeff[1] = (dy + dy + dy - d1 - d1 - d2) * length;
	animCurve->fCoeff[2] = m1;
	animCurve->fCoeff[3] = y[0];
}

// FUNCTION: 0x437e10
float engine_hermite_evaluate(ANIMATION_CURVE *animCurve, float time)
{
	float t = time - animCurve->fX1;

	return t * (t * (t * animCurve->fCoeff[0] + animCurve->fCoeff[1]) + animCurve->fCoeff[2]) + animCurve->fCoeff[3];
}

/* finds the last keyframe at or before a time, starting from the one of the last call */
// FUNCTION: 0x437e40
int get_object_3d_animation_channel_keyframe_index(OBJECT_3D_ANIMATION_CHANNEL *channel, float t)
{
	int index = channel->current_keyframe;
	int count;
	int loop;

	if (channel->keyframes[index].time > t)
		index = 0;
	count = channel->number_of_keyframes;
	for (loop = index; loop < count; loop++)
	{
		if (channel->keyframes[loop + 1].time > t)
		{
			channel->current_keyframe = loop;
			return loop;
		}
	}
	channel->current_keyframe = channel->number_of_keyframes - 1;
	return channel->number_of_keyframes - 1;
}

// FUNCTION: 0x437ed0
float get_object_3d_animation_channel_value(OBJECT_3D_ANIMATION_CHANNEL *channel, float t)
{
	float value;
	int index = get_object_3d_animation_channel_keyframe_index(channel, t);

	if (index == -1)
		value = channel->keyframes[0].value;
	else if (index == channel->number_of_keyframes - 1)
		value = channel->keyframes[index].value;
	else
	{
		OBJECT_3D_ANIMATION_KEYFRAME *keyframe = &channel->keyframes[index];

		if (keyframe->data.curve.is_step)
			value = keyframe->value;
		else
			value = keyframe->data.curve.is_weighted ? engine_bezier_evaluate(&keyframe->data.curve, t) : engine_hermite_evaluate(&keyframe->data.curve, t);
	}
	return value;
}

// FUNCTION: 0x437f60
float get_object_3d_camera_animation_timelength(OBJECT_3D_CAMERA *camera)
{
	return camera->animation_timelength;
}

/* returns the horizontal field of view, in radians */
// FUNCTION: 0x437f80
float get_object_3d_camera_viewpoint(OBJECT_3D_CAMERA *camera, float time, VIEWPOINT *vp)
{
	float x = camera->x;
	float y = camera->y;
	float z = camera->z;
	float heading = camera->heading;
	float pitch = camera->pitch;
	float roll = camera->roll;
	float focal_length = camera->focal_length;
	VIEWPOINT rotation;
	VIEWPOINT relative_mat;

	if (camera->animation)
	{
		OBJECT_3D_ANIMATION *animation = camera->animation;
		int loop;

		for (loop = 0; loop < animation->number_of_channels; loop++)
		{
			OBJECT_3D_ANIMATION_CHANNEL *channel = &animation->channels[loop];
			float value = get_object_3d_animation_channel_value(channel, time);

			switch (channel->type)
			{
				case OBJECT_3D_ANIMATION_CHANNEL_X:
					x = value;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_Y:
					y = value;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_Z:
					z = value;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_HEADING:
					heading = value;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_PITCH:
					pitch = value;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_ROLL:
					roll = value;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_FOCAL_LENGTH:
					focal_length = value;
					break;
				default:
#line 1393 "\modules5\3d\3dcamera.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Unknown channel in object animation: %d", channel->type);
					break;
			}
		}
	}
	get_3d_transformation_heading_matrix(&rotation, PI);
	get_4d_matrix_from_rotation_order(&relative_mat, 0, heading, pitch, roll, x, y, z);
	multiply_4d_matrix_matrix(vp, &rotation, &relative_mat);
	if (focal_length != 0.0f)
	{
		float field_of_view = 2.0f * (float)atan(36.0f / (2.0f * focal_length));

		return field_of_view;
	}
	return 0.0f;
}

/* the same for an object that an animation moves */
// FUNCTION: 0x438120
void get_object_3d_camera_animated_viewpoint(OBJECT_3D_CAMERA *camera, float time, VIEWPOINT *vp)
{
	float x = camera->x;
	float y = camera->y;
	float z = camera->z;
	float heading = camera->heading;
	float pitch = camera->pitch;
	float roll = camera->roll;
	VIEWPOINT rotation;
	VIEWPOINT relative_mat;

	if (camera->animation)
	{
		int loop;
		OBJECT_3D_ANIMATION *animation = camera->animation;

		for (loop = 0; loop < animation->number_of_channels; loop++)
		{
			OBJECT_3D_ANIMATION_CHANNEL *channel = &animation->channels[loop];
			float value = get_object_3d_animation_channel_value(channel, time);

			switch (channel->type)
			{
				case OBJECT_3D_ANIMATION_CHANNEL_X:
					x = value;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_Y:
					y = value;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_Z:
					z = value;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_HEADING:
					heading = value;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_PITCH:
					pitch = value;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_ROLL:
					roll = value;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_FOCAL_LENGTH:
					break;
				default:
#line 1532 "\modules5\3d\3dcamera.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Unknown channel in object animation: %d", channel->type);
					break;
			}
		}
	}
	rotation.xv.x = -1.0f;
	rotation.xv.y = 0.0f;
	rotation.xv.z = 0.0f;
	rotation.xv.w = 0.0f;
	rotation.yv.x = 0.0f;
	rotation.yv.y = 1.0f;
	rotation.yv.z = 0.0f;
	rotation.yv.w = 0.0f;
	rotation.zv.x = 0.0f;
	rotation.zv.y = 0.0f;
	rotation.zv.z = -1.0f;
	rotation.zv.w = 0.0f;
	rotation.position.x = 0.0f;
	rotation.position.y = 0.0f;
	rotation.position.z = 0.0f;
	rotation.position.w = 1.0f;
	get_4d_matrix_from_rotation_order(&relative_mat, 0, heading, pitch, roll, x, y, z);
	multiply_4d_matrix_matrix(vp, &rotation, &relative_mat);
}

// FUNCTION: 0x4382b0
int get_object_3d_camera_zoom_control(OBJECT_3D_CAMERA *camera)
{
	return camera->zoom_control;
}

// FUNCTION: 0x4382c0
int get_object_3d_camera_position_control(OBJECT_3D_CAMERA *camera)
{
	return camera->position_control;
}

// FUNCTION: 0x4382d0
int get_object_3d_camera_orientation_control(OBJECT_3D_CAMERA *camera)
{
	return camera->orientation_control;
}

// FUNCTION: 0x4382e0
float get_object_3d_camera_min_field_of_view_in_radians(OBJECT_3D_CAMERA *camera)
{
	return camera->min_field_of_view;
}

// FUNCTION: 0x4382f0
float get_object_3d_camera_max_field_of_view_in_radians(OBJECT_3D_CAMERA *camera)
{
	return camera->max_field_of_view;
}

// FUNCTION: 0x438300
char *get_object_3d_camera_text(OBJECT_3D_CAMERA *camera)
{
	return camera->text;
}
