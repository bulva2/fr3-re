/* \modules5\3d\3djoint.c: the joints of animated 3d objects: a scene's hierarchy of joints and their keyframe animations give each
   instance its joint matrices. Names are FR2's where it has them. Original range 0x434510-0x435795. */

#include <math.h>
#include <stddef.h>
#include <debug.h>
#include <obj3d.h>
#include <matrix.h>
#include <3dcamera.h>

#define DEGREES_TO_RADIANS 0.01745329252f

#define COPY_VECTOR(dst, src) \
	(dst).x = (src).x; \
	(dst).y = (src).y; \
	(dst).z = (src).z; \
	(dst).w = (src).w;

#define COPY_MATRIX(dst, src) \
	COPY_VECTOR((dst).xv, (src).xv) \
	COPY_VECTOR((dst).yv, (src).yv) \
	COPY_VECTOR((dst).zv, (src).zv) \
	COPY_VECTOR((dst).position, (src).position)

/* in the order of Maya's joint attribute */
enum JOINT_ROTATION_ORDERS
{
	JOINT_ROTATION_ORDER_XYZ,
	JOINT_ROTATION_ORDER_YZX,
	JOINT_ROTATION_ORDER_ZXY,
	JOINT_ROTATION_ORDER_XZY,
	JOINT_ROTATION_ORDER_YXZ,
	JOINT_ROTATION_ORDER_ZYX
};

typedef struct SCENE_3D_JOINT
{
	unsigned int unknown_0_0 : 1;
	unsigned int rotation_order : 4;
	unsigned int unknown_0_5 : 27;
	int index;
	object_3d_id_number id;
	int number_of_children;
	OBJECT_3D_ANIMATION *animation;
	VIEWPOINT bind_pose;
	VECTOR orientation[3];
	float x;
	float y;
	float z;
	float orientation_heading;
	float orientation_pitch;
	float orientation_roll;
	struct SCENE_3D_JOINT *children;
} SCENE_3D_JOINT;

/* known members only */
typedef struct
{
	char unknown_0[0xc];
	short number_of_joints;
	char unknown_e[5];
	unsigned char number_of_root_joints;
	char unknown_14[0x28];
	SCENE_3D_JOINT *joints;
} OBJECT_3D_SCENE;

/* known members only */
typedef struct
{
	void *parent;
	object_3d_id_number scene_id;
	char unknown_8[0x80];
	VIEWPOINT *joint_matrices;
} OBJECT_3D_INSTANCE;

extern OBJECT_3D_SCENE *get_object_3d_scene_ptr(object_3d_id_number id);
extern float get_object_3d_animation_channel_value(OBJECT_3D_ANIMATION_CHANNEL *channel, float t);

void recurse_set_object_3d_instance_joint_information(VIEWPOINT *joint_instance_array, SCENE_3D_JOINT *scene_joint,
	SCENE_3D_JOINT *scene_joint_parent, float t);
void recurse_set_object_3d_instance_relative_joint_information(VIEWPOINT *joint_instance_array, SCENE_3D_JOINT *scene_joint, SCENE_3D_JOINT *scene_joint_parent, float t,
	SCENE_3D_JOINT *relative_joint, SCENE_3D_JOINT *relative_joint_parent, float relative_t);
void get_object_3d_scene_joint_attitude(VIEWPOINT *mat, SCENE_3D_JOINT *joint, float t);
void get_4d_matrix_from_rotation_order(VIEWPOINT *m, int rotation_order, float heading, float pitch, float roll, float x, float y, float z);
void get_4d_inverse_matrix(VIEWPOINT *out, VIEWPOINT *in);
void adjoint_4d_matrix(VIEWPOINT *out, VIEWPOINT *in);
float determinant_4d_matrix(VIEWPOINT *m);
float determinant_3x3(float a1, float a2, float a3, float b1, float b2, float b3, float c1, float c2, float c3);
float determinant_2x2(float a, float b, float c, float d);

/* whether a scene has joints */
// FUNCTION: 0x434510
int get_object_3d_scene_has_joints(object_3d_id_number scene_id)
{
	return get_object_3d_scene_ptr(scene_id)->number_of_joints != 0;
}

/* the length of a scene's joint animation: the time of the last keyframe */
// FUNCTION: 0x434530
float get_object_3d_scene_joint_animation_length(object_3d_id_number scene_id)
{
	float timelength = 0.0f;
	int count;
	int loop;
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);

	if (!scene->number_of_joints)
		return 0;
	for (count = 0; count < scene->number_of_root_joints; count++)
	{
		SCENE_3D_JOINT *joint = &scene->joints[count];

		if (joint->animation)
		{
			OBJECT_3D_ANIMATION *animation = joint->animation;

			for (loop = 0; loop < animation->number_of_channels; loop++)
			{
				OBJECT_3D_ANIMATION_CHANNEL *channel = &animation->channels[loop];
				float time = channel->keyframes[channel->number_of_keyframes - 1].time;

				if (time > timelength)
					timelength = time;
			}
		}
	}
	return timelength;
}

// FUNCTION: 0x4345f0
void set_scene_3d_joint_bind_pose(SCENE_3D_JOINT *joint)
{
	VIEWPOINT mat;
	float y;
	float z;
	float heading;
	float pitch;
	float roll;
	float x;

	x = -joint->bind_pose.position.x;
	y = joint->bind_pose.position.y;
	z = joint->bind_pose.position.z;
	heading = -(float)atan2(joint->bind_pose.zv.x, joint->bind_pose.zv.z);
	pitch = (float)asin(joint->bind_pose.zv.y);
	roll = -(float)atan2(-joint->bind_pose.xv.y, joint->bind_pose.yv.y);
	get_4d_transformation_matrix(&mat, heading, pitch, roll, x, y, z);
	get_4d_inverse_matrix(&joint->bind_pose, &mat);
}

// FUNCTION: 0x434670
void set_object_3d_instance_joint_information(OBJECT_3D_INSTANCE *instance, float t)
{
	int root_joint_index;
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(instance->scene_id);

	if (!scene->number_of_joints)
		return;
	set_4d_identity_matrix(&instance->joint_matrices[0]);
	for (root_joint_index = 0; root_joint_index < scene->number_of_root_joints; root_joint_index++)
	{
		VIEWPOINT mat;
		int child_index;
		VIEWPOINT *joint_instance;
		SCENE_3D_JOINT *scene_joint = &scene->joints[root_joint_index];

		joint_instance = &instance->joint_matrices[scene_joint->index];
		get_object_3d_scene_joint_attitude(joint_instance, scene_joint, t);
		for (child_index = 0; child_index < scene_joint->number_of_children; child_index++)
			recurse_set_object_3d_instance_joint_information(instance->joint_matrices, &scene_joint->children[child_index], scene_joint, t);
		multiply_4d_matrix_matrix(&mat, &scene_joint->bind_pose, joint_instance);
		COPY_MATRIX(*joint_instance, mat)
	}
}

/* the same with the joints of another scene */
// FUNCTION: 0x4347b0
void set_object_3d_instance_joint_information_from_scene(OBJECT_3D_INSTANCE *instance, object_3d_id_number scene_id, float t)
{
	int root_joint_index;
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);

	if (!scene->number_of_joints)
		return;
	set_4d_identity_matrix(&instance->joint_matrices[0]);
	for (root_joint_index = 0; root_joint_index < scene->number_of_root_joints; root_joint_index++)
	{
		SCENE_3D_JOINT *scene_joint = &scene->joints[root_joint_index];
		VIEWPOINT *joint_instance = &instance->joint_matrices[scene_joint->index];
		VIEWPOINT mat;
		int child_index;

		get_object_3d_scene_joint_attitude(joint_instance, scene_joint, t);
		for (child_index = 0; child_index < scene_joint->number_of_children; child_index++)
			recurse_set_object_3d_instance_joint_information(instance->joint_matrices, &scene_joint->children[child_index], scene_joint, t);
		multiply_4d_matrix_matrix(&mat, &scene_joint->bind_pose, joint_instance);
		COPY_MATRIX(*joint_instance, mat)
	}
}

/* one scene's animation with the movement of a second one (relative to its start) on top */
// FUNCTION: 0x4348f0
void set_object_3d_instance_relative_joint_information(OBJECT_3D_INSTANCE *instance, object_3d_id_number scene_id, float t, object_3d_id_number relative_scene_id,
	float relative_t)
{
	int root_joint_index;
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);
	OBJECT_3D_SCENE *relative_scene = get_object_3d_scene_ptr(relative_scene_id);

	if (!scene->number_of_joints)
		return;
	set_4d_identity_matrix(&instance->joint_matrices[0]);
	for (root_joint_index = 0; root_joint_index < scene->number_of_root_joints; root_joint_index++)
	{
		SCENE_3D_JOINT *scene_joint = &scene->joints[root_joint_index];
		SCENE_3D_JOINT *relative_joint = &relative_scene->joints[root_joint_index];
		VIEWPOINT *joint_instance = &instance->joint_matrices[scene_joint->index];
		VIEWPOINT mat;
		VIEWPOINT joint_mat;
		VIEWPOINT difference_mat;
		VIEWPOINT start_mat;
		VIEWPOINT inverse_mat;
		VIEWPOINT relative_mat;
		int child_index;

		get_object_3d_scene_joint_attitude(&joint_mat, scene_joint, t);
		get_object_3d_scene_joint_attitude(&start_mat, relative_joint, 0.0f);
		get_object_3d_scene_joint_attitude(&relative_mat, relative_joint, relative_t);
		get_4d_inverse_matrix(&inverse_mat, &start_mat);
		multiply_4d_matrix_matrix(&difference_mat, &inverse_mat, &relative_mat);
		multiply_4d_matrix_matrix(joint_instance, &joint_mat, &difference_mat);
		for (child_index = 0; child_index < scene_joint->number_of_children; child_index++)
			recurse_set_object_3d_instance_relative_joint_information(instance->joint_matrices, &scene_joint->children[child_index], scene_joint, t,
				&relative_joint->children[child_index], relative_joint, relative_t);
		multiply_4d_matrix_matrix(&mat, &scene_joint->bind_pose, joint_instance);
		COPY_MATRIX(*joint_instance, mat)
	}
}

// FUNCTION: 0x434ac0
void recurse_set_object_3d_instance_joint_information(VIEWPOINT *joint_instance_array, SCENE_3D_JOINT *scene_joint,
	SCENE_3D_JOINT *scene_joint_parent, float t)
{
	VIEWPOINT mat;
	int child_index;
	VIEWPOINT *joint_instance = &joint_instance_array[scene_joint->index];
	VIEWPOINT *parent_joint_instance = &joint_instance_array[scene_joint_parent->index];

	get_object_3d_scene_joint_attitude(&mat, scene_joint, t);
	multiply_4d_matrix_matrix(joint_instance, &mat, parent_joint_instance);
	for (child_index = 0; child_index < scene_joint->number_of_children; child_index++)
		recurse_set_object_3d_instance_joint_information(joint_instance_array, &scene_joint->children[child_index], scene_joint, t);
	multiply_4d_matrix_matrix(&mat, &scene_joint->bind_pose, joint_instance);
	COPY_MATRIX(*joint_instance, mat)
}

// FUNCTION: 0x434bb0
void recurse_set_object_3d_instance_relative_joint_information(VIEWPOINT *joint_instance_array, SCENE_3D_JOINT *scene_joint, SCENE_3D_JOINT *scene_joint_parent, float t,
	SCENE_3D_JOINT *relative_joint, SCENE_3D_JOINT *relative_joint_parent, float relative_t)
{
	VIEWPOINT mat;
	VIEWPOINT joint_mat;
	VIEWPOINT difference_mat;
	VIEWPOINT start_mat;
	VIEWPOINT inverse_mat;
	VIEWPOINT relative_mat;
	int child_index;
	VIEWPOINT *joint_instance = &joint_instance_array[scene_joint->index];
	VIEWPOINT *parent_joint_instance = &joint_instance_array[scene_joint_parent->index];

	get_object_3d_scene_joint_attitude(&joint_mat, scene_joint, t);
	get_object_3d_scene_joint_attitude(&start_mat, relative_joint, 0.0f);
	get_object_3d_scene_joint_attitude(&relative_mat, relative_joint, relative_t);
	get_4d_inverse_matrix(&inverse_mat, &start_mat);
	multiply_4d_matrix_matrix(&difference_mat, &inverse_mat, &relative_mat);
	multiply_4d_matrix_matrix(&mat, &joint_mat, &difference_mat);
	multiply_4d_matrix_matrix(joint_instance, &mat, parent_joint_instance);
	for (child_index = 0; child_index < scene_joint->number_of_children; child_index++)
		recurse_set_object_3d_instance_relative_joint_information(joint_instance_array, &scene_joint->children[child_index], scene_joint, t,
			&relative_joint->children[child_index], relative_joint, relative_t);
	multiply_4d_matrix_matrix(&mat, &scene_joint->bind_pose, joint_instance);
	COPY_MATRIX(*joint_instance, mat)
}

// FUNCTION: 0x434d60
void get_object_3d_scene_joint_attitude(VIEWPOINT *mat, SCENE_3D_JOINT *joint, float t)
{
	float x;
	float y;
	float z;
	float heading;
	float pitch;
	float roll;
	VIEWPOINT joint_mat;
	VIEWPOINT joint_orientation_mat;

	x = joint->x;
	y = joint->y;
	z = joint->z;
	heading = 0.0f;
	pitch = 0.0f;
	roll = 0.0f;
	if (joint->animation)
	{
		OBJECT_3D_ANIMATION *animation = joint->animation;
		int channel_index;

		for (channel_index = 0; channel_index < animation->number_of_channels; channel_index++)
		{
			OBJECT_3D_ANIMATION_CHANNEL *channel = &animation->channels[channel_index];
			float *target_value = NULL;
			float value = get_object_3d_animation_channel_value(channel, t);

			switch (channel->type)
			{
				case OBJECT_3D_ANIMATION_CHANNEL_X:
					target_value = &x;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_Y:
					target_value = &y;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_Z:
					target_value = &z;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_HEADING:
					target_value = &heading;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_PITCH:
					target_value = &pitch;
					break;
				case OBJECT_3D_ANIMATION_CHANNEL_ROLL:
					target_value = &roll;
					break;
				default:
#line 725 "\modules5\3d\3djoint.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Unknown channel in object animation: %d", channel->type);
					break;
			}
			*target_value = value;
		}
	}
	COPY_VECTOR(joint_orientation_mat.xv, joint->orientation[0])
	COPY_VECTOR(joint_orientation_mat.yv, joint->orientation[1])
	COPY_VECTOR(joint_orientation_mat.zv, joint->orientation[2])
	joint_orientation_mat.position.x = -x;
	joint_orientation_mat.position.y = y;
	joint_orientation_mat.position.z = z;
	joint_orientation_mat.position.w = 1.0f;
	get_4d_matrix_from_rotation_order(&joint_mat, joint->rotation_order, heading, pitch, roll, 0.0f, 0.0f, 0.0f);
	multiply_4d_matrix_matrix(mat, &joint_mat, &joint_orientation_mat);
}

/* a matrix from Maya's rotations (in degrees) and position */
// FUNCTION: 0x434f60
void get_4d_matrix_from_rotation_order(VIEWPOINT *m, int rotation_order, float heading, float pitch, float roll, float x, float y, float z)
{
	float sinx, cosx;
	float siny, cosy;
	float sinz, cosz;
	float sinxsiny;
	float sinxcosy;
	float cosxsiny;
	float cosxcosy;
	float sinxsinz;
	float sinxcosz;
	float cosxsinz;
	float cosxcosz;
	float sinysinz;
	float sinycosz;
	float cosysinz;
	float cosycosz;

	get_sin_cos_pair(-(heading * DEGREES_TO_RADIANS), &sinx, &cosx);
	get_sin_cos_pair(-(pitch * DEGREES_TO_RADIANS), &siny, &cosy);
	get_sin_cos_pair(roll * DEGREES_TO_RADIANS, &sinz, &cosz);
	sinxsiny = sinx * siny;
	sinxcosy = sinx * cosy;
	cosxsiny = cosx * siny;
	cosxcosy = cosx * cosy;
	sinxsinz = sinx * sinz;
	sinxcosz = sinx * cosz;
	cosxsinz = cosx * sinz;
	cosxcosz = cosx * cosz;
	sinysinz = siny * sinz;
	sinycosz = siny * cosz;
	cosysinz = cosy * sinz;
	cosycosz = cosy * cosz;
	m->position.w = 1.0f;
	m->xv.w = 0.0f;
	m->yv.w = 0.0f;
	m->zv.w = 0.0f;
	m->position.x = -x;
	m->position.y = y;
	m->position.z = z;
	switch (rotation_order)
	{
		case JOINT_ROTATION_ORDER_XYZ:
			m->xv.x = cosycosz;
			m->xv.y = -cosysinz;
			m->xv.z = -siny;
			m->yv.x = cosxsinz - sinxsiny * cosz;
			m->yv.y = sinxsiny * sinz + cosxcosz;
			m->yv.z = -sinxcosy;
			m->zv.x = cosxsiny * cosz + sinxsinz;
			m->zv.y = sinxcosz - cosxsiny * sinz;
			m->zv.z = cosxcosy;
			break;
		case JOINT_ROTATION_ORDER_YXZ:
			m->xv.x = cosycosz - sinxsiny * sinz;
			m->xv.y = -cosysinz - sinxsiny * cosz;
			m->xv.z = -cosxsiny;
			m->yv.x = cosxsinz;
			m->yv.y = cosxcosz;
			m->yv.z = -sinx;
			m->zv.x = sinxcosy * sinz + sinycosz;
			m->zv.y = sinxcosy * cosz - sinysinz;
			m->zv.z = cosxcosy;
			break;
		case JOINT_ROTATION_ORDER_XZY:
			m->xv.x = cosycosz;
			m->xv.y = -sinz;
			m->xv.z = -sinycosz;
			m->yv.x = cosxcosy * sinz - sinxsiny;
			m->yv.y = cosxcosz;
			m->yv.z = -cosxsiny * sinz - sinxcosy;
			m->zv.x = sinxcosy * sinz + cosxsiny;
			m->zv.y = sinxcosz;
			m->zv.z = cosxcosy - sinxsiny * sinz;
			break;
		case JOINT_ROTATION_ORDER_ZXY:
			m->xv.x = sinxsiny * sinz + cosycosz;
			m->xv.y = -cosxsinz;
			m->xv.z = sinxcosy * sinz - sinycosz;
			m->yv.x = cosysinz - sinxsiny * cosz;
			m->yv.y = cosxcosz;
			m->yv.z = -sinysinz - sinxcosy * cosz;
			m->zv.x = cosxsiny;
			m->zv.y = sinx;
			m->zv.z = cosxcosy;
			break;
		case JOINT_ROTATION_ORDER_YZX:
			m->xv.x = cosycosz;
			m->xv.y = -sinz * cosxcosy - sinxsiny;
			m->xv.z = sinxcosy * sinz - cosxsiny;
			m->yv.x = sinz;
			m->yv.y = cosxcosz;
			m->yv.z = -sinxcosz;
			m->zv.x = sinycosz;
			m->zv.y = sinxcosy - cosxsiny * sinz;
			m->zv.z = sinxsiny * sinz + cosxcosy;
			break;
		case JOINT_ROTATION_ORDER_ZYX:
			m->xv.x = cosycosz;
			m->xv.y = -cosxsinz - sinxsiny * cosz;
			m->xv.z = sinxsinz - cosxsiny * cosz;
			m->yv.x = cosysinz;
			m->yv.y = cosxcosz - sinxsiny * sinz;
			m->yv.z = -sinxcosz - cosxsiny * sinz;
			m->zv.x = siny;
			m->zv.y = sinxcosy;
			m->zv.z = cosxcosy;
			break;
		default:
#line 1010 "\modules5\3d\3djoint.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Illegal joint rotation order");
			break;
	}
}

// FUNCTION: 0x435310
void get_4d_inverse_matrix(VIEWPOINT *out, VIEWPOINT *in)
{
	int i;
	float determinant;

	adjoint_4d_matrix(out, in);
	determinant = determinant_4d_matrix(in);
	for (i = 0; i < 4; i++)
	{
		((VECTOR *)out)[i].x *= 1.0f / determinant;
		((VECTOR *)out)[i].y *= 1.0f / determinant;
		((VECTOR *)out)[i].z *= 1.0f / determinant;
		((VECTOR *)out)[i].w *= 1.0f / determinant;
	}
}

// FUNCTION: 0x435370
void adjoint_4d_matrix(VIEWPOINT *out, VIEWPOINT *in)
{
	float a1, a2, a3, a4, b1, b2, b3, b4;
	float c1, c2, c3, c4, d1, d2, d3, d4;

	a1 = in->xv.x;
	b1 = in->xv.y;
	c1 = in->xv.z;
	d1 = in->xv.w;
	a2 = in->yv.x;
	b2 = in->yv.y;
	c2 = in->yv.z;
	d2 = in->yv.w;
	a3 = in->zv.x;
	b3 = in->zv.y;
	c3 = in->zv.z;
	d3 = in->zv.w;
	a4 = in->position.x;
	b4 = in->position.y;
	c4 = in->position.z;
	d4 = in->position.w;
	out->xv.x = determinant_3x3(b2, b3, b4, c2, c3, c4, d2, d3, d4);
	out->yv.x = -determinant_3x3(a2, a3, a4, c2, c3, c4, d2, d3, d4);
	out->zv.x = determinant_3x3(a2, a3, a4, b2, b3, b4, d2, d3, d4);
	out->position.x = -determinant_3x3(a2, a3, a4, b2, b3, b4, c2, c3, c4);
	out->xv.y = -determinant_3x3(b1, b3, b4, c1, c3, c4, d1, d3, d4);
	out->yv.y = determinant_3x3(a1, a3, a4, c1, c3, c4, d1, d3, d4);
	out->zv.y = -determinant_3x3(a1, a3, a4, b1, b3, b4, d1, d3, d4);
	out->position.y = determinant_3x3(a1, a3, a4, b1, b3, b4, c1, c3, c4);
	out->xv.z = determinant_3x3(b1, b2, b4, c1, c2, c4, d1, d2, d4);
	out->yv.z = -determinant_3x3(a1, a2, a4, c1, c2, c4, d1, d2, d4);
	out->zv.z = determinant_3x3(a1, a2, a4, b1, b2, b4, d1, d2, d4);
	out->position.z = -determinant_3x3(a1, a2, a4, b1, b2, b4, c1, c2, c4);
	out->xv.w = -determinant_3x3(b1, b2, b3, c1, c2, c3, d1, d2, d3);
	out->yv.w = determinant_3x3(a1, a2, a3, c1, c2, c3, d1, d2, d3);
	out->zv.w = -determinant_3x3(a1, a2, a3, b1, b2, b3, d1, d2, d3);
	out->position.w = determinant_3x3(a1, a2, a3, b1, b2, b3, c1, c2, c3);
}

// FUNCTION: 0x435620
float determinant_4d_matrix(VIEWPOINT *m)
{
	float a1, a2, a3, a4, b1, b2, b3, b4;
	float c1, c2, c3, c4, d1, d2, d3, d4;

	a1 = m->xv.x;
	b1 = m->xv.y;
	c1 = m->xv.z;
	d1 = m->xv.w;
	a2 = m->yv.x;
	b2 = m->yv.y;
	c2 = m->yv.z;
	d2 = m->yv.w;
	a3 = m->zv.x;
	b3 = m->zv.y;
	c3 = m->zv.z;
	d3 = m->zv.w;
	a4 = m->position.x;
	b4 = m->position.y;
	c4 = m->position.z;
	d4 = m->position.w;
	return a1 * determinant_3x3(b2, b3, b4, c2, c3, c4, d2, d3, d4)
		- b1 * determinant_3x3(a2, a3, a4, c2, c3, c4, d2, d3, d4)
		+ c1 * determinant_3x3(a2, a3, a4, b2, b3, b4, d2, d3, d4)
		- d1 * determinant_3x3(a2, a3, a4, b2, b3, b4, c2, c3, c4);
}

// FUNCTION: 0x435720
float determinant_3x3(float a1, float a2, float a3, float b1, float b2, float b3, float c1, float c2, float c3)
{
	return a1 * determinant_2x2(b2, b3, c2, c3)
		- b1 * determinant_2x2(a2, a3, c2, c3)
		+ c1 * determinant_2x2(a2, a3, b2, b3);
}

// FUNCTION: 0x435780
float determinant_2x2(float a, float b, float c, float d)
{
	return a * d - b * c;
}
