/* \modules5\track\trackupt.c: what moves on a track: moveable objects, animated textures and objects, camera flashes. Names are
   FR2's where it has them (it kept these functions in trackini.c). Original range 0x464080-0x464aab. */

#include <stddef.h>
#include <math.h>
#include <debug.h>
#include <random.h>
#include <vector.h>
#include <obj3d.h>
#include <trackdb.h>
#include <matrix.h>
#include <3dcamera.h>

#define PI 3.14159265f
#define RANDOM_NUMBER() (random_number_seed = random_number_seed * 1103515245 + 12345, (random_number_seed >> 16) & 0x7fff)

extern int get_object_3d_scene_has_joints(object_3d_id_number object);
extern int point_is_in_coverage_mesh(VECTOR *position, TRACK_COVERAGE_MESH *mesh);
extern TRACK_OBJECT_3D_DATABASE *get_object_3d_database(object_3d_id_number id);

// FUNCTION: 0x464080
void reset_track_moveable_objects(void)
{
	int count;

	if (!track_data.objects_scene)
		return;
	for (count = 0; count < track_data.number_of_moveable_objects; count++)
	{
		TRACK_OBJECT_PLACEMENT *placement = &track_data.objects_scene->placements[track_data.moveable_objects[count].index];
		VIEWPOINT vp;

		get_4d_transformation_matrix(&vp, -placement->heading, -placement->pitch, placement->roll, placement->x, placement->y, placement->z);
		if (track_data.moveable_objects[count].has_parent)
		{
			TRACK_OBJECT_PLACEMENT *parent = get_track_object_fragment(placement->object,
				track_data.moveable_objects[count].parent_index);
			VIEWPOINT parent_vp;

			get_4d_transformation_matrix(&parent_vp, -parent->heading, -parent->pitch, parent->roll, parent->x, parent->y, parent->z);
			multiply_4d_matrix_matrix(&track_data.moveable_objects[count].instance->vp, &parent_vp, &vp);
			update_track_moveable_object_sector(&track_data.moveable_objects[count]);
		}
		else
		{
			copy_matrix(&track_data.moveable_objects[count].instance->vp, &vp);
			update_track_moveable_object_sector(&track_data.moveable_objects[count]);
		}
	}
}

// FUNCTION: 0x464190
void reset_track_moveable_object(TRACK_MOVEABLE_OBJECT *object)
{
	int index = object->index;
	TRACK_OBJECT_PLACEMENT *placement = &track_data.objects_scene->placements[index];

	get_4d_transformation_matrix(&object->instance->vp, -placement->heading, -placement->pitch, placement->roll, placement->x, placement->y, placement->z);
	update_track_moveable_object_sector(object);
}

// FUNCTION: 0x4641f0
void update_track_moveable_object_sector(TRACK_MOVEABLE_OBJECT *object)
{
	float x = object->instance->vp.position.x;
	float z = object->instance->vp.position.z;
	TRACK_SECTOR *new_sector = get_track_sector_from_position(x, z);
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
	int j;
	void **textures;
	float offset;
	int i;
	int source;
	int step_value;
	VIEWPOINT rotate;
	VIEWPOINT translate_to_zero;
	VIEWPOINT translate_to_half;
	double sine;
	float animation_timelength;
	VIEWPOINT combined;
	int target;
	void **target_texture;
	int count;

	if (!track_system_track_loaded)
		return;
	for (count = 0; count < track_texture_transforms.number_of_transforms; count++)
	{
		TRACK_TEXTURE_TRANSFORM *transform = &track_texture_transforms.transforms[count];

		switch (transform->type)
		{
			case TRACK_TEXTURE_TRANSFORM_WAVES:
				set_4d_identity_matrix(&transform->transform);
				transform->transform.zv.x = 0.0f;
				transform->transform.zv.y = transform->time;
				transform->transform.zv.z = 0.0f;
				transform->transform.zv.w = 0.0f;
				transform->time -= delta_time * 0.325f;
				while (transform->time < -1.0)
					transform->time += 1.0f;
				break;

			case TRACK_TEXTURE_TRANSFORM_WAVES2:
				set_4d_identity_matrix(&transform->transform);
				transform->transform.zv.x = 0.0f;
				transform->transform.zv.y = transform->time;
				transform->transform.zv.z = 0.0f;
				transform->transform.zv.w = 0.0f;
				transform->time -= delta_time * 0.055f;
				while (transform->time < -1.0)
					transform->time += 1.0f;
				break;

			case TRACK_TEXTURE_TRANSFORM_WATER:
				set_4d_identity_matrix(&transform->transform);
				transform->transform.zv.x = 0.0f;
				transform->transform.zv.y = transform->time;
				transform->transform.zv.z = 0.0f;
				transform->transform.zv.w = 0.0f;
				transform->time -= delta_time * 0.3f;
				while (transform->time < -1.0)
					transform->time += 1.0f;
				break;

			case TRACK_TEXTURE_TRANSFORM_CHEVRON_ARROW:
				set_4d_identity_matrix(&transform->transform);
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
				get_4d_transformation_matrix(&rotate, 0.0f, 0.0f, transform->time * 2.0f * PI, 0.0f, 0.0f, 0.0f);
				multiply_4d_matrix_matrix(&combined, &translate_to_zero, &rotate);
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
				multiply_4d_matrix_matrix(&transform->transform, &combined, &translate_to_half);
				transform->time += delta_time * 5.0f;
				while (transform->time > 1.0f)
					transform->time -= 1.0f;
				break;
			}

			case TRACK_TEXTURE_TRANSFORM_WATERFALL:
				set_4d_identity_matrix(&transform->transform);
				transform->transform.zv.x = 0.0f;
				transform->transform.zv.y = transform->time;
				transform->transform.zv.z = 0.0f;
				transform->transform.zv.w = 0.0f;
				transform->time -= delta_time * 0.6f;
				while (transform->time < -1.0)
					transform->time += 1.0f;
				break;

			case TRACK_TEXTURE_TRANSFORM_SURF:
				set_4d_identity_matrix(&transform->transform);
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
				error_printf("Unable to animate a track texture transform - unknown type: %d", track_texture_transforms.transforms[count].type);
				break;
		}
	}
	for (i = 0; i < track_data.number_of_animating_objects; i++)
	{
		TRACK_ANIMATING_OBJECT *anim = &track_data.animating_objects[i];

		anim->time_elapsed_since_last_trigger += delta_time;
		if (anim->currently_animating || anim->continuous)
		{
			anim->t += delta_time;
			animation_timelength = get_object_3d_camera_animation_timelength((OBJECT_3D_CAMERA *)anim->camera);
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
			get_object_3d_camera_animated_viewpoint((OBJECT_3D_CAMERA *)anim->camera, anim->t, &anim->instance->vp);
			if (get_object_3d_scene_has_joints(anim->instance->object))
			{
				anim->animation_time += delta_time;
				while (anim->animation_time > anim->animation_period)
					anim->animation_time -= anim->animation_period;
				anim->instance->joints_changed = 1;
			}
		}
	}
	for (count = 0; count < NUMBER_OF_TRACK_ANIMATED_TEXTURES; count++)
	{
		void **source_texture_ptr;
		TRACK_ANIMATED_TEXTURE *texture = &track_data.animated_textures[count];
		void *source_texture;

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
	for (j = 0; j < track_data.number_of_camera_flashes; j++)
	{
		TRACK_CAMERA_FLASH *flash = &track_data.camera_flashes_array[j];

		flash->delta_time -= delta_time;
		if (flash->delta_time < 0.0f)
			flash->delta_time = RANDOM_NUMBER() * (1.0f / 32767.0f) * 5.0f + 3.1f;
	}
	{
		TRACK_SECTOR_OBJECT *object;

		for (object = track_data.animated_objects; object; object = object->next_animated_object)
		{
			object->instance->joints_changed = 1;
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

	db = get_object_3d_database(track_data.database_id);
	for (animated_object_index = 0; animated_object_index < track_data.number_of_animating_objects; animated_object_index++)
	{
		anim = &track_data.animating_objects[animated_object_index];
		if (!anim->continuous)
		{
			coverage_mesh_index = (unsigned int)anim->camera->id >> 16;
			in_trigger_area = 0;
			for (trigger_position_index = 0; trigger_position_index < number_of_trigger_positions; trigger_position_index++)
			{
				if (point_is_in_coverage_mesh(&positions[trigger_position_index], &db->coverage_meshes[coverage_mesh_index]))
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
	if (OBJECT_3D_ID_VALID(track_data.objects_id))
	{
		instance->light = get_track_light_from_position(&instance->vp.position);
		if (instance->light)
			instance->lit = 1;
	}
}
