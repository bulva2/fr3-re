/* \modules5\input\pc\control.c: the objects that link keys, buttons and axes to event functions. Header name is ours. */
#ifndef CONTROL_H
#define CONTROL_H

#define MAX_INPUT_PLAYERS 4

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

/* The event functions set on a control by one event stack entry. */
typedef struct CONTROL_EVENTS_STRUCT
{
	void (*function[NUM_EVENT_TYPES])();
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

extern CONTROL_OBJECT *create_control_object(int action_name_tag, CONTROL_TYPE control_type, int index, int key,
	int player);
extern void set_control_event(CONTROL_OBJECT *control, EVENT_TYPE event_type, void (*function)(), int custom_data);
extern void clear_input_events(void);
extern void func_479b50(void);
extern void func_47a230(void);

#endif
