/* Texture filters for the 3D's textures (texfilter.c): xBR and HQx enlargement on the CPU, once per texture.
 * From LinkFarore's PH-PC-Recomp (runtime/include/texfilter.h, GPL-2.0-or-later), for melonDS's texture format. */
#ifndef NTR_TEXFILTER_H
#define NTR_TEXFILTER_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { TF_OFF, TF_SMOOTH, TF_XBR2, TF_XBR3, TF_XBR4, TF_HQ2, TF_HQ3, TF_HQ4, TF_COUNT };
extern const char *const k_tex_filter_names[TF_COUNT];
int texfilter_scale(int mode);   /* how many times larger the texture is made (1: not at all) */
/* in: w x h texels as melonDS decodes them (RGB6A5: 4 bytes a texel, red, green and blue 0..63, alpha 0..31);
 * hard_alpha: the DS draws this texture's transparency on / off. Out: a buffer (valid until the next call; not
 * thread safe) of *ow x *oh texels in the same form. 0: not enlarged (a mode without enlargement, a soft see-through
 * picture, or out of memory): the caller draws the texture as it is (smoothed, if it likes). */
int texfilter_run(int mode, const uint8_t *in, int w, int h, int hard_alpha, uint8_t **out, int *ow, int *oh);
#ifdef __cplusplus
}
#endif
#endif
