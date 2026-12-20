/* \fr3\source\backrend\backrend.c - the game's back end: the two render lists (stage one renders, stage two flips) that
   say what to draw each frame, built from a game render set. Original range 0x525900-0x525ca1; the zero padding in front
   of it is hidden, the replay system before it ends exactly on a 16-byte boundary. Names from FR2's stabs; FR3 adds
   create_render_lists, get_render_list, add_render_type_to_render_list, RENDER_TYPE_MINIMAL_HUD and the render set that
   uses it. */

#include <stdarg.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <linklist.h>

typedef enum
{
	RENDER_LIST_TYPE_INVALID,
	RENDER_LIST_TYPE_STAGE_ONE,
	RENDER_LIST_TYPE_STAGE_TWO,
	NUM_RENDER_LIST_TYPES
} RENDER_LIST_TYPES;

typedef enum
{
	RENDER_TYPE_INVALID,
	RENDER_TYPE_2D,
	RENDER_TYPE_2D_ATTRACT_MODE_OVERLAY,
	RENDER_TYPE_2D_OVERLAY,
	RENDER_TYPE_3D,
	RENDER_TYPE_END,
	RENDER_TYPE_MINIMAL_HUD,
	RENDER_TYPE_UI,
	NUM_RENDER_TYPES
} RENDER_TYPES;

typedef enum
{
	SPECIAL_EFFECT_TYPE_INVALID,
	SPECIAL_EFFECT_TYPE_ALPHA,
	SPECIAL_EFFECT_TYPE_MOTION_BLUR,
	NUM_SPECIAL_EFFECT_TYPES
} SPECIAL_EFFECT_TYPES;

/* FR2 has no 3D_WITH_UI_AND_MINIMAL_HUD; the rest are its set types with that one inserted, so the numbers move up. */
typedef enum
{
	GAME_RENDER_SET_TYPE_INVALID,
	GAME_RENDER_SET_TYPE_3D_ONLY,
	GAME_RENDER_SET_TYPE_3D_WITH_UI,
	GAME_RENDER_SET_TYPE_3D_WITH_UI_AND_MINIMAL_HUD,
	GAME_RENDER_SET_TYPE_3D_WITH_2D_ATTRACT_MODE_OVERLAY,
	GAME_RENDER_SET_TYPE_3D_WITH_2D_OVERLAY,
	GAME_RENDER_SET_TYPE_3D_WITH_2D_OVERLAY_AND_DEBUG,
	GAME_RENDER_SET_TYPE_EMPTY,
	GAME_RENDER_SET_TYPE_UI_ONLY,
	NUM_GAME_RENDER_SET_TYPES
} GAME_RENDER_SET_TYPES;

extern void set_linked_list_allowed_to_traverse_flag(LINKED_LIST *linked_list, int flag);
extern void draw_application_2d_scene(void);
extern void draw_application_3d_scene(void);
extern void remove_expired_debug_lines(void);
extern void remove_expired_debug_objects(void);
extern void ui_repaint(void);
extern void func_52c700(void);

char *render_type_names[NUM_RENDER_TYPES] =
{
	"INVALID",
	"RENDER_TYPE_2D",
	"RENDER_TYPE_2D_ATTRACT_MODE_OVERLAY",
	"RENDER_TYPE_2D_OVERLAY",
	"RENDER_TYPE_3D",
	"RENDER_TYPE_END",
	"RENDER_TYPE_MINIMAL_HUD",
	"RENDER_TYPE_UI"
};

char *special_effect_type_names[NUM_SPECIAL_EFFECT_TYPES] =
{
	"INVALID",
	"ALPHA",
	"MOTION_BLUR"
};

static LINKED_LIST *stage_one_render_list = 0;
static LINKED_LIST *stage_two_render_list = 0;

// FUNCTION: 0x525900
static void create_render_lists(void)
{
	stage_one_render_list = create_linked_list("STAGE ONE RENDER", 0, 0, 1, 0, 0, 0);
	set_linked_list_allowed_to_edit_flag(stage_one_render_list, 1);
	set_linked_list_allowed_to_traverse_flag(stage_one_render_list, 1);
	stage_two_render_list = create_linked_list("STAGE TWO FLIP", 0, 0, 1, 0, 0, 0);
	set_linked_list_allowed_to_edit_flag(stage_two_render_list, 1);
	set_linked_list_allowed_to_traverse_flag(stage_two_render_list, 1);
}

// FUNCTION: 0x525980
void destroy_render_lists(void)
{
	if (stage_one_render_list)
	{
		destroy_linked_list(stage_one_render_list);
		stage_one_render_list = 0;
	}
	if (stage_two_render_list)
	{
		destroy_linked_list(stage_two_render_list);
		stage_two_render_list = 0;
	}
}

// FUNCTION: 0x5259d0
static LINKED_LIST *get_render_list(RENDER_LIST_TYPES render_list)
{
	LINKED_LIST *linked_list = 0;

	switch (render_list)
	{
		case RENDER_LIST_TYPE_STAGE_ONE:
			linked_list = stage_one_render_list;
			break;
		case RENDER_LIST_TYPE_STAGE_TWO:
			linked_list = stage_two_render_list;
			break;
		default:
#line 136 "\fr3\source\backrend\backrend.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("BACKREND: Unknown render list type %d", render_list);
			break;
	}
	return linked_list;
}

// FUNCTION: 0x525a20
static void add_render_type_to_render_list(RENDER_LIST_TYPES render_list, RENDER_TYPES render_type)
{
	LINKED_LIST *linked_list = get_render_list(render_list);
	LINKED_LIST_ELEMENT *an_element = create_linked_list_element(linked_list, render_type, 0, 0);

	insert_linked_list_element_into_linked_list(an_element, linked_list, 0);
}

// FUNCTION: 0x525a60
void update_background(RENDER_LIST_TYPES render_list)
{
	ENTITY *session_en;
	ENTITY *director_en;
	LINKED_LIST *linked_list = get_render_list(render_list);
	LINKED_LIST_ELEMENT *an_element = linked_list->first_element;

	while (an_element)
	{
		int element_id = an_element->element_id;

		switch (element_id)
		{
			case RENDER_TYPE_2D:
			case RENDER_TYPE_2D_ATTRACT_MODE_OVERLAY:
				draw_application_2d_scene();
				break;
			case RENDER_TYPE_2D_OVERLAY:
				break;
			case RENDER_TYPE_3D:
				session_en = get_session_entity();
				if (session_en)
				{
					director_en = get_director_entity(session_en, 0);
					if (director_en)
						draw_application_3d_scene();
				}
				if (director_en)
				{
					remove_expired_debug_lines();
					remove_expired_debug_objects();
				}
				break;
			case RENDER_TYPE_UI:
				ui_repaint();
				break;
			case RENDER_TYPE_MINIMAL_HUD:
				func_52c700();
				break;
			default:
#line 306 "\fr3\source\backrend\backrend.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("BACKREND: Unknown render type %d", element_id);
				break;
		}
		an_element = an_element->next;
	}
}

// FUNCTION: 0x525b00
int validate_render_list(void)
{
	return 1;
}

// FUNCTION: 0x525b30
void initialise_render_list(int how_many, ...)
{
	va_list pargs;
	ENTITY *session_en;

	destroy_render_lists();
	create_render_lists();
	va_start(pargs, how_many);
	while (1)
	{
		RENDER_TYPES render_type = va_arg(pargs, RENDER_TYPES);

		switch (render_type)
		{
			case RENDER_TYPE_2D:
			case RENDER_TYPE_2D_ATTRACT_MODE_OVERLAY:
			case RENDER_TYPE_2D_OVERLAY:
			case RENDER_TYPE_MINIMAL_HUD:
				add_render_type_to_render_list(RENDER_LIST_TYPE_STAGE_TWO, render_type);
				break;
			case RENDER_TYPE_UI:
				add_render_type_to_render_list(RENDER_LIST_TYPE_STAGE_TWO, render_type);
				session_en = get_session_entity();
				if (session_en)
					((SESSION_ENTITY *)session_en->data)->data_58 = 1;
				break;
			case RENDER_TYPE_3D:
				add_render_type_to_render_list(RENDER_LIST_TYPE_STAGE_ONE, render_type);
				break;
			case RENDER_TYPE_END:
				va_end(pargs);
				return;
			default:
#line 419 "\fr3\source\backrend\backrend.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("initialise_render_list: Illegal render type %d", render_type);
				break;
		}
	}
}

// FUNCTION: 0x525be0
void initialise_game_render_set(GAME_RENDER_SET_TYPES set_type)
{
	switch (set_type)
	{
		case GAME_RENDER_SET_TYPE_3D_ONLY:
			initialise_render_list(0, RENDER_TYPE_3D, RENDER_TYPE_END);
			break;
		case GAME_RENDER_SET_TYPE_3D_WITH_UI:
			initialise_render_list(0, RENDER_TYPE_3D, RENDER_TYPE_UI, RENDER_TYPE_END);
			break;
		case GAME_RENDER_SET_TYPE_3D_WITH_UI_AND_MINIMAL_HUD:
			initialise_render_list(0, RENDER_TYPE_3D, RENDER_TYPE_UI, RENDER_TYPE_MINIMAL_HUD, RENDER_TYPE_END);
			break;
		case GAME_RENDER_SET_TYPE_3D_WITH_2D_ATTRACT_MODE_OVERLAY:
			initialise_render_list(0, RENDER_TYPE_2D_ATTRACT_MODE_OVERLAY, RENDER_TYPE_3D, RENDER_TYPE_END);
			break;
		case GAME_RENDER_SET_TYPE_3D_WITH_2D_OVERLAY:
		case GAME_RENDER_SET_TYPE_3D_WITH_2D_OVERLAY_AND_DEBUG:
			initialise_render_list(0, RENDER_TYPE_2D_OVERLAY, RENDER_TYPE_3D, RENDER_TYPE_2D, RENDER_TYPE_END);
			break;
		case GAME_RENDER_SET_TYPE_EMPTY:
			initialise_render_list(0, RENDER_TYPE_END);
			break;
		case GAME_RENDER_SET_TYPE_UI_ONLY:
			initialise_render_list(0, RENDER_TYPE_UI, RENDER_TYPE_END);
			break;
		default:
#line 485 "\fr3\source\backrend\backrend.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("initialise_game_render_set - illegal set type %d!", set_type);
			break;
	}
}
