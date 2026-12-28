/* at425940.c: the depth range used for the z buffer, and clearing it. Header name is ours. */
#ifndef AT425940_H
#define AT425940_H

extern void set_depth_buffer_range(float near_z, float far_z, float minimum, float maximum);
extern void clear_depth_buffer(void);
extern void clear_depth_buffer_to_z(float z);

#endif
