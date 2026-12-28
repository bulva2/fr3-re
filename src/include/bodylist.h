/* bodylist.c: a list of car body models that is loaded, attached to the body database and unloaded as a set. Header name is ours. */
#ifndef BODYLIST_H
#define BODYLIST_H

#define MAX_BODY_MODELS 20
#define BODY_MODEL_NAME_LENGTH 32
#define BODY_MODEL_FILENAME_LENGTH 64

typedef struct
{
	char name[BODY_MODEL_NAME_LENGTH];
	char filename[BODY_MODEL_FILENAME_LENGTH];
	int object;
} BODY_MODEL;

typedef struct
{
	BODY_MODEL models[MAX_BODY_MODELS];
	int number_of_models;
	int state;
} BODY_MODEL_LIST;

extern void add_body_model(BODY_MODEL_LIST *list, char *filename, char *name);
extern void load_body_models(BODY_MODEL_LIST *list);
extern void unload_body_models(BODY_MODEL_LIST *list);

#endif
