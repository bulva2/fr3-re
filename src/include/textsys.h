/* \modules5\graphics\pc\textsys.c: texture formats chosen for the card. Header name is ours. */
#ifndef TEXTSYS_H
#define TEXTSYS_H

extern int texture_formats[11];		/* the Direct3D format of each texture format index */

extern int initialise_texture_system(void);
extern struct D3D_TEXTURE *get_texture_d3d_texture(struct TEXTURE_STRUCT *texture);

#endif
