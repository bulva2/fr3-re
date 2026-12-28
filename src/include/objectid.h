/* The parts of a 3D object id (object_3d_id_number); all bits of a part set: not valid. Header name is ours. */
#ifndef OBJECTID_H
#define OBJECTID_H

typedef struct
{
	unsigned int database_id : 8;
	unsigned int database_index : 4;
	unsigned int type : 4;
	unsigned int index : 16;
} OBJECT_3D_ID_BITS;

#define OBJECT_3D_IDS_EQUAL(a, b) ((a).database_id == (b).database_id && (a).database_index == (b).database_index && \
	(a).type == (b).type && (a).index == (b).index)

#endif
