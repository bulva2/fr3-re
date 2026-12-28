/* \modules5\3d\pc\3dflares.c: the list the flares of a view are put into. Header name is ours. */
#ifndef FLARELST_H
#define FLARELST_H

typedef struct FLARE_LIST FLARE_LIST;

extern FLARE_LIST *get_3d_flare_list(void);
extern void set_current_3d_flare_list(FLARE_LIST *list);

#endif
