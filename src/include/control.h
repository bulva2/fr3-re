/* \modules5\input\pc\control.c: the objects that link keys, buttons and axes to event functions. Header name is ours. */
#ifndef CONTROL_H
#define CONTROL_H

#define MAX_INPUT_PLAYERS 4
#define NUM_KEY_SLOTS 256
#define NUM_JOYSTICK_SLOTS 150
#define NUM_MOUSE_SLOTS 16

/* The control_item_index of a joystick control. The buttons' slot also depends on the key (button number), and the
   events of the point of view hat carry its direction. */
enum
{
	JOYSTICK_X_AXIS,
	JOYSTICK_Y_AXIS,
	JOYSTICK_Z_AXIS,
	JOYSTICK_X_ROTATION_AXIS,
	JOYSTICK_Y_ROTATION_AXIS,
	JOYSTICK_Z_ROTATION_AXIS,
	JOYSTICK_SLIDER_1,
	JOYSTICK_SLIDER_2,
	JOYSTICK_POV,
	JOYSTICK_BUTTONS
};

typedef enum
{
	CONTROL_TYPE_KEYBOARD,
	CONTROL_TYPE_MOUSE,
	CONTROL_TYPE_JOYSTICK
} CONTROL_TYPE;

typedef enum
{
	EVENT_TYPE_ALWAYS,
	EVENT_TYPE_PRESSED,
	EVENT_TYPE_RELEASED,
	EVENT_TYPE_DOWN,
	EVENT_TYPE_UP,
	NUM_EVENT_TYPES
} EVENT_TYPE;

/* Added to a key's code when a modifier key is down. */
#define KEY_CODE_BITS 9
#define KEY_ALT 0x200
#define KEY_CONTROL 0x400
#define KEY_SHIFT 0x800
#define KEY_ANY_MODIFIERS 0x1000

/* The index of a mouse control. */
typedef enum
{
	MOUSE_LEFT_BUTTON,
	MOUSE_RIGHT_BUTTON,
	MOUSE_X_AXIS,
	MOUSE_Y_AXIS,
	MOUSE_WHEEL
} MOUSE_CONTROL;

/* What an event function is told (FR2's EVENT plus control_type and key). */
typedef struct
{
	int player_index;
	EVENT_TYPE event_type;
	CONTROL_TYPE control_type;
	int control_item_index;
	int key;
	float input_data;
	int custom_data;
} EVENT;

typedef void (*INPUT_EVENT_FUNCTION)(EVENT *event);

/* The event functions set on a control by one event stack entry. */
typedef struct CONTROL_EVENTS_STRUCT
{
	INPUT_EVENT_FUNCTION function[NUM_EVENT_TYPES];
	int custom_data[NUM_EVENT_TYPES];
	struct CONTROL_EVENTS_STRUCT *next;
	struct CONTROL_EVENTS_STRUCT *prev;
} CONTROL_EVENTS;

typedef struct CONTROL_OBJECT_STRUCT
{
	int action_name_tag;
	CONTROL_TYPE control_type;
	int key;
	int unknown_0c;
	int unknown_10;
	float minimum;
	float maximum;
	int flags;
	int key_modifiers;
	CONTROL_EVENTS *events;
	struct CONTROL_OBJECT_STRUCT *next;
	struct CONTROL_OBJECT_STRUCT *prev;
} CONTROL_OBJECT;

/* event.c */
extern CONTROL_OBJECT *mouse_control_object[NUM_MOUSE_SLOTS];
extern CONTROL_OBJECT *keys_control_object[MAX_INPUT_PLAYERS][NUM_KEY_SLOTS];
extern CONTROL_OBJECT *joystick_control_object[MAX_INPUT_PLAYERS][NUM_JOYSTICK_SLOTS];

extern void initialise_event_system(void);
extern void notify_keyboard_event(int player, EVENT_TYPE event_type, int key, int modifiers, int down);
extern void notify_mouse_event(MOUSE_CONTROL index, EVENT_TYPE event_type);
extern void notify_joystick_event(int player, int index, EVENT_TYPE event_type, float value);
extern void set_events_enabled(int enabled);

/* control.c */
extern int control_objects_changed;

extern CONTROL_OBJECT *create_control_object(int action_name_tag, CONTROL_TYPE control_type, int index, int key,
	int player);
extern void set_control_event(CONTROL_OBJECT *control, EVENT_TYPE event_type, INPUT_EVENT_FUNCTION function, int custom_data);
extern void clear_input_events(void);
extern void initialise_control_object_system(void);
extern void deinitialise_control_object_system(void);

#endif
