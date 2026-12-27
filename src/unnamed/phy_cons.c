/* Physics constraints (our name and file name): springs between two rigid bodies, kept in the "Physics Constraints"
   list. Each frame works out the spring's extension and pushes both bodies. Names are ours. Original range
   0x508680-0x508c83. */

#include <string.h>
#include <linklist.h>
#include <vector.h>
#include <matrix.h>

typedef struct
{
	char data_0[0x34];
	float data_34;
} PHYSICS_BODY_SHAPE;

typedef struct
{
	char data_0[0x194];
	PHYSICS_BODY_SHAPE *shape;
} PHYSICS_BODY_DATA;

typedef struct
{
	char data_0[0x208];
	PHYSICS_BODY_DATA *data;
} PHYSICS_BODY_OWNER;

typedef struct
{
	char data_0[0x4];
	PHYSICS_BODY_OWNER *owner;
} PHYSICS_BODY_LINK;

/* A rigid body, see the physics files; known members only. */
typedef struct
{
	char data_0[0xc];
	PHYSICS_BODY_LINK *link;
	float inverse_mass;
	char data_14[0x20];
	VECTOR *position;
	VIEWPOINT *attitude;
	char data_3c[0x68];
	float data_a4;
	float data_a8;
	char data_ac[0x4];
	float data_b0;
} PHYSICS_BODY;

typedef struct
{
	int type;
	PHYSICS_BODY *body_a;
	PHYSICS_BODY *body_b;
	VECTOR offset_a;
	VECTOR offset_b;
	VECTOR point_a;
	VECTOR point_b;
	VECTOR direction;
	float stretch_stiffness;
	float stretch_damping;
	float compress_stiffness;
	float compress_damping;
	float length;
	float data_70;
	float data_74;
	char data_78[0x4];
	float one_over_length;
	float force[10];
	float damping[10];
	float extension[5];
} PHYSICS_CONSTRAINT;

extern void vector_xyz_normalise_given_magnitude_function(VECTOR *result, VECTOR *vector, float magnitude);
extern LINKED_LIST *get_rigid_body_list(int a);
extern void add_dynamic_force(VECTOR *point, VECTOR *direction, float force, int flags, PHYSICS_BODY *body);

int physics_constraints_active = 0;
LINKED_LIST *physics_constraints = 0;

static void destroy_physics_constraint(void *data);

// FUNCTION: 0x508680
void initialise_physics_constraints(void)
{
	physics_constraints_active = 1;
	physics_constraints = create_linked_list("Physics Constraints", sizeof(PHYSICS_CONSTRAINT), destroy_physics_constraint, 1,
		0, 0, 0);
}

// FUNCTION: 0x5086c0
void deinitialise_physics_constraints(void)
{
	physics_constraints_active = 0;
	destroy_linked_list(physics_constraints);
	physics_constraints = 0;
}

// FUNCTION: 0x5086e0
PHYSICS_CONSTRAINT *create_physics_constraint(int type, PHYSICS_BODY *body_a, PHYSICS_BODY *body_b)
{
	LINKED_LIST_ELEMENT *element = create_linked_list_element(physics_constraints,
		get_linked_list_number_of_elements(physics_constraints), 0, 0);
	PHYSICS_CONSTRAINT *constraint;

	insert_linked_list_element_into_linked_list(element, physics_constraints, 0);
	constraint = (PHYSICS_CONSTRAINT *)(element + 1);
	memset(constraint, 0, sizeof(PHYSICS_CONSTRAINT));
	constraint->type = type;
	constraint->body_a = body_a;
	constraint->body_b = body_b;
	return constraint;
}

// FUNCTION: 0x508750
static void destroy_physics_constraint(void *data)
{
	memset(data, 0, sizeof(PHYSICS_CONSTRAINT));
}

// FUNCTION: 0x508770
void destroy_physics_constraints(void)
{
	LINKED_LIST_ELEMENT *next = physics_constraints->first_element;

	while (next)
	{
		LINKED_LIST_ELEMENT *element = next;

		next = next->next;
		destroy_linked_list_element(element);
	}
}

// FUNCTION: 0x508790
void set_physics_constraint(PHYSICS_CONSTRAINT *constraint, VECTOR offset_a, VECTOR offset_b, float length, float data_70,
	float data_74, float stretch_stiffness, float compress_stiffness, float stretch_damping, float compress_damping)
{
	constraint->offset_a.x = offset_a.x;
	constraint->offset_a.y = offset_a.y;
	constraint->offset_a.z = offset_a.z;
	constraint->offset_a.w = offset_a.w;
	constraint->offset_b.x = offset_b.x;
	constraint->offset_b.y = offset_b.y;
	constraint->offset_b.z = offset_b.z;
	constraint->offset_b.w = offset_b.w;
	constraint->stretch_stiffness = stretch_stiffness;
	constraint->compress_stiffness = compress_stiffness;
	constraint->stretch_damping = stretch_damping;
	constraint->compress_damping = compress_damping;
	constraint->data_70 = data_70;
	constraint->data_74 = data_74;
	constraint->one_over_length = 1.0f / length;
	constraint->length = length;
}

// FUNCTION: 0x508800
void update_physics_constraints(int unused1, int index, int unused2, float time)
{
	float one_over_time = 1.0f / time;
	LINKED_LIST_ELEMENT *element = physics_constraints->first_element;

	while (element)
	{
		PHYSICS_CONSTRAINT *constraint = (PHYSICS_CONSTRAINT *)(element + 1);
		float previous_extension;
		float magnitude;
		float damping;
		float stiffness;

		multiply_3d_matrix_vector(&constraint->point_a, constraint->body_a->attitude, &constraint->offset_a);
		constraint->point_a.x = constraint->body_a->position->x + constraint->point_a.x;
		constraint->point_a.y = constraint->body_a->position->y + constraint->point_a.y;
		constraint->point_a.z = constraint->body_a->position->z + constraint->point_a.z;
		constraint->point_a.w = constraint->body_a->position->w + constraint->point_a.w;
		multiply_3d_matrix_vector(&constraint->point_b, constraint->body_b->attitude, &constraint->offset_b);
		constraint->point_b.x = constraint->body_b->position->x + constraint->point_b.x;
		constraint->point_b.y = constraint->body_b->position->y + constraint->point_b.y;
		constraint->point_b.z = constraint->body_b->position->z + constraint->point_b.z;
		constraint->point_b.w = constraint->body_b->position->w + constraint->point_b.w;
		previous_extension = constraint->extension[index];
		constraint->direction.x = constraint->point_a.x - constraint->point_b.x;
		constraint->direction.y = constraint->point_a.y - constraint->point_b.y;
		constraint->direction.z = constraint->point_a.z - constraint->point_b.z;
		constraint->direction.w = constraint->point_a.w - constraint->point_b.w;
		magnitude = vector_xyz_magnitude(&constraint->direction);
		if (magnitude > 0)
			vector_xyz_normalise_given_magnitude_function(&constraint->direction, &constraint->direction, magnitude);
		constraint->extension[index] = magnitude - constraint->length;
		previous_extension = previous_extension - constraint->extension[index];
		if (constraint->extension[index] > 0)
		{
			stiffness = constraint->stretch_stiffness;
			damping = constraint->stretch_damping;
		}
		else
		{
			stiffness = constraint->compress_stiffness;
			damping = constraint->compress_damping;
		}
		constraint->force[index] = stiffness * constraint->extension[index] * constraint->one_over_length;
		constraint->damping[index] = previous_extension * one_over_time * damping;
		element = element->next;
	}
}

// FUNCTION: 0x5089b0
void apply_physics_constraints(int unused1, int index, int unused2, float time)
{
	LINKED_LIST_ELEMENT *element = physics_constraints->first_element;

	while (element)
	{
		PHYSICS_CONSTRAINT *constraint = (PHYSICS_CONSTRAINT *)(element + 1);
		float force = constraint->force[index];
		VECTOR point_b;
		VECTOR point_a;

		force -= constraint->damping[index];
		force = 1.0f / (constraint->body_a->inverse_mass + constraint->body_b->inverse_mass) * force;
		point_a.x = constraint->point_a.x - constraint->body_a->position->x;
		point_a.y = constraint->point_a.y - constraint->body_a->position->y;
		point_a.z = constraint->point_a.z - constraint->body_a->position->z;
		point_a.w = constraint->point_a.w - constraint->body_a->position->w;
		point_b.x = constraint->point_b.x - constraint->body_b->position->x;
		point_b.y = constraint->point_b.y - constraint->body_b->position->y;
		point_b.z = constraint->point_b.z - constraint->body_b->position->z;
		point_b.w = constraint->point_b.w - constraint->body_b->position->w;
		add_dynamic_force(&point_a, &constraint->direction, -force, 8, constraint->body_a);
		add_dynamic_force(&point_b, &constraint->direction, force, 8, constraint->body_b);
		element = element->next;
	}
}

// FUNCTION: 0x508ad0
void create_physics_constraints(void)
{
	LINKED_LIST_ELEMENT *next = physics_constraints->first_element;
	LINKED_LIST_ELEMENT *element;
	PHYSICS_BODY *body_a;
	PHYSICS_BODY *body_b;
	PHYSICS_CONSTRAINT *constraint;
	VECTOR offset_b;
	VECTOR offset_a;

	while (next)
	{
		element = next;
		next = next->next;
		destroy_linked_list_element(element);
	}
	element = get_rigid_body_list(0)->first_element;
	body_a = (PHYSICS_BODY *)(element + 1);
	body_b = (PHYSICS_BODY *)(element->next + 1);
	constraint = create_physics_constraint(1, body_a, body_b);
	offset_a.x = 0;
	offset_a.z = body_a->data_a8;
	offset_a.w = 0;
	offset_a.y = (body_a->data_b0 - body_a->data_a4) * 0.5f + body_a->data_a4;
	offset_b.x = 0;
	offset_b.z = body_b->data_a8;
	offset_b.w = 0;
	offset_b.y = (body_b->data_b0 - body_b->data_a4) * 0.5f + body_b->data_a4;
	{
		PHYSICS_BODY_SHAPE *shape = body_a->link->owner->data->shape;

		if (shape)
			offset_a.y = shape->data_34 + 0.25f;
	}
	{
		PHYSICS_BODY_SHAPE *shape = body_a->link->owner->data->shape;	/* body_a again, as in the original */

		if (shape)
			offset_b.y = shape->data_34 + 0.25f;
	}
	set_physics_constraint(constraint, offset_a, offset_b, 3.0f, 30.0f, 5.0f, 10000000.0f, 10.0f, 1000000.0f, 10.0f);
}

// FUNCTION: 0x508c20
void create_physics_spring(PHYSICS_BODY *body_a, VECTOR *offset_a, PHYSICS_BODY *body_b, VECTOR *offset_b, float length,
	float stiffness, float damping)
{
	PHYSICS_CONSTRAINT *constraint = create_physics_constraint(1, body_a, body_b);

	set_physics_constraint(constraint, *offset_a, *offset_b, length, length * 3.0f, 1.0f, stiffness, 10.0f, damping, 10.0f);
}
