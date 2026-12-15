/* \modules5\tool\tool.c: the window of Razorworks' development tool, with the game's window inside it. All names but
   the file's are ours. */
#ifndef TOOL_H
#define TOOL_H

#include <windows.h>

/* Index of tool_control_class_names and tool_control_styles. */
typedef enum
{
	TOOL_CONTROL_NONE,
	TOOL_CONTROL_BUTTON,
	TOOL_CONTROL_CHECK_BOX,
	TOOL_CONTROL_COMBO_BOX,
	TOOL_CONTROL_EDIT,
	TOOL_CONTROL_LIST_BOX,
	TOOL_CONTROL_LIST_VIEW,
	TOOL_CONTROL_HORIZONTAL_SCROLL_BAR,
	TOOL_CONTROL_VERTICAL_SCROLL_BAR,
	TOOL_CONTROL_HORIZONTAL_TRACK_BAR,
	TOOL_CONTROL_VERTICAL_TRACK_BAR,
	TOOL_CONTROL_STATIC,
	TOOL_CONTROL_UNKNOWN,
	NUM_TOOL_CONTROLS
} TOOL_CONTROL_TYPE;

typedef enum
{
	TOOL_MESSAGE_0,
	TOOL_MESSAGE_SHOW,
	TOOL_MESSAGE_CHANGED
} TOOL_MESSAGE_TYPE;

/* What a tab's or a control's function is told. */
typedef struct
{
	int unknown_00;
	TOOL_MESSAGE_TYPE type;
	int unknown_08;
	int unknown_0c;
	int unknown_10;
	float scroll_position;
	int unknown_18;
} TOOL_MESSAGE;

typedef void (*TOOL_MESSAGE_FUNCTION)(TOOL_MESSAGE *message);

typedef struct
{
	TOOL_CONTROL_TYPE type;
	char *text;
	int x;
	int y;
	int width;
	int height;
	TOOL_MESSAGE_FUNCTION function;
	HWND window;
} TOOL_CONTROL;

extern void initialise_tool(void (*function)(void));
extern void deinitialise_tool(void);
extern void add_tool_tab(char *name, TOOL_CONTROL *controls, int number_of_controls, TOOL_MESSAGE_FUNCTION function);

#endif
