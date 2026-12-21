/* seg288: platform library, bitmap font texture upload/release through the driver table at 0x5b9a48
   (slot 0 create texture(w, h), slot 1 upload(tex, data, ramp), slot 2 release(tex)). */
#include "nfs4.h"

#define FLD(f, off, type) (*(type *)((char *)(f) + (off)))
/* a pointer slot of the font object (SFont, symbols/types/ptr64.tsv), by PSLOT (spec R09b) */
#define FPTR(f, off, type) (*(type *)PSLOT(SFont, f, off))

/* create the texture if needed, rebuild the color ramp, upload; clears the dirty flag. Returns the driver result. */
/* 0x552b20 */
int sfont_upload_texture(void *font)
{
    unsigned char *rec;
    int ret;

    if (FPTR(font, 0x54, void *) == 0) {
        rec = FPTR(font, 0x34, unsigned char *);
        FPTR(font, 0x54, void *) = ((void *(*)(int, int))g_drv[0])(*(short *)(rec + 4), *(short *)(rec + 6));
        if (FPTR(font, 0x54, void *) == 0)
            return 0;
    }
    fontdraw_build_color_ramp(font);
    ret = ((int (*)(void *, void *, void *))g_drv[1])(FPTR(font, 0x54, void *), FPTR(font, 0x34, unsigned char *) + 0x10,
                                                      (char *)font + 0x7c);
    FLD(font, 0xbc, unsigned char) = 0;
    return ret;
}

/* 0x552b90 */
void sfont_release_texture(void *font)
{
    if (FPTR(font, 0x54, void *) == 0)
        return;
    ((void (*)(void *))g_drv[2])(FPTR(font, 0x54, void *));
    FPTR(font, 0x54, void *) = 0;
    FLD(font, 0xbc, unsigned char) = 1;
}
