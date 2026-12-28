/* \modules5\3d\3djoint.c: the joints of animated 3d objects: a scene's hierarchy of joints and their keyframe animations give each
   instance its joint matrices. Header name is ours. */
#ifndef _3DJOINT_H
#define _3DJOINT_H

#include <3dobjdb.h>
#include <inst3d.h>
#include <vector.h>

extern int get_object_3d_scene_has_joints(object_3d_id_number scene_id);
extern float get_object_3d_scene_joint_animation_length(object_3d_id_number scene_id);
extern void set_scene_3d_joint_bind_pose(OBJECT_3D_SCENE_JOINT *joint);
extern void set_object_3d_instance_joint_information(OBJECT_3D_INSTANCE *instance, float t);
extern void get_4d_matrix_from_rotation_order(VIEWPOINT *m, int rotation_order, float heading, float pitch, float roll, float x, float y, float z);

#endif
