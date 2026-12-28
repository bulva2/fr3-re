/* objinst.c: a pool of 3D object instances. Header name is ours. */
#ifndef OBJINST_H
#define OBJINST_H

#include <inst3d.h>

extern void initialise_3d_object_instance_pool(void);
extern void reset_3d_object_instance_pool(void);
extern OBJECT_3D_INSTANCE *create_temporary_3d_object_instance(int object);

#endif
