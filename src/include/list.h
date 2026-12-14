/* Object 90 (src/unnamed/obj090.c): intrusive doubly linked lists; the nodes are members of the listed structures.
   Header and type names are ours. */
#ifndef LIST_H
#define LIST_H

typedef struct LIST_STRUCT LIST;

typedef struct LIST_NODE_STRUCT
{
	struct LIST_NODE_STRUCT *next;
	struct LIST_NODE_STRUCT *prev;
	LIST *list;
	void *data;
} LIST_NODE;

struct LIST_STRUCT
{
	int count;
	LIST_NODE *first;
	LIST_NODE *last;
};

extern void func_42f020(LIST *list);
extern void func_42f040(LIST_NODE *node, void *data);
extern void *func_42f060(LIST_NODE *node);
extern int func_42f070(LIST *list);
extern LIST *func_42f080(LIST_NODE *node);
extern void func_42f090(LIST *list, LIST_NODE *node, LIST_NODE *after);
extern void func_42f0d0(LIST *list, LIST_NODE *node);
extern LIST_NODE *func_42f120(LIST *list);
extern LIST_NODE *func_42f130(LIST_NODE *node);
extern LIST_NODE *func_42f140(LIST_NODE *node);
extern LIST_NODE *func_42f150(LIST *list);

#endif
