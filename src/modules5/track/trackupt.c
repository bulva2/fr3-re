/* \modules5\track\trackupt.c: what moves on a track: moveable objects, animated textures and objects, camera flashes. Names are
   FR2's where it has them (it kept these functions in trackini.c). Original range 0x464080-0x464aab. */

#include <stddef.h>
#include <math.h>
#include <debug.h>
#include <random.h>
#include <vector.h>
#include <obj3d.h>
#include <trackdb.h>

#define PI 3.14159265f
#define RANDOM_NUMBER() (random_number_seed = random_number_seed * 1103515245 + 12345, (random_number_seed >> 16) & 0x7fff)

extern void func_42a2a0(VIEWPOINT *result, float heading, float pitch, float roll, float x, float y, float z);
extern void func_42c2c0(VIEWPOINT *result);
extern void func_42c710(VIEWPOINT *result, VIEWPOINT *a, VIEWPOINT *b);
extern int func_434510(object_3d_id_number object);
extern int func_436a70(VECTOR *position, TRACK_COVERAGE_MESH *mesh);
extern float func_437f60(TRACK_ANIMATION *camera);
extern void func_438120(TRACK_ANIMATION *camera, float t, VIEWPOINT *vp);
extern TRACK_OBJECT_3D_DATABASE *func_438680(object_3d_id_number id);
extern TRACK_SECTOR *func_45e520(float x, float z);
extern TRACK_OBJECT_PLACEMENT *func_465280(object_3d_id_number object, int index);
extern struct SCENE_LIGHT *func_465590(VECTOR *position);

// FUNCTION: 0x464080
void reset_track_moveable_objects(void)
{
	int count;

	if (!track_3d_database.objects_scene)
		return;
	for (count = 0; count < track_3d_database.number_of_moveable_objects; count++)
	{
		TRACK_OBJECT_PLACEMENT *placement = &track_3d_database.objects_scene->placements[track_3d_database.moveable_objects[count].index];
		VIEWPOINT vp;

		func_42a2a0(&vp, -placement->heading, -placement->pitch, placement->roll, placement->x, placement->y, placement->z);
		if (track_3d_database.moveable_objects[count].has_parent)
		{
			TRACK_OBJECT_PLACEMENT *parent = func_465280(placement->object,
				track_3d_database.moveable_objects[count].parent_index);
			VIEWPOINT parent_vp;

			func_42a2a0(&parent_vp, -parent->heading, -parent->pitch, parent->roll, parent->x, parent->y, parent->z);
			func_42c710(&track_3d_database.moveable_objects[count].instance->vp, &parent_vp, &vp);
			update_track_moveable_object_sector(&track_3d_database.moveable_objects[count]);
		}
		else
		{
			copy_viewpoint(&track_3d_database.moveable_objects[count].instance->vp, &vp);
			update_track_moveable_object_sector(&track_3d_database.moveable_objects[count]);
		}
	}
}

// FUNCTION: 0x464190
void reset_track_moveable_object(TRACK_MOVEABLE_OBJECT *object)
{
	int index = object->index;
	TRACK_OBJECT_PLACEMENT *placement = &track_3d_database.objects_scene->placements[index];

	func_42a2a0(&object->instance->vp, -placement->heading, -placement->pitch, placement->roll, placement->x, placement->y, placement->z);
	update_track_moveable_object_sector(object);
}

// FUNCTION: 0x4641f0
void update_track_moveable_object_sector(TRACK_MOVEABLE_OBJECT *object)
{
	float x = object->instance->vp.position.x;
	float z = object->instance->vp.position.z;
	TRACK_SECTOR *new_sector = func_45e520(x, z);
	TRACK_SECTOR *old_sector = object->sector;

	if (new_sector != old_sector)
	{
		if (old_sector)
		{
			if (object->next)
				object->next->prev = object->prev;
			if (object->prev)
				object->prev->next = object->next;
			else
				old_sector->moveable_objects = object->next;
		}
		if (new_sector)
		{
			object->prev = NULL;
			object->next = new_sector->moveable_objects;
			if (object->next)
				object->next->prev = object;
			new_sector->moveable_objects = object;
			object->sector = new_sector;
		}
		else
		{
			object->sector = NULL;
			object->next = NULL;
			object->prev = NULL;
		}
	}
	set_track_object_light(object->instance);
}

// FUNCTION: 0x4642a0
void update_track_animated_textures(float delta_time)
{
	int i;
	void **textures;
	float offset;
	int j;
	int source;
	int step_value;
	VIEWPOINT rotate;
	VIEWPOINT translate_to_zero;
	VIEWPOINT translate_to_half;
	double sine;
	float animation_timelength;
	VIEWPOINT combined;
	int target;
	int count;
	void **target_texture;

	if (!track_system_track_loaded)
		return;
	for (count = 0; count < track_number_of_texture_transformations; count++)
	{
		TRACK_TEXTURE_TRANSFORM *transform = &track_texture_transforms[count];

		switch (transform->type)
		{
			case TRACK_TEXTURE_TRANSFORM_6:
				func_42c2c0(&transform->transform);
				transform->transform.zv.x = 0.0f;
				transform->transform.zv.y = transform->time;
				transform->transform.zv.z = 0.0f;
				transform->transform.zv.w = 0.0f;
				transform->time -= delta_time * 0.325f;
				while (transform->time < -1.0)
					transform->time += 1.0f;
				break;

			case TRACK_TEXTURE_TRANSFORM_7:
				func_42c2c0(&transform->transform);
				transform->transform.zv.x = 0.0f;
				transform->transform.zv.y = transform->time;
				transform->transform.zv.z = 0.0f;
				transform->transform.zv.w = 0.0f;
				transform->time -= delta_time * 0.055f;
				while (transform->time < -1.0)
					transform->time += 1.0f;
				break;

			case TRACK_TEXTURE_TRANSFORM_WATER:
				func_42c2c0(&transform->transform);
				transform->transform.zv.x = 0.0f;
				transform->transform.zv.y = transform->time;
				transform->transform.zv.z = 0.0f;
				transform->transform.zv.w = 0.0f;
				transform->time -= delta_time * 0.3f;
				while (transform->time < -1.0)
					transform->time += 1.0f;
				break;

			case TRACK_TEXTURE_TRANSFORM_CHEVRON_ARROW:
				func_42c2c0(&transform->transform);
				step_value = (int)(transform->time * 4.0f);
				transform->transform.zv.x = step_value * 0.25f;
				transform->transform.zv.y = 0.0f;
				transform->transform.zv.z = 0.0f;
				transform->transform.zv.w = 0.0f;
				transform->time += delta_time * 1.0f;
				while (transform->time > 1.0f)
					transform->time -= 1.0f;
				break;

			case TRACK_TEXTURE_TRANSFORM_HELICOPTER_ROTOR:
			{
				translate_to_zero.xv.x = 1.0f;
				translate_to_zero.xv.y = 0.0f;
				translate_to_zero.xv.z = 0.0f;
				translate_to_zero.xv.w = 0.0f;
				translate_to_zero.yv.x = 0.0f;
				translate_to_zero.yv.y = 1.0f;
				translate_to_zero.yv.z = 0.0f;
				translate_to_zero.yv.w = 0.0f;
				translate_to_zero.zv.x = -0.5f;
				translate_to_zero.zv.y = -0.5f;
				translate_to_zero.zv.z = 1.0f;
				translate_to_zero.zv.w = 0.0f;
				translate_to_zero.position.x = 0.0f;
				translate_to_zero.position.y = 0.0f;
				translate_to_zero.position.z = 0.0f;
				translate_to_zero.position.w = 1.0f;
				func_42a2a0(&rotate, 0.0f, 0.0f, transform->time * 2.0f * PI, 0.0f, 0.0f, 0.0f);
				func_42c710(&combined, &translate_to_zero, &rotate);
				translate_to_half.xv.x = 1.0f;
				translate_to_half.xv.y = 0.0f;
				translate_to_half.xv.z = 0.0f;
				translate_to_half.xv.w = 0.0f;
				translate_to_half.yv.x = 0.0f;
				translate_to_half.yv.y = 1.0f;
				translate_to_half.yv.z = 0.0f;
				translate_to_half.yv.w = 0.0f;
				translate_to_half.zv.x = 0.5f;
				translate_to_half.zv.y = 0.5f;
				translate_to_half.zv.z = 1.0f;
				translate_to_half.zv.w = 0.0f;
				translate_to_half.position.x = 0.0f;
				translate_to_half.position.y = 0.0f;
				translate_to_half.position.z = 0.0f;
				translate_to_half.position.w = 1.0f;
				func_42c710(&transform->transform, &combined, &translate_to_half);
				transform->time += delta_time * 5.0f;
				while (transform->time > 1.0f)
					transform->time -= 1.0f;
				break;
			}

			case TRACK_TEXTURE_TRANSFORM_WATERFALL:
				func_42c2c0(&transform->transform);
				transform->transform.zv.x = 0.0f;
				transform->transform.zv.y = transform->time;
				transform->transform.zv.z = 0.0f;
				transform->transform.zv.w = 0.0f;
				transform->time -= delta_time * 0.6f;
				while (transform->time < -1.0)
					transform->time += 1.0f;
				break;

			case TRACK_TEXTURE_TRANSFORM_5:
				func_42c2c0(&transform->transform);
				offset = sin(transform->time * 2.0f * PI);
				sine = 0.075;
				offset *= sine;
				offset += sine;
				transform->transform.zv.x = 0.0f;
				transform->transform.zv.y = -offset;
				transform->transform.zv.z = 0.0f;
				transform->transform.zv.w = 0.0f;
				transform->time += delta_time / 6.0f;
				while (transform->time < -1.0)
					transform->time += 1.0f;
				break;

			default:
#line 414 "\modules5\track\trackupt.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unable to animate a track texture transform - unknown type: %d", track_texture_transforms[count].type);
				break;
		}
	}
	for (i = 0; i < track_3d_database.number_of_animating_objects; i++)
	{
		TRACK_ANIMATING_OBJECT *anim = &track_3d_database.animating_objects[i];

		anim->time_elapsed_since_last_trigger += delta_time;
		if (anim->currently_animating || anim->continuous)
		{
			anim->t += delta_time;
			animation_timelength = func_437f60(anim->camera);
			if (anim->t > animation_timelength)
			{
				if (anim->continuous)
				{
					if (animation_timelength >= 0.01f)
					{
						while (anim->t > animation_timelength)
							anim->t -= animation_timelength;
					}
					else
						anim->t = 0.0f;
				}
				else
				{
					anim->t = 0.0f;
					anim->currently_animating = 0;
					anim->instance->visible = 0;
				}
			}
			func_438120(anim->camera, anim->t, &anim->instance->vp);
			if (func_434510(anim->instance->object))
			{
				anim->data_c += delta_time;
				while (anim->data_c > anim->data_10)
					anim->data_c -= anim->data_10;
				anim->instance->data_71_0 = 1;
			}
		}
	}
	for (count = 0; count < NUMBER_OF_TRACK_ANIMATED_TEXTURES; count++)
	{
		void **source_texture_ptr;
		void *source_texture;
		TRACK_ANIMATED_TEXTURE *texture = &track_3d_database.animated_textures[count];

		if (texture->target_texture_index != -1)
		{
			texture->delta_time_counter += delta_time;
			if (texture->delta_time_counter >= texture->time_period)
			{
				while (texture->delta_time_counter >= texture->time_period)
					texture->delta_time_counter -= texture->time_period;
				texture->current_index++;
				if (texture->current_index >= texture->number_of_source_textures)
					texture->current_index = 0;
				if (texture->source_texture_indices[texture->current_index] != -1)
				{
					source = texture->source_texture_indices[texture->current_index];
					textures = texture->db->textures;
					source_texture_ptr = &textures[source];
					target = texture->target_texture_index;
					target_texture = &textures[target];
					source_texture = *source_texture_ptr;
					*target_texture = source_texture;
				}
			}
		}
	}
	for (j = 0; j < track_3d_database.number_of_camera_flashes; j++)
	{
		TRACK_CAMERA_FLASH *flash = &track_3d_database.camera_flashes_array[j];

		flash->delta_time -= delta_time;
		if (flash->delta_time < 0.0f)
			flash->delta_time = RANDOM_NUMBER() * (1.0f / 32767.0f) * 5.0f + 3.1f;
	}
	{
		TRACK_TIMED_OBJECT *object;

		for (object = track_3d_database.timed_objects; object; object = object->next)
		{
			object->instance->data_71_0 = 1;
			object->time += delta_time;
			while (object->time >= object->period)
				object->time -= object->period;
		}
	}
}

// FUNCTION: 0x464950
void update_track_animated_objects(int number_of_trigger_positions, VECTOR *positions)
{
	int animated_object_index;
	TRACK_OBJECT_3D_DATABASE *db;
	TRACK_ANIMATING_OBJECT *anim;
	int coverage_mesh_index;
	int in_trigger_area;
	int trigger_position_index;

	db = func_438680(track_3d_database.animations_id);
	for (animated_object_index = 0; animated_object_index < track_3d_database.number_of_animating_objects; animated_object_index++)
	{
		anim = &track_3d_database.animating_objects[animated_object_index];
		if (!anim->continuous)
		{
			coverage_mesh_index = (unsigned int)anim->camera->id >> 16;
			in_trigger_area = 0;
			for (trigger_position_index = 0; trigger_position_index < number_of_trigger_positions; trigger_position_index++)
			{
				if (func_436a70(&positions[trigger_position_index], &db->coverage_meshes[coverage_mesh_index]))
					in_trigger_area = 1;
			}
			if (in_trigger_area)
			{
				if (!anim->last_update_in_trigger_area)
				{
					anim->last_update_in_trigger_area = 1;
					if (!anim->currently_animating)
					{
						anim->currently_animating = 1;
						anim->time_elapsed_since_last_trigger = 0.0f;
						anim->t = 0.0f;
						anim->instance->visible = 1;
					}
				}
			}
			else
				anim->last_update_in_trigger_area = 0;
		}
	}
}

// FUNCTION: 0x464a40
void set_track_object_light(TRACK_OBJECT_INSTANCE *instance)
{
	instance->lit = 0;
	instance->light = NULL;
	if (OBJECT_3D_ID_VALID(track_3d_database.lights_id))
	{
		instance->light = func_465590(&instance->vp.position);
		if (instance->light)
			instance->lit = 1;
	}
}
