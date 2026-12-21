/* seg329: inverse colour map (RGB555 -> palette index) of the platform library. This is Spencer Thomas'
   "inv_cmap" (Graphics Gems II): for each palette colour a 3-level loop (cube / plane / row) walks
   outward from the colour's cell and keeps, per cell, the nearest colour. The original keeps all loop
   state in module statics (0x9eec90..0x9eed14); they are reproduced exactly (the test compares them). */
#include "nfs4.h"



/* build the inverse map: `count` palette entries (4 bytes each: b, g, r, x), 2^bits cells per axis,
   dist_tmp: scratch of (2^bits)^3 dwords, out: (2^bits)^3 bytes. Entries whose flag in 0x5c4758 is 0 are skipped. */
/* 0x55f630 */
void invcmap_build(int count, unsigned char *palette, int bits, unsigned int *dist_tmp, unsigned char *out)
{
    int nbits = 8 - bits;
    int x, half, r, g, b, rd, gd, bd;
    unsigned char *e;

    s_colormax = 1 << bits;
    x = 1 << nbits;
    s_xsqr = 1 << (2 * nbits);
    s_gstride = s_colormax;
    s_rstride = s_colormax * s_colormax;
    DAT_009eecb0 = x;
    invcmap_init_distances(dist_tmp, s_colormax);
    s_cindex = 0;
    x = DAT_009eecb0;
    if (count > 0) {
        do {
            if ((&g_used_flags)[s_cindex] != 0) {
                e = palette + s_cindex * 4;
                r = e[2];
                s_rcenter = r >> nbits;
                g = e[1];
                s_gcenter = g >> nbits;
                b = e[0];
                s_bcenter = b >> nbits;
                half = x / 2;
                rd = r - (s_rcenter * x + half);
                s_rdist = rd;
                gd = g - (s_gcenter * x + half);
                bd = b - (s_bcenter * x + half);
                s_cdist = rd * rd + gd * gd + bd * bd;
                s_crinc = ((s_rcenter + 1) * s_xsqr - r * x) * 2;
                s_cginc = ((s_gcenter + 1) * s_xsqr - g * x) * 2;
                s_cbinc = ((s_bcenter + 1) * s_xsqr - b * x) * 2;
                s_cdp = dist_tmp + s_rcenter * s_rstride + s_gcenter * s_gstride + s_bcenter;
                s_gdist = gd;
                DAT_009eecb0 = x;
                s_crgbp = out + s_rcenter * s_rstride + s_gcenter * s_gstride + s_bcenter;
                invcmap_scan_cube();
                x = DAT_009eecb0;
            }
            s_cindex++;
        } while (s_cindex < count);
    }
    DAT_009eecb0 = x;
}

/* walk the red axis up then down from the colour's cell; returns whether any cell was improved */
/* 0x55f840 */
int invcmap_scan_cube(void)
{
    int txsqr = s_xsqr * 2;
    int r, detect = 0, first = 1;

    s_rdist = s_cdist;
    s_rdp = s_cdp;
    s_rrgbp = s_crgbp;
    r = s_rcenter;
    if (r < s_colormax) {
        s_rxx = s_crinc;
        for (;;) {
            int got = invcmap_scan_plane(first);
            if (got == 0) {
                if (detect)
                    break;
            } else {
                detect = 1;
            }
            r++;
            s_rdp += s_rstride;
            s_rrgbp += s_rstride;
            s_rdist += s_rxx;
            first = 0;
            s_rxx += txsqr;
            if (!(r < s_colormax))
                break;
        }
    }
    s_rxx = s_crinc - txsqr;
    s_rdist = s_cdist - s_rxx;
    s_rdp = s_cdp - s_rstride;
    s_rrgbp = s_crgbp - s_rstride;
    r = s_rcenter - 1;
    first = 1;
    if (r < 0)
        return detect;
    for (;;) {
        int got = invcmap_scan_plane(first);
        if (got == 0) {
            if (detect)
                return detect;
        } else {
            detect = 1;
        }
        r--;
        s_rdp -= s_rstride;
        s_rrgbp -= s_rstride;
        s_rxx -= txsqr;
        s_rdist -= s_rxx;
        first = 0;
        if (!(r >= 0))
            break;
    }
    return detect;
}

/* one red plane: walk the green axis up then down; first != 0 starts a new colour */
/* 0x55f9e0 */
int invcmap_scan_plane(int first)
{
    int txsqr = s_xsqr * 2;
    int g, gxx, detect, first2, got;

    if (first) {
        s_g0 = s_gcenter;
        s_gmax = s_colormax - 1;
        s_gmin = 0;
        s_gxx0 = s_cginc;
    }
    g = s_g0;
    gxx = s_gxx0;
    s_gdist = s_rdist;
    s_gcdist = s_rdist;
    s_gdp = s_rdp;
    s_gcdp = s_rdp;
    s_grgbp = s_rrgbp;
    s_gcrgbp = s_rrgbp;
    detect = 0;
    first2 = 1;
    if (g <= s_gmax) {
        s_gxx = gxx;
        for (;;) {
            got = invcmap_scan_row(first2);
            gxx = s_gxx;
            if (got == 0) {
                if (detect)
                    break;
            } else if (!detect) {
                if (g > s_g0) {
                    s_rdp = s_gcdp;
                    s_gxx0 = gxx;
                    s_rrgbp = s_gcrgbp;
                    s_g0 = g;
                    s_rdist = s_gcdist;
                }
                detect = 1;
            }
            g++;
            s_gdp += s_gstride;
            s_gcdp += s_gstride;
            s_grgbp += s_gstride;
            s_gcrgbp += s_gstride;
            first2 = 0;
            s_gdist += gxx;
            s_gcdist += gxx;
            gxx += txsqr;
            s_gxx = gxx;
            if (!(g <= s_gmax))
                break;
        }
    }
    /* down */
    gxx = s_gxx0 - txsqr;
    g = s_g0;
    s_gdist = s_rdist - gxx;
    s_gcdist = s_gdist;
    s_gdp = s_rdp - s_gstride;
    s_gcdp = s_gdp;
    g--;
    s_grgbp = s_rrgbp - s_gstride;
    s_gxx = gxx;
    s_gcrgbp = s_grgbp;
    first2 = 1;
    if (g < s_gmin)
        return detect;
    for (;;) {
        got = invcmap_scan_row(first2);
        if (got == 0) {
            if (detect)
                return detect;
        } else if (!detect) {
            detect = 1;
            s_rdp = s_gcdp;
            gxx = s_gxx;
            s_rrgbp = s_gcrgbp;
            s_g0 = g;
            s_gxx0 = gxx;
            s_rdist = s_gcdist;
        }
        g--;
        s_gdp -= s_gstride;
        s_gcdp -= s_gstride;
        s_gcrgbp -= s_gstride;
        s_grgbp -= s_gstride;
        gxx = s_gxx - txsqr;
        s_gxx = gxx;
        s_gdist -= gxx;
        s_gcdist -= gxx;
        first2 = 0;
        if (!(g >= s_gmin))
            break;
    }
    return detect;
}

/* one green row: update the cells along the blue axis (up then down) that are nearer to the current
   colour than to the one stored; returns whether any cell was improved */
/* 0x55fca0 */
int invcmap_scan_row(int first)
{
    int txsqr = s_xsqr * 2;
    int cidx = s_cindex;
    int detect = 0, b, bmax, bmin, bxx, dist;
    unsigned int *dp;
    unsigned char *rgbp;

    if (first) {
        s_b0 = s_bcenter;
        s_bmax = s_colormax - 1;
        s_bmin = 0;
        s_bxx0 = s_cbinc;
    }
    b = s_b0;
    dist = s_gdist;
    bxx = s_bxx0;
    bmax = s_bmax;
    dp = s_gdp;
    rgbp = s_grgbp;
    if (!(b > bmax)) {
        for (;;) {
            if ((unsigned int)dist < *dp) {
                if (b > s_b0) {
                    s_gdp = dp;
                    s_grgbp = rgbp;
                    s_gdist = dist;
                    s_bxx0 = bxx;
                    s_b0 = b;
                }
                detect = 1;
                break;
            }
            b++;
            dp++;
            rgbp++;
            dist += bxx;
            bxx += txsqr;
            if (!(b <= bmax))
                break;
        }
    }
    while (!(b > bmax) && (unsigned int)dist < *dp) {
        b++;
        rgbp++;
        *dp = (unsigned int)dist;
        dp++;
        dist += bxx;
        rgbp[-1] = (unsigned char)cidx;
        bxx += txsqr;
    }
    /* down */
    bmin = s_bmin;
    b = s_b0 - 1;
    bxx = s_bxx0 - txsqr;
    dp = s_gdp - 1;
    rgbp = s_grgbp - 1;
    dist = s_gdist - bxx;
    if (!detect) {
        for (;;) {
            if (!(b >= bmin))
                break;
            if ((unsigned int)dist < *dp) {
                detect = 1;
                s_gdp = dp;
                s_grgbp = rgbp;
                s_gdist = dist;
                s_bxx0 = bxx;
                s_b0 = b;
                break;
            }
            dp--;
            rgbp--;
            bxx -= txsqr;
            b--;
            dist -= bxx;
        }
    }
    while (b >= bmin && (unsigned int)dist < *dp) {
        b--;
        rgbp--;
        bxx -= txsqr;
        *dp = (unsigned int)dist;
        rgbp[1] = (unsigned char)cidx;
        dp--;
        dist -= bxx;
    }
    return detect;
}

/* fill n*n*n dwords with 0xffffffff */
/* 0x55fe30 */
void invcmap_init_distances(unsigned int *tbl, int n)
{
    int cnt = n * n * n;

    while (cnt > 0) {
        cnt--;
        *tbl++ = 0xffffffffu;
    }
}

/* free the global inverse map */
/* 0x55fe60 */
void invcmap_free_global(void)
{
    if (g_invmap != NULL) {
        mem_free(g_invmap);
        g_invmap = NULL;
    }
}

/* allocate the 32 KB table and the 128 KB scratch, build for 256 colours / 5 bits, free the scratch.
   (When the second allocation fails the first one is leaked: original behaviour.) */
/* 0x55fe80 */
unsigned char *invcmap_create(unsigned char *palette)
{
    unsigned char *tbl, *tmp;

    tbl = mem_alloc("inversetbl", 0x8000, g_heap_default_flags);
    if (tbl == NULL)
        return NULL;
    tmp = mem_alloc("inversetmp", 0x20000, g_heap_default_flags);
    if (tmp == NULL)
        return NULL;
    invcmap_build(256, palette, 5, (unsigned int *)tmp, tbl);
    mem_free(tmp);
    return tbl;
}

/* 6-bit palette (3 bytes/entry) -> 8-bit BGRA temp, then invcmap_create (result ignored by the caller) */
/* 0x55ff00 */
void invcmap_create_from_palette_a(unsigned char *src)
{
    unsigned char tmp[1024];

    pal_6bit_to_8bit_bgra(256, src, tmp);
    invcmap_create(tmp);
}

/* 0x55ff30 */
void invcmap_create_from_palette_b(unsigned char *src)
{
    unsigned char tmp[1024];

    pal_rgb_to_bgra(256, src, tmp);
    invcmap_create(tmp);
}

/* free the global map, fetch the current 256-colour palette and rebuild; returns 1 on success */
/* 0x55ff60 */
int invcmap_rebuild_global(void)
{
    unsigned int pal[256];

    invcmap_free_global();
    vid_get_palette_rgba(0, 256, pal);
    g_invmap = invcmap_create((unsigned char *)pal);
    return g_invmap != NULL ? 1 : 0;
}
