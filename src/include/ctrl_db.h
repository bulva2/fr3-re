/* \modules5\input\pc\ctrl_db.c: the controller database. Header name is ours. */
#ifndef CTRL_DB_H
#define CTRL_DB_H

#include <control.h>

typedef struct
{
	unsigned long Data1;
	unsigned short Data2;
	unsigned short Data3;
	unsigned char Data4[8];
} GUID;

/* One "name:tag" line: the game's action and the controller's button or axis. */
typedef struct CONTROLLER_ACTION_STRUCT
{
	char name[64];
	char tag[68];
	CONTROL_OBJECT *control;
	struct CONTROLLER_ACTION_STRUCT *next;
	struct CONTROLLER_ACTION_STRUCT *prev;
} CONTROLLER_ACTION;

typedef struct CONTROLLER_STRUCT
{
	GUID guid;
	CONTROLLER_ACTION *actions;
	struct CONTROLLER_STRUCT *next;
	struct CONTROLLER_STRUCT *prev;
} CONTROLLER;

#endif
