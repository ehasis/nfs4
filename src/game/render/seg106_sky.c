/* seg106: sky rendering (sky_*): config loading, textures, horizon/sun/cloud drawing. */
#include "nfs4.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

/* Win32 imports go through the game's import table */
typedef unsigned int (__stdcall *gpps_fn)(const char *, const char *, const char *, char *, unsigned int, const char *);
typedef void (__stdcall *getlocaltime_fn)(void *);
#define IAT_GetPrivateProfileStringA (*(gpps_fn *)&DAT_0058f594)
#include "sdl_plat.h"
#define IAT_GetLocalTime             sdlp_local_time        /* the platform's clock (spec R03 T05) */

#define SKY_INI_FILE   ((char *)&DAT_00825830)     /* path of the track's sky ini */

/* unnamed globals used by several functions */

/* render arena cursor and base (data block), read as pointers */
#define ARENA_CUR      (*(char **)&g_arena_cursor)
#define ARENA_BASE     (*(char **)&g_node_base)
/* 17 pointers to the texture records of the cloud-bank ring (0x7c8adc, filled by sky_finish_setup) */
#define RING_TEX       ((char **)&DAT_007c8adc)
/* the packets built here are RPoly nodes of the render arena (option B of spec R09b, D33, as seg059 reads them): the
   header pointers (next +0, vertices +8..+0x14, texture +0x18) through PSLOT of RPoly, the body (+0x20 on: uv, the
   embedded vertices at +0x40..+0xa0) shifted by RP_SHIFT (0 on i686, 0x30 on x86-64 with the layout). RP_BODY(o) is
   the place of the body byte of i686 offset o, RP_SIZE(n) the arena step of a record of i686 size n (32-aligned), and
   RP_NODE(n) the size asked of rframe_alloc_node (which rounds it to 32 itself). In the type 5 nodes (state) the
   words 2 and 3 are the state and its value, int, as seg059 render_cmd_setstate reads them. */
#define RP_SHIFT       (PSIZE(RPoly) - 0x20)
#define RP_BODY(o)     ((o) + RP_SHIFT)
#define RP_SIZE(n)     (((n) + RP_SHIFT + 0x1f) & ~0x1f)
#define RP_NODE(n)     ((n) + RP_SHIFT)

/* read one ini key of the sky file; nonzero when the key exists */
static int sky_ini_get(const char *section, const char *key, char *buf)
{
    return INI_STR_IAT(section, key, "", buf, 0x100, SKY_INI_FILE) != 0;
}

#define RD(sec, key, fmt, addr) \
    do { if (sky_ini_get(sec, key, buf)) sscanf(buf, fmt, ((void *)(addr))); } while (0)

/* "[r,g,b]" into three bytes; sscanf receives the byte at +2 first (BGR layout) */
#define RD3(sec, key, a2, a1, a0) \
    do { if (sky_ini_get(sec, key, buf)) { \
        unsigned int c2 = (*(unsigned char *)(a2)), c1 = (*(unsigned char *)(a1)), c0 = (*(unsigned char *)(a0)); \
        sscanf(buf, "[%d,%d,%d]", &c2, &c1, &c0); \
        (*(unsigned char *)(a2)) = (unsigned char)c2; (*(unsigned char *)(a1)) = (unsigned char)c1; \
        (*(unsigned char *)(a0)) = (unsigned char)c0; } } while (0)

/* clamp helpers matching the original's compare/branch shapes */
static int clamp_node_idx(int v)        /* [0, track_node_count-1] */
{
    int r;
    if (v < 0) return 0;
    r = g_track_node_count - 1;
    if (v <= r) r = v;
    return r;
}
static int clamp_pct(int v)             /* [0, 100] */
{
    if (v < 0) return 0;
    if (v < 0x65) return v;
    return 100;
}
static float clamp_unit_f(float v, float hi)   /* NaN and negatives -> 0, above hi -> hi */
{
    if ((*(unsigned int *)&v & 0x7fffffff) > 0x7f800000)    /* NaN: the original's fcom/sahf sends it to 0 */
        return 0.0f;
    if (v >= 0.0f) {
        if (v > hi) return hi;
        return v;
    }
    return 0.0f;
}

/* read the track's sky/weather/fog/light ini (Tr.ini, TrW.ini, TrN.ini, TrNW.ini) */
/* 0x4c70a0 */
void sky_load_config(void)
{
    char buf[256], sec[256];
    unsigned short st[8];       /* SYSTEMTIME: wMonth = st[1], wDay = st[3] */
    const char *name;
    int i, v, v2;
    int var_clamp;

    if (g_opt_mir == 0)
        name = g_opt_dir == 0 ? "Tr.ini" : "TrW.ini";
    else
        name = g_opt_dir == 0 ? "TrN.ini" : "TrNW.ini";
    strcpy(SKY_INI_FILE, world_make_track_file_path((char *)name));

    RD("strip", "hrzShouldDrawBlack", "%d", (uintptr_t)&DAT_007c84a0);
    RD("strip", "hrzMirror", "%d", (uintptr_t)&DAT_007c84a4);
    RD("strip", "hrzHasPMX", "%d", (uintptr_t)&DAT_007c84a8);
    RD("strip", "hrzBottomYOff", "%f", (uintptr_t)&DAT_007c84ac);
    RD("strip", "hrzGouraudHeight", "%f", (uintptr_t)&DAT_007c84b0);
    RD("strip", "hrzGouraudMiddle", "%f", (uintptr_t)&DAT_007c84b4);
    RD("strip", "hrzPmxTop", "%f", (uintptr_t)&DAT_007c84b8);
    RD("strip", "hrzPmxBottom", "%f", (uintptr_t)&DAT_007c84bc);
    RD3("strip", "hrzSunColor", (uintptr_t)&DAT_007c84c2, (uintptr_t)&DAT_007c84c1, (uintptr_t)&DAT_007c84c0);
    RD3("strip", "hrzOppositeSunColor", (uintptr_t)&DAT_007c84c6, (uintptr_t)&DAT_007c84c5, (uintptr_t)&DAT_007c84c4);
    RD3("strip", "hrzEarthTopColor", (uintptr_t)&DAT_007c8512, (uintptr_t)&DAT_007c8511, (uintptr_t)&DAT_007c8510);
    RD3("strip", "hrzEarthBotColor", (uintptr_t)&DAT_007c8516, (uintptr_t)&DAT_007c8515, (uintptr_t)&DAT_007c8514);
    RD3("strip", "hrzSkyTopColor", (uintptr_t)&DAT_007c84ca, (uintptr_t)&DAT_007c84c9, (uintptr_t)&DAT_007c84c8);
    RD("strip", "hrzfRadius", "%f", (uintptr_t)&DAT_007c8518);
    RD("strip", "hrzAngle", "%f", (uintptr_t)&DAT_007c857c);

    DAT_007c8aac = DAT_007c857c;
    DAT_007c8ab0 = 0.125f;

    RD("clouds", "cloudType", "%d", (uintptr_t)&DAT_007c8580);
    RD("clouds", "cloudBright", "%d", (uintptr_t)&DAT_007c8584);
    RD("clouds", "cloudVariance", "%d", (uintptr_t)&DAT_007c858c);
    RD("clouds", "cloudNimbus", "%f", (uintptr_t)&DAT_007c8588);
    RD("clouds", "cloudFog", "%d", (uintptr_t)&DAT_007c8590);
    RD("clouds", "cloudVisualHeight", "%d", (uintptr_t)&DAT_007c8594);
    RD("clouds", "windSpeed", "%d", (uintptr_t)&DAT_007c85d8);
    RD("clouds", "windDir", "%d", (uintptr_t)&DAT_007c85dc);
    RD("clouds", "cloudYOffset", "%f", (uintptr_t)&DAT_007c85b8);
    RD("clouds", "cloudHeight", "%f", (uintptr_t)&DAT_007c85bc);
    RD("clouds", "cloudUscale", "%f", (uintptr_t)&DAT_007c85d0);
    RD("clouds", "cloudVscale", "%f", (uintptr_t)&DAT_007c85d4);

    if (DAT_007c8580 < 0) DAT_007c8580 = 0;
    else if (2 < DAT_007c8580) DAT_007c8580 = 2;
    if (DAT_007c8584 < 0) DAT_007c8584 = 0;
    else if (0xff < DAT_007c8584) DAT_007c8584 = 0xff;
    if (DAT_007c858c < 0) {
        var_clamp = 0;
    } else {
        var_clamp = DAT_007c8584;
        if (DAT_007c858c <= DAT_007c8584)
            var_clamp = DAT_007c858c;
    }
    DAT_007c8588 = clamp_unit_f(DAT_007c8588, 1.0f);
    if (DAT_007c8590 < 0) DAT_007c8590 = 0;
    else if (1 < DAT_007c8590) DAT_007c8590 = 1;
    if (DAT_007c8594 < 1) DAT_007c8594 = 0;
    if (DAT_007c85d8 < 1) DAT_007c85d8 = 0;
    if (DAT_007c85dc < 0) DAT_007c85dc = 0;
    else if (0x168 < DAT_007c85dc) DAT_007c85dc = 0x168;
    DAT_007c858c = var_clamp;

    RD("lightning", "lightningChance", "%d", (uintptr_t)&g_sky_lightning_chance);
    RD("lightning", "lightningOffTicks", "%d", (uintptr_t)&g_sky_lightning_interval);
    if (g_sky_lightning_chance < 0) g_sky_lightning_chance = 0;
    else if (100 < g_sky_lightning_chance) g_sky_lightning_chance = 100;

    RD3("fog", "fogColor", (uintptr_t)&DAT_007c85ee, (uintptr_t)&DAT_007c85ed, (uintptr_t)&DAT_007c85ec);
    RD("fog", "fogDensity", "%d", (uintptr_t)&DAT_007c85f0);
    RD("fog", "fogHorizon", "%f", (uintptr_t)&DAT_007c85e8);
    RD("fog", "fogNumRegions", "%d", (uintptr_t)&DAT_007c85f4);
    if (DAT_007c85f0 < 0) DAT_007c85f0 = 0;
    else if (100 < DAT_007c85f0) DAT_007c85f0 = 100;
    DAT_007c85e8 = clamp_unit_f(DAT_007c85e8, 1.0f);
    if (DAT_007c85f4 < 0) DAT_007c85f4 = 0;
    else if (0x1f < DAT_007c85f4) DAT_007c85f4 = 0x1f;

    /* fog regions: 9 dwords each at 0x7c85f8: start/center/end color, density, slice */
    if (DAT_007c85f4 != 0) {
        for (i = 0; i < DAT_007c85f4; i++) {
            char *rb = (char *)&DAT_007c85f8 + i * 0x24;
            sprintf(sec, "fog region %d", i);
            if (sky_ini_get(sec, "startSlice", buf)) sscanf(buf, "%d", ((void *)(rb + 0x18)));
            RD3(sec, "s_color", rb + 2, rb + 1, rb + 0);
            if (sky_ini_get(sec, "s_density", buf)) sscanf(buf, "%d", ((void *)(rb + 0xc)));
            (*(int *)(rb + 0x18)) = clamp_node_idx((*(int *)(rb + 0x18)));
            (*(int *)(rb + 0xc)) = clamp_pct((*(int *)(rb + 0xc)));
            if (sky_ini_get(sec, "centerSlice", buf)) sscanf(buf, "%d", ((void *)(rb + 0x1c)));
            RD3(sec, "c_color", rb + 6, rb + 5, rb + 4);
            if (sky_ini_get(sec, "c_density", buf)) sscanf(buf, "%d", ((void *)(rb + 0x10)));
            if ((*(int *)(rb + 0x1c)) < (*(int *)(rb + 0x18))) {
                v = (*(int *)(rb + 0x18));
            } else {
                v = g_track_node_count - 1;
                if ((*(int *)(rb + 0x1c)) <= v) v = (*(int *)(rb + 0x1c));
            }
            (*(int *)(rb + 0x1c)) = v;
            (*(int *)(rb + 0x10)) = clamp_pct((*(int *)(rb + 0x10)));
            if (sky_ini_get(sec, "endSlice", buf)) sscanf(buf, "%d", ((void *)(rb + 0x20)));
            RD3(sec, "e_color", rb + 10, rb + 9, rb + 8);
            if (sky_ini_get(sec, "e_density", buf)) sscanf(buf, "%d", ((void *)(rb + 0x14)));
            if ((*(int *)(rb + 0x20)) < (*(int *)(rb + 0x1c))) {
                v = (*(int *)(rb + 0x1c));
            } else {
                v = g_track_node_count - 1;
                if ((*(int *)(rb + 0x20)) <= v) v = (*(int *)(rb + 0x20));
            }
            (*(int *)(rb + 0x20)) = v;
            (*(int *)(rb + 0x14)) = clamp_pct((*(int *)(rb + 0x14)));
        }
    }

    RD("weather", "type", "%d", (uintptr_t)&g_weather_id);
    RD("weather", "startSlice", "%d", (uintptr_t)&w_zone_a);
    RD("weather", "endSlice", "%d", (uintptr_t)&w_zone_b);
    RD("weather", "fade", "%d", (uintptr_t)&w_zone_c);
    RD("weather", "stayTimeOn", "%d", (uintptr_t)&w_fade_a);
    RD("weather", "fadeTimeOff", "%d", (uintptr_t)&w_fade_b);
    RD("weather", "stayTimeOff", "%d", (uintptr_t)&w_fade_c);
    RD("weather", "fadeTimeOn", "%d", (uintptr_t)&w_fade_d);
    RD("weather", "denstiy", "%d", (uintptr_t)&g_weather_pct);      /* sic */
    if (g_weather_id < 0) g_weather_id = 0;
    else if (2 < g_weather_id) g_weather_id = 2;
    v = clamp_node_idx(w_zone_a);
    v2 = clamp_node_idx(w_zone_b);
    if (g_weather_pct < 0) g_weather_pct = 0;
    else if (100 < g_weather_pct) g_weather_pct = 100;
    w_zone_a = v;
    w_zone_b = v2;

    RD("light", "AmbientRed", "%d", (uintptr_t)&DAT_005ba2f0);
    RD("light", "AmbientGreen", "%d", (uintptr_t)&DAT_005ba2f4);
    RD("light", "AmbientBlue", "%d", (uintptr_t)&DAT_005ba2f8);
    RD("light", "lightTheta", "%f", (uintptr_t)&DAT_007c8aac);
    RD("light", "lightRho", "%f", (uintptr_t)&DAT_007c8ab0);
    if (sky_ini_get("light", "carshadow", buf)) {
        unsigned int c3 = DAT_005bec6b, c2 = DAT_005bec6a;
        unsigned int c1 = DAT_005bec69, c0 = DAT_005bec68;
        sscanf(buf, "[%d,%d,%d,%d]", &c3, &c2, &c1, &c0);
        DAT_005bec6b = (unsigned char)c3; DAT_005bec6a = (unsigned char)c2;
        DAT_005bec69 = (unsigned char)c1; DAT_005bec68 = (unsigned char)c0;
    }
    if (DAT_005ba2f0 < 0) DAT_005ba2f0 = 0;
    else if (200 < DAT_005ba2f0) DAT_005ba2f0 = 200;
    if (DAT_005ba2f4 < 0) DAT_005ba2f4 = 0;
    else if (200 < DAT_005ba2f4) DAT_005ba2f4 = 200;
    if (DAT_005ba2f8 < 0) DAT_005ba2f8 = 0;
    else if (200 < DAT_005ba2f8) DAT_005ba2f8 = 200;
    DAT_007c8ab0 = clamp_unit_f(DAT_007c8ab0, DAT_005994c3);

    RD("special", "meteor", "%d", (uintptr_t)&DAT_007c8abc);
    RD3("special", "flare", (uintptr_t)&DAT_007c8ac2, (uintptr_t)&DAT_007c8ac1, (uintptr_t)&DAT_007c8ac0);
    RD("special", "fireworks", "%d", (uintptr_t)&DAT_007c8ab4);
    RD("special", "fireworksAngle", "%f", (uintptr_t)&DAT_007c8ab8);

    IAT_GetLocalTime(st);
    if (g_opt_mir != 0 && g_opt_dir == 0) {
        if (st[1] == 12 && st[3] == 31) DAT_007c8ab4 = 15;
        if (g_lang == 0) {
            if (st[1] == 7 && st[3] == 4) DAT_007c8ab4 = 15;
            if (st[1] == 7 && st[3] == 1) DAT_007c8ab4 = 15;
        }
        if (g_track == 4 && st[1] == 7 && st[3] == 14) DAT_007c8ab4 = 15;
        if (g_track == 5 && st[1] == 5 && st[3] == 1) DAT_007c8ab4 = 15;
        if (g_track == 1 && st[1] == 10 && st[3] == 1) DAT_007c8ab4 = 15;
        if (g_lang == 3) {
            if (st[1] == 9 && st[3] == 24) DAT_007c8ab4 = 15;
            if (st[1] == 5 && st[3] == 5) DAT_007c8ab4 = 15;
        }
        if (g_lang == 5 && st[1] == 6 && st[3] == 21) DAT_007c8ab4 = 15;
    }
    if (DAT_007c8abc < 0) DAT_007c8abc = 0;
    else if (100 < DAT_007c8abc) DAT_007c8abc = 100;
    if (DAT_007c8ab4 < 1) DAT_007c8ab4 = 0;
    DAT_007c8ab8 = clamp_unit_f(DAT_007c8ab8, 1.0f);

    RD("sun", "hasSun", "%d", (uintptr_t)&g_sky_sun_loaded);
    RD("sun", "angleTheta", "%f", (uintptr_t)&DAT_007c8aa4);
    RD("sun", "angleRho", "%f", (uintptr_t)&DAT_007c8aa8);
    RD("sun", "radius", "%f", (uintptr_t)&DAT_007c8a94);
    RD("sun", "rotates", "%d", (uintptr_t)&DAT_007c8a98);
    RD("sun", "additive", "%d", (uintptr_t)&DAT_007c8a9c);
    RD("sun", "inFront", "%d", (uintptr_t)&g_sky_sun_in_front);
    glow_load_table_from_ini();
}

/* 0x4c8ec0 */
void sky_noop_a(void)
{
}

/* load the 8 cloud textures "H" + D/N + C/W + index into 12-byte slots at 0x7c851c */
/* 0x4c8ed0 */
int sky_load_cloud_textures(void *archive)
{
    char name[256], tag[256];
    int i;

    for (i = 0; i < 8; i++) {
        memclear((char *)&DAT_007c851c + i * 12, 12);
        if (DAT_007c84a8 != 0) {
            strcpy(tag, "H");
            strcat(tag, g_opt_mir == 0 ? "D" : "N");
            strcat(tag, g_opt_dir == 0 ? "C" : "W");
            sprintf(name, "%s%d", tag, i);
            if (fsh_find_entry_by_tag_b(archive, (int *)name) == 0)
                DAT_007c84a8 = 0;
            else
                texture_load_named_texture(archive, name, 0x40, (char *)&DAT_007c851c + i * 12, 0);
        }
    }
    return 7;       /* the original leaves the last loop index in EAX */
}

/* read the sun's angles (A, B), radius (R) and ROTATE/NOADD/INFRONT flags from the sun chunk text,
   derive the sun vectors and load its texture */
/* 0x4c9050 */
void sky_load_sun_texture(void *archive, unsigned int *name)
{
    char text[256];
    char *chunk, *p, *q;
    unsigned int *entry;
    int radius;

    entry = (unsigned int *)(fsh_find_entry_by_tag_b(archive, (int *)name));
    if (entry == 0) {
        g_sky_sun_loaded = 0;
        return;
    }
    chunk = (char *)fsh_find_chunk_6f(entry);
    if (chunk == NULL && g_sky_sun_loaded == 0)
        return;
    if (chunk != NULL && g_sky_sun_loaded == 0) {
        unsigned char *ctype = &g_ctype_tbl;

        strcpy(text, chunk);
        p = strstr(text, "A");
        if (p == NULL) return;
        p++;
        for (q = p; *q != 0 && (ctype[(unsigned char)(*q + 1)] & 0x20); q++) ;
        *q = 0;
        DAT_007c8aa4 = (float)atoi(p) * DAT_005994f3;

        strcpy(text, chunk);
        p = strstr(text, "B");
        if (p == NULL) return;
        p++;
        for (q = p; *q != 0 && (ctype[(unsigned char)(*q + 1)] & 0x20); q++) ;
        *q = 0;
        DAT_007c8aa8 = (float)atoi(p) * DAT_005994f3;

        strcpy(text, chunk);
        p = strstr(text, "R");
        if (p == NULL) return;
        p++;
        for (q = p; *q != 0 && (ctype[(unsigned char)(*q + 1)] & 0x20); q++) ;
        *q = 0;
        radius = atoi(p);

        DAT_007c8a98 = strstr(chunk, "ROTATE") != NULL;
        DAT_007c8a9c = strstr(chunk, "NOADD") == NULL;
        g_sky_sun_in_front = strstr(chunk, "INFRONT") != NULL;
        DAT_007c8a94 = (float)radius * DAT_005994f7;
    }
    DAT_007c8a7c = cos_rev(DAT_007c8aa4) * DAT_005994fb;
    DAT_007c8a80 = cos_rev(DAT_007c8aa8) * DAT_005994fb;
    DAT_007c8a84 = sin_rev(DAT_007c8aa4) * DAT_005994fb;
    DAT_007c8a88 = cos_rev(DAT_007c8aa4) * DAT_005994fb;
    DAT_007c8a8c = cos_rev((float)(DAT_007c8aa8 + DAT_00599503)) * DAT_005994fb;
    DAT_007c8a90 = sin_rev(DAT_007c8aa4) * DAT_005994fb;
    texture_load_named_texture(archive, (char *)name, 0x80, (void *)&DAT_007c8ad0, 7);
    g_sky_sun_loaded = 1;
}

/* open sky.qfs and load the cloud, horizon and sun textures for the current time/weather */
/* 0x4c93b0 */
void sky_load_textures(void)
{
    unsigned char *fsh;
    int cloud_size = 0x40, flags;
    const char *cld, *chr, *sun;

    fsh = file_load_unpacked(world_make_track_file_path("sky.qfs"), 0);
    if (fsh == NULL)
        return;
    sky_load_cloud_textures(fsh);
    if (DAT_007c84a8 == 0)
        cloud_size = 0x80;
    main_poll_load_abort();
    flags = (g_render_flags & 1) ? 4 : 7;
    if (g_opt_mir != 0) {
        if (g_opt_dir != 0) { cld = "CLWN"; chr = "CHNW"; sun = "SNNW"; }
        else                         { cld = "CLDN"; chr = "CHRN"; sun = "SUNN"; }
    } else {
        if (g_opt_dir != 0) { cld = "CLWD"; chr = "CHRW"; sun = "SUNW"; }
        else                         { cld = "CLDD"; chr = "CHRD"; sun = "SUND"; }
    }
    texture_load_named_texture(fsh, (char *)cld, cloud_size, (void *)&DAT_007c85ac, 7);
    texture_load_named_texture(fsh, (char *)chr, 0x80, (void *)&DAT_007c8ac4, flags);
    sky_load_sun_texture(fsh, (unsigned int *)sun);
    (*(void * *)&DAT_008aa39c) = (void *)&DAT_007c8ac4;
    main_poll_load_abort();
    mem_free(fsh);
    main_poll_load_abort();
}

/* build the 13x13 cloud grid: positions, UVs, random heights smoothed over 20 passes, then bake the
   heights into the vertex y and the vertex gray level (uv[2]) */
/* 0x4c95a0 */
int sky_init_cloud_grid(void)
{
    float h[13][13];
    float *pos, *uv;
    CC_F32 float v, t, s, sgn, sum, cnt, base;
    CC_F32 float avg;
    CC_F32 float nv, hm, res;
    int x, y, it, dx, dy, r;
    unsigned char b;

    for (y = 0; y < 13; y++) {
        for (x = 0; x < 13; x++) {
            pos = (float *)((char *)&DAT_007c8b68 + x * 0x9c + y * 0xc);
            uv = (float *)((char *)&DAT_007c9354 + x * 0x9c + y * 0xc);
            pos[0] = (float)(x * 0x1c20000 - 0xbb80000) * DAT_0059954f;
            pos[2] = (float)(y * 0x1c20000 - 0xbb80000) * DAT_0059954f;
            uv[0] = (float)x * (*(float *)&DAT_007c85d0);
            uv[1] = (float)y * (*(float *)&DAT_007c85d4);
            if (DAT_007c858c != 0)
                r = DAT_007c8584 - (int)(rand_step() % (unsigned int)DAT_007c858c);
            else
                r = DAT_007c8584;
            h[x][y] = (float)r;
            sky_set_cloud_vert_height(pos);
        }
    }
    /* heights -> (|h + k1| * k2 style) remap */
    for (y = 0; y < 13; y++) {
        for (x = 0; x < 13; x++) {
            v = (h[x][y] + DAT_00599553) * DAT_00599557;
            sgn = (0.0f <= v) ? 1.0f : -1.0f;
            v = math_fpass(v * sgn) * sgn;
            v = (1.0f + v) * DAT_0059955b;
            v = v * DAT_0059955f;
            h[x][y] = v;
        }
    }
    /* 20 smoothing passes over the 5x5 neighbourhood */
    for (it = 0; it < 20; it++) {
        for (y = 0; y < 13; y++) {
            for (x = 0; x < 13; x++) {
                sum = 0.0f;
                cnt = 0.0f;
                base = h[x][y];
                for (dy = -2; dy <= 2; dy++) {
                    for (dx = -2; dx <= 2; dx++) {
                        if (dy == 0 && dx == 0) continue;
                        if (x + dx < 0 || y + dy < 0 || x + dx >= 13 || y + dy >= 13) continue;
                        if (0.0f >= h[x + dx][y + dy] + DAT_00599553)
                            t = -(h[x + dx][y + dy] + DAT_00599553);
                        else
                            t = h[x + dx][y + dy] + DAT_00599553;
                        s = (float)(t * DAT_00599563);
                        s = s * s;
                        sum = (h[x + dx][y + dy] - base) * 1.0f * s + sum;
                        cnt = 1.0f + cnt;
                    }
                }
                avg = sum / cnt;
                if ((*(unsigned int *)&avg & 0x7fffffff) == 0)
                    continue;
                nv = avg * DAT_0059955b + h[x][y];
                hm = (float)DAT_007c8584;
                res = (hm >= nv) ? nv : hm;
                if (0.0f > res)
                    res = 0.0f;
                h[x][y] = res;
            }
        }
    }
    /* bake: vertex y dips by the height, gray level = height byte */
    for (y = 0; y < 13; y++) {
        for (x = 0; x < 13; x++) {
            pos = (float *)((char *)&DAT_007c8b68 + x * 0x9c + y * 0xc);
            uv = (float *)((char *)&DAT_007c9354 + x * 0x9c + y * 0xc);
            b = (unsigned char)(int)h[x][y];
            pos[1] = pos[1] - h[x][y] * DAT_0059956b * (DAT_007c85bc * DAT_00599573 * DAT_007c8588);
            *(unsigned int *)&uv[2] = ((unsigned int)b << 24) | ((unsigned int)b << 16) | ((unsigned int)b << 8) | b;
        }
    }
    return 12;
}

/* derive the sun vectors, scroll/wind/fog-timing values, the horizon gradient tables and the
   per-ring cloud texture aspect ratios */
/* 0x4c9c30 */
void sky_finish_setup(void)
{
    float m[9], m2[9];
    CC_F32 float wind_ang, wind_spd;
    int h[17], hmax, i, step;
    int dr, dg, db, vr, vg, vb, r, g, b;
    unsigned char *tbl;

    if (g_sky_sun_loaded != 0) {
        DAT_007c8a7c = cos_rev(DAT_007c8aa4) * DAT_0059957b;
        DAT_007c8a80 = cos_rev(DAT_007c8aa8) * DAT_0059957b;
        DAT_007c8a84 = sin_rev(DAT_007c8aa4) * DAT_0059957b;
        DAT_007c8a88 = cos_rev(DAT_007c8aa4) * DAT_0059957b;
        DAT_007c8a8c = cos_rev((float)(DAT_007c8aa8 + DAT_00599583)) * DAT_0059957b;
        DAT_007c8a90 = sin_rev(DAT_007c8aa4) * DAT_0059957b;
    }
    if (DAT_007c8594 != 0)
        DAT_007c8598 = 1.0f / (float)DAT_007c8594;
    if (DAT_007c8584 < DAT_007c858c)
        DAT_007c858c = DAT_007c8584;
    if ((DAT_007c85d0 & 0x7fffffff) == 0)
        DAT_007c85d0 = 0x3f800000;
    if ((DAT_007c85d4 & 0x7fffffff) == 0)
        DAT_007c85d4 = 0x3f800000;
    /* wrap the cloud scroll offset into 0..1 */
    while (0.0f > DAT_007c857c)
        DAT_007c857c = 1.0f + DAT_007c857c;
    while ((*(int *)&DAT_007c857c) > 0x3f800000)
        DAT_007c857c = DAT_007c857c + DAT_0059958b;
    wind_ang = (float)(DAT_007c85dc * DAT_00599593);
    wind_spd = (float)(DAT_007c85d8 * DAT_0059959b);
    DAT_007c859c = cos_rev(wind_ang) * wind_spd;
    DAT_007c85a0 = sin_rev(wind_ang) * wind_spd;
    w_fade_b = w_fade_b + w_fade_a;
    w_fade_c = w_fade_c + w_fade_b;
    w_fade_d = w_fade_d + w_fade_c;
    mat3_make_rot_y(m, DAT_007c8aac);
    mat3_rotate_x(m, -DAT_007c8ab0, m2);
    memcpy(&g_light_vec, m2 + 6, 12);

    /* 8-step gradient from hrzSunColor to hrzOppositeSunColor, mirrored into the second half */
    step = 0x10000 / 8;
    dr = (DAT_007c84c6 - DAT_007c84c2) * step;
    dg = (DAT_007c84c5 - DAT_007c84c1) * step;
    db = (DAT_007c84c4 - DAT_007c84c0) * step;
    vr = DAT_007c84c2 << 16;
    vg = DAT_007c84c1 << 16;
    vb = DAT_007c84c0 << 16;
    for (i = 0; i < 8; i++) {
        r = vr / 65536;
        g = vg / 65536;
        b = vb / 65536;
        (*(unsigned char *)((char *)&DAT_007c84ce + i * 4)) = (unsigned char)r;
        (*(unsigned char *)((char *)&DAT_007c84cd + i * 4)) = (unsigned char)g;
        (*(unsigned char *)((char *)&DAT_007c84cc + i * 4)) = (unsigned char)b;
        (*(unsigned char *)((char *)&DAT_007c84ca + (16 - i) * 4)) = (unsigned char)r;
        (*(unsigned char *)((char *)&DAT_007c84c9 + (16 - i) * 4)) = (unsigned char)g;
        (*(unsigned char *)((char *)&DAT_007c84c8 + (16 - i) * 4)) = (unsigned char)b;
        vr += dr;
        vg += dg;
        vb += db;
    }
    DAT_007c850c = DAT_007c84cc;
    tbl = &g_bg_b;
    if (DAT_007c84a0 == 0) {
        tbl[2] = DAT_007c84ca;
        tbl[1] = DAT_007c84c9;
        tbl[3] = 0xff;
        tbl[0] = DAT_007c84c8;
    } else {
        tbl[2] = 0;
        tbl[1] = 0;
        tbl[0] = 0;
        tbl[3] = 0;
    }

    main_poll_load_abort();
    hmax = 1;
    h[16] = 0;      /* never filled: the original reads a stack slot that holds 0.0f here */
    for (i = 0; i < 0x10; i++) {
        char *tex;

        main_poll_load_abort();
        if (DAT_007c84a4 == 0 || i < 8)
            tex = (char *)&DAT_007c851c + (i % 8) * 12;
        else
            tex = (char *)&DAT_007c851c + ((0xf - i) % 8) * 12;
        RING_TEX[i] = tex;
        h[i] = *(unsigned short *)(tex + 2);
        if (h[i] > hmax)
            hmax = h[i];
    }
    for (i = 0; i < 0x11; i++) {
        main_poll_load_abort();
        (*(float *)((char *)&DAT_007c8b20 + i * 4)) = (float)h[i] / (float)hmax;
    }
}

/* reset the sky state blocks and load config, textures, setup and the cloud grid */
/* 0x4ca100 */
void sky_init(void)
{
    memclear((void *)&DAT_007c84a0, 0x624);
    memclear((void *)&DAT_007c8ac4, 0xc);
    memclear((void *)&DAT_007c8ad0, 0xc);
    memclear(NFS4_BLK(DAT_007c8adc), 0x44); DATA_CLEARED(NFS4_BLK(DAT_007c8adc), 0x44);
    memclear((void *)&g_weather_id, 4);
    g_weather_pct = 100;
    sky_load_config();
    sky_load_textures();
    sky_finish_setup();
    sky_init_cloud_grid();
}

/* 0x4ca170 */
void sky_unload(void)
{
    render_setstate(0x15, 0);
}

/* 32-byte vertex passed by value (position, color at +0x10, uv at +0x18) */
typedef struct SkyVtx { unsigned int d[8]; } SkyVtx;

/* fill a 0xc0-byte quad packet from four by-value vertices and four colors (alpha forced to 0xff) */
/* 0x4ca190 */
void sky_init_quad(char *pkt, SkyVtx v0, SkyVtx v1, SkyVtx v2, SkyVtx v3,
                   unsigned int c0, unsigned int c1, unsigned int c2, unsigned int c3, int flag)
{
    char *p = pkt;
    SkyVtx *q0 = (SkyVtx *)(p + RP_BODY(0x40)), *q1 = (SkyVtx *)(p + RP_BODY(0x60));
    SkyVtx *q2 = (SkyVtx *)(p + RP_BODY(0x80)), *q3 = (SkyVtx *)(p + RP_BODY(0xa0));

    *(short *)(p + 4) = 0;
    *(short *)(p + 6) = 0;
    *(void **)PSLOT(RPoly, p, 0x18) = 0;
    *(SkyVtx **)PSLOT(RPoly, p, 0x8) = q0;
    *(SkyVtx **)PSLOT(RPoly, p, 0xc) = q1;
    *(SkyVtx **)PSLOT(RPoly, p, 0x10) = q2;
    *(SkyVtx **)PSLOT(RPoly, p, 0x14) = q3;
    if (flag == 0)
        p[6] |= 8;
    *q0 = v0;
    *q1 = v1;
    *q2 = v2;
    *q3 = v3;
    q0->d[4] = c0 | 0xff000000;
    q1->d[4] = c1 | 0xff000000;
    q2->d[4] = c2 | 0xff000000;
    q3->d[4] = c3 | 0xff000000;
    q0->d[6] = 0;          q0->d[7] = 0;
    q1->d[6] = 0x3f800000; q1->d[7] = 0;
    q2->d[6] = 0x3f800000; q2->d[7] = 0x3f800000;
    q3->d[6] = 0;          q3->d[7] = 0x3f800000;
}

/* cache the screen clip rectangle as left/top/right/bottom at 0x7c54b4..0x7c54c0 */
/* 0x4ca2f0 */
void *sky_cache_clip_rect(void *passthrough)
{
    screen_get_clip_rect(&DAT_007c54bc, &DAT_007c54b4, &DAT_007c54c0, &DAT_007c54b8);
    DAT_007c54c0 = DAT_007c54c0 + DAT_007c54bc;
    DAT_007c54b8 = DAT_007c54b8 + DAT_007c54b4;
    return passthrough;
}

/* fog keyframe color/density for the camera's track sector: interpolate the fog region start-center-end */
/* 0x4ca350 */
void sky_get_keyframe_color(char *view, unsigned int *color, int *alpha)
{
    unsigned char *r = &DAT_007c85f8;
    int sector, i, d1, d2, cr, cg, cb, ca;
    CC_F32 float t, w, omw;

    sector = camera_get_sector_index(*(int *)(view + 4));
    *color = ((unsigned int)DAT_007c85ee << 16) | 0xff000000
           | ((unsigned int)DAT_007c85ed << 8) | DAT_007c85ec;
    *alpha = DAT_007c85f0;
    for (i = 0; ; i++, r += 0x24) {
        if (i >= DAT_007c85f4)
            return;
        d1 = *(int *)(r + 0x1c) - *(int *)(r + 0x18);
        d2 = *(int *)(r + 0x20) - *(int *)(r + 0x1c);
        if ((*(int *)(r + 0xc) | *(int *)(r + 0x10) | *(int *)(r + 0x14)) != 0
            && sector >= *(int *)(r + 0x18) && sector <= *(int *)(r + 0x20))
            break;
    }
    if (sector < *(int *)(r + 0x1c) && d1 != 0) {
        t = (float)(*(int *)(r + 0x1c) - sector);
        w = t / (float)d1;
        omw = 1.0f - w;
        cr = (int)(r[6] * omw + r[2] * w);
        cg = (int)(r[5] * omw + r[1] * w);
        cb = (int)(r[4] * omw + r[0] * w);
        ca = (int)(*(int *)(r + 0x10) * omw + *(int *)(r + 0xc) * w);
    } else if (sector > *(int *)(r + 0x1c) && d2 != 0) {
        t = (float)(sector - *(int *)(r + 0x1c));
        w = t / (float)d2;
        omw = 1.0f - w;
        cr = (int)(r[6] * omw + r[10] * w);
        cg = (int)(r[5] * omw + r[9] * w);
        cb = (int)(r[4] * omw + r[8] * w);
        ca = (int)(*(int *)(r + 0x10) * omw + *(int *)(r + 0x14) * w);
    } else {
        cr = r[6];
        cg = r[5];
        cb = r[4];
        ca = *(int *)(r + 0x10);
    }
    *color = (cr << 16) | 0xff000000 | (cg << 8) | cb;
    *alpha = ca;
}

/* start a sky render command list: clear it and queue a 0x10-byte state node (type 5) */
/* 0x4ca640 */
void sky_cmd_begin_state(void)
{
    int *node;

    rframe_clear_list();
    if (rframe_alloc_node(&node, RP_NODE(0x10)) != 0) {
        *(short *)(node + 1) = 5;
        ((RPoly *)node)->next = NULL;
        node[2] = 4;
        node[3] = 0;
    }
}

/* submit the built command list to the view and clear it */
/* 0x4ca690 */
void sky_cmd_submit(int *list)
{
    RList l;

    l = rframe_get_list();
    rframe_submit_list(list, (int *)&l);
    rframe_clear_list();
}

/* queue the closing state node (type 5, value of 0x8287c8) and return the finished list */
/* 0x4ca6d0 */
RList sky_cmd_end_state(void)
{
    int *node;

    if (rframe_alloc_node(&node, RP_NODE(0x10)) != 0) {
        *(short *)(node + 1) = 5;
        ((RPoly *)node)->next = NULL;
        node[2] = 4;
        node[3] = g_render_mode;
    }
    return rframe_get_list();
}

/* camera heading for the sky: out[0..2] = view direction (y=0, normalized, scaled by the horizon
   radius), out[3..5] and out[6..8] = the two horizon edge points; *turns = heading in turns */
/* 0x4ca730 */
int sky_calc_view_heading(char *view, float a, float b, float *out, float *turns)
{
    float *m = (float *)(view + 0x14);
    float va[3], vb[3];
    CC_F32 float rk;

    out[0] = DAT_005ba2e4 * m[0] + DAT_005ba2e8 * m[3] + DAT_005ba2ec * m[6];
    out[1] = DAT_005ba2e4 * m[1] + DAT_005ba2e8 * m[4] + DAT_005ba2ec * m[7];
    out[2] = DAT_005ba2e4 * m[2] + DAT_005ba2e8 * m[5] + DAT_005ba2ec * m[8];
    out[1] = 0.0f;
    vec3_normalize(out, out);
    *turns = (float)(math_atan2(out[0], out[2]) + DAT_005995a3 + DAT_007c857c);
    vmath_wrap_unit_float(turns);
    va[0] = DAT_007c54a8 - out[0];
    va[1] = DAT_007c54ac - out[1];
    va[2] = DAT_007c54b0 - out[2];
    vb[0] = DAT_005ba2d8 - out[0];
    vb[1] = DAT_005ba2dc - out[1];
    vb[2] = DAT_005ba2e0 - out[2];
    vec3_cross_normalize(va, vb, out + 6);
    rk = DAT_007c8518 * DAT_005995a7 * DAT_005995ab;
    out[0] = out[0] * DAT_007c8518;
    out[1] = out[1] * DAT_007c8518;
    out[2] = out[2] * DAT_007c8518;
    out[3] = DAT_005ba2d8 * b;
    out[4] = DAT_005ba2dc * b;
    out[5] = DAT_005ba2e0 * b;
    out[6] = out[6] * rk;
    out[7] = out[7] * rk;
    out[8] = out[8] * rk;
    out[3] = out[3] + out[0];
    out[4] = out[4] + out[1];
    out[5] = out[5] + out[2];
    out[6] = out[6] + out[0];
    out[7] = out[7] + out[1];
    out[8] = out[8] + out[2];
    out[1] = out[1] + a;
    out[4] = out[4] + a;
    out[7] = out[7] + a;
    return 1;
}

/* out[0..1] = first_edge[0..1] points; every next point adds the delta (p1 - p0) */
/* 0x4ca930 */
void sky_extend_polyline(int count, float *first_edge, float *out)
{
    float d[3];
    int i;

    d[0] = first_edge[3] - first_edge[0];
    d[1] = first_edge[4] - first_edge[1];
    d[2] = first_edge[5] - first_edge[2];
    out[0] = first_edge[0]; out[1] = first_edge[1]; out[2] = first_edge[2];
    out[3] = first_edge[3]; out[4] = first_edge[4]; out[5] = first_edge[5];
    for (i = 2; i < count; i++) {
        out[i * 3 + 0] = out[(i - 1) * 3 + 0] + d[0];
        out[i * 3 + 1] = out[(i - 1) * 3 + 1] + d[1];
        out[i * 3 + 2] = out[(i - 1) * 3 + 2] + d[2];
    }
}

/* project 3D points with the view matrix (+0x44) into 32-byte screen vertices (x, y, z, 1/z, tex at
   +0x10, outcode byte at +0x14); outcodes 1/2 left/right, 4/8 bottom/top, 0x10 behind/too far */
/* 0x4ca9f0 */
unsigned int *sky_project_points(int count, char *view, float *pts, float *out, unsigned int *flags, float tex)
{
    float *m = (float *)(view + 0x44);
    CC_F32 float t[3];
    CC_F32 float inv;
    unsigned int *ret = (unsigned int *)(uintptr_t)count;    /* original quirk: count comes back (EAX) when count <= 0 */
    int n = count;
    int code, y, x;

    while (--n != -1) {
        t[0] = pts[0] * m[0] + pts[1] * m[3] + pts[2] * m[6];
        t[1] = pts[0] * m[1] + pts[1] * m[4] + pts[2] * m[7];
        t[2] = pts[0] * m[2] + pts[1] * m[5] + pts[2] * m[8];
        if ((*(unsigned int *)&t[2] & 0x7fffffff) == 0)
            *(unsigned int *)&t[2] = 0x37800080;
        inv = 1.0f / t[2];
        out[3] = inv;
        out[0] = g_lens_x * inv * t[0] + g_proj_ox;
        out[1] = g_lens_y * inv * t[1] + g_proj_oy;
        out[2] = t[2];
        if ((*(unsigned int *)&out[3] & 0x80000000) == 0 && *(int *)&out[3] < g_clip_zmax) {
            code = 0;
            y = *(int *)&out[1];
            if ((y & 0x80000000) == 0 && y >= g_oc_ymin) {
                if (y > g_oc_ymax)
                    code |= 4;
            } else {
                code |= 8;
            }
            x = *(int *)&out[0];
            if ((x & 0x80000000) == 0 && x >= g_oc_xmin) {
                if (x > g_oc_xmax)
                    code |= 2;
            } else {
                code |= 1;
            }
        } else {
            code = 0x10;
        }
        *(unsigned char *)(out + 5) = (unsigned char)code;
        *flags = *(unsigned char *)(out + 5);
        out[4] = tex;
        ret = flags;
        pts += 3;
        out += 8;
        flags++;
    }
    return ret;
}

/* ---- screen-quad helpers ------------------------------------------------------------------ */
#define VF(v, k) (*(float *)&(v).d[k])

/* clip outcode of a projected vertex (x, y, 1/z given as float bit patterns, compared as ints) */
static unsigned char sky_clip_code(int x, int y, int invz)
{
    int code;

    if ((invz & 0x80000000) == 0 && invz < g_clip_zmax) {
        code = 0;
        if ((y & 0x80000000) == 0 && y >= g_oc_ymin) {
            if (y > g_oc_ymax)
                code = 4;
        } else {
            code = 8;
        }
        if ((x & 0x80000000) == 0 && x >= g_oc_xmin) {
            if (x > g_oc_xmax)
                code |= 2;
        } else {
            code |= 1;
        }
    } else {
        code = 0x10;
    }
    return (unsigned char)code;
}

/* set up a screen-space vertex: x, y, depth values, outcode byte */
static void sky_make_vtx(SkyVtx *v, float x, float y, unsigned int z, unsigned int invz)
{
    VF(*v, 0) = x;
    VF(*v, 1) = y;
    v->d[2] = z;
    v->d[3] = invz;
    *(unsigned char *)&v->d[5] = sky_clip_code(*(int *)&VF(*v, 0), *(int *)&VF(*v, 1), (int)invz);
}

/* black (or horizon-colored) full-screen quad when the sky is hidden; returns whether it is black */
/* 0x4cab80 */
int sky_draw_fullscreen_black(char *view)
{
    int black = 0, sector;
    char *pkt;
    int x, y, w, h;
    SkyVtx a, b, c, d;
    unsigned int col;

    sector = camera_get_sector_index(*(int *)(view + 4));
    if (DAT_007c84a0 != 0)
        black = 1;
    if (g_track == 0xf && sector >= 0x38a && sector <= 0x428)
        black = 1;
    if (g_conntype == 1 && black != 0) {
        if (rframe_alloc_node((int **)&pkt, RP_NODE(0xc0)) != 0) {
            col = 0xff000000;
            screen_get_clip_rect(&x, &y, &w, &h);
            memset(&a, 0, sizeof(a)); b = c = d = a;
            sky_make_vtx(&a, (float)x, (float)y, 0x3f7fff00, 0x3f7fff00);
            sky_make_vtx(&b, (float)(x + w), (float)y, 0x3f7fff00, 0x3f7fff00);
            sky_make_vtx(&c, (float)(x + w), (float)(y + h), 0x3f7fff00, 0x3f7fff00);
            sky_make_vtx(&d, (float)x, (float)(y + h), 0x3f7fff00, 0x3f7fff00);
            sky_init_quad(pkt, a, b, c, d, col, col, col, col, 0);
        }
    } else if (black == 0) {
        DAT_007c8b67 = 0xff;
        g_bg_r = DAT_007c84ca;
        g_bg_g = DAT_007c84c9;
        g_bg_b = DAT_007c84c8;
    } else {
        g_bg_r = 0;
        g_bg_g = 0;
        g_bg_b = 0;
        DAT_007c8b67 = 0xff;
    }
    render_setstate(3, (*(int *)&g_bg_b));
    return black;
}

/* one blended channel: (a * (1-f) + b * f) * scale, rounded to nearest and clamped to 0..255 */
static int sky_blend_channel(int a, int b, float omf, float f)
{
    int v = cc_fistp((a * omf + b * f) * DAT_005995b3);
    if (v < 0) return 0;
    if (v > 255) return 255;
    return v;
}

/* blend an RGB color toward the fog color 0x7c85ec by the fog factor 0x7c85e8 (result alpha 0xff);
   returns the color unchanged when 0x8287d0 is set */
/* 0x4cafa0 */
unsigned int sky_blend_color_by_factor(unsigned int color)
{
    unsigned int fog = (*(unsigned int *)&DAT_007c85ec);
    CC_F32 float f = DAT_007c85e8;
    CC_F32 float omf;
    int r, g, b;

    if (g_render_ready != 0)
        return color;
    omf = 1.0f - f;
    r = sky_blend_channel((color >> 16) & 0xff, (fog >> 16) & 0xff, omf, f);
    g = sky_blend_channel((color >> 8) & 0xff, (fog >> 8) & 0xff, omf, f);
    b = sky_blend_channel(color & 0xff, fog & 0xff, omf, f);
    return 0xff000000u | ((unsigned int)r << 16) | ((unsigned int)g << 8) | (unsigned int)b;
}

/* build the two 17-point horizon polylines (top and bottom edges) for a view */
/* 0x4cb1b0 */
int sky_build_horizon_strips(char *view, float a, float b, float *outTop, float *outBot, float *outHdg)
{
    CC_F32 float p[9], d[3];
    CC_F32 float t[3];
    CC_F32 float e[6];
    CC_F32 float f;
    int i, k;

    a = a - *(float *)(view + 0xc);
    if (!sky_calc_view_heading(view, a, b, (float *)p, outTop))
        return 0;
    for (k = 0; k < 3; k++) d[k] = p[6 + k] - p[k];
    for (k = 0; k < 3; k++) t[k] = d[k] * DAT_005995bb;
    for (k = 0; k < 3; k++) p[k] = p[k] - t[k];
    for (k = 0; k < 3; k++) p[3 + k] = p[3 + k] - t[k];
    for (k = 0; k < 3; k++) p[6 + k] = p[6 + k] - t[k];
    f = *outTop * DAT_005995bf;
    i = (int)f;
    f = f - i;
    for (k = 0; k < 3; k++) t[k] = d[k] * f;
    for (k = 0; k < 3; k++) p[k] = p[k] - t[k];
    for (k = 0; k < 3; k++) p[3 + k] = p[3 + k] - t[k];
    for (k = 0; k < 3; k++) p[6 + k] = p[6 + k] - t[k];
    for (k = 0; k < 3; k++) e[k] = p[k];
    for (k = 0; k < 3; k++) e[3 + k] = p[6 + k];
    sky_extend_polyline(0x11, (float *)e, outHdg);
    for (k = 0; k < 3; k++) d[k] = p[6 + k] - p[k];
    for (k = 0; k < 3; k++) e[3 + k] = p[3 + k] + d[k];
    for (k = 0; k < 3; k++) e[k] = p[3 + k];
    sky_extend_polyline(0x11, (float *)e, outBot);
    return 1;
}

/* horizon ring, upper band: 16 quads between the two polylines, gradient colors from 0x7c84c8.. */
/* 0x4cb3e0 */
unsigned int *sky_draw_horizon_ring_a(char *view)
{
    SkyVtx v1[17], v2[17];
    float strip_a[51], strip_b[51], turns;
    unsigned int f1[17], f2[17];
    unsigned int neg1 = 0xffffffff;
    unsigned int *ret = NULL;
    char *pkt;
    int i, t, idx0;

    if (!sky_build_horizon_strips(view, DAT_007c84ac + DAT_007c84b4,
                                  DAT_007c84b0 - DAT_007c84b4, &turns, strip_a, strip_b))
        return NULL;
    idx0 = (int)(turns * DAT_005995c3);
    sky_project_points(0x11, view, strip_b, (float *)v1, f1, *(float *)&neg1);
    sky_project_points(0x11, view, strip_a, (float *)v2, f2, *(float *)&neg1);
    for (i = 0; i < 0x10; i++) {
        if (rframe_alloc_node((int **)&pkt, RP_NODE(0xc0)) != 0) {
            t = idx0 + i;
            if (t > 0xf)
                t -= 0x10;
            if (DAT_007c84a4 == 0 || t <= 7)
                sky_init_quad(pkt, v1[i], v2[i], v2[i + 1], v1[i + 1],
                              (*(unsigned int *)((char *)&DAT_007c84cc + t * 4)), (*(unsigned int *)&DAT_007c84c8),
                              (*(unsigned int *)&DAT_007c84c8), (*(unsigned int *)((char *)&DAT_007c84d0 + t * 4)), 0);
            else
                sky_init_quad(pkt, v2[i], v2[i + 1], v1[i + 1], v1[i],
                              (*(unsigned int *)&DAT_007c84c8), (*(unsigned int *)&DAT_007c84c8),
                              (*(unsigned int *)((char *)&DAT_007c84d0 + t * 4)), (*(unsigned int *)((char *)&DAT_007c84cc + t * 4)), 0);
        }
        ret = (unsigned int *)(uintptr_t)i;     /* the loop index left in EAX */
    }
    return ret;
}

/* horizon ring, earth band: 16 quads colored from 0x7c8510/0x7c8514 */
/* 0x4cb610 */
unsigned int *sky_draw_horizon_ring_b(char *view)
{
    SkyVtx v1[17], v2[17];
    float strip_a[51], strip_b[51], turns;
    unsigned int f1[17], f2[17];
    unsigned int neg1 = 0xffffffff;
    unsigned int *ret = NULL;
    unsigned int c8, c7;
    char *pkt;
    int i, t, idx0;

    if (!sky_build_horizon_strips(view, DAT_007c84ac, DAT_007c84b4, &turns, strip_a, strip_b))
        return NULL;
    idx0 = (int)(turns * DAT_005995c7);
    c8 = (*(unsigned int *)&DAT_007c8514);
    c7 = (*(unsigned int *)&DAT_007c8510);
    sky_project_points(0x11, view, strip_b, (float *)v1, f1, *(float *)&neg1);
    sky_project_points(0x11, view, strip_a, (float *)v2, f2, *(float *)&neg1);
    for (i = 0; i < 0x10; i++) {
        t = idx0 + i;
        if (rframe_alloc_node((int **)&pkt, RP_NODE(0xc0)) != 0) {
            if (t > 0xf)
                t -= 0x10;
            if (DAT_007c84a4 == 0 || t <= 7)
                sky_init_quad(pkt, v2[i], v2[i + 1], v1[i + 1], v1[i], c7, c7, c8, c8, 1);
            else
                sky_init_quad(pkt, v2[i + 1], v2[i], v1[i], v1[i + 1], c7, c7, c8, c8, 1);
        }
        ret = (unsigned int *)(uintptr_t)i;     /* the loop index left in EAX */
    }
    return ret;
}

/* horizon ring, cloud-bank band: textured quads (0x40-byte packets) from three projected polylines */
/* 0x4cb810 */
unsigned int *sky_draw_horizon_ring_c(char *view)
{
    float p[17][3], q[17][3], r[17][3], s[17][3];
    float d[3];
    CC_F32 float e[3];
    float turns;
    CC_F32 float a, b;
    SkyVtx vq[17], vr[17], vs[17];
    unsigned int fq[17], fr[17], fs[17];
    unsigned int col;
    unsigned int *ret = NULL;
    char *pkt;
    int i, t, idx0, k;

    col = DAT_005ba308;
    b = DAT_007c84b8 - DAT_007c84bc;
    a = DAT_007c84ac + DAT_007c84bc;
    if (!sky_build_horizon_strips(view, a, b, &turns, &p[0][0], &q[0][0]))
        return NULL;
    idx0 = (int)(turns * DAT_005995cb);
    memset(r, 0, sizeof(r));
    memset(s, 0, sizeof(s));
    for (i = 0; i < 0x10; i++) {
        t = idx0 + i;
        if (t > 0xf)
            t -= 0x10;
        for (k = 0; k < 3; k++) d[k] = p[i][k] - q[i][k];
        for (k = 0; k < 3; k++) e[k] = d[k] * (*(float *)((char *)&DAT_007c8b20 + t * 4));
        for (k = 0; k < 3; k++) r[i][k] = q[i][k] + e[k];
        for (k = 0; k < 3; k++) s[i][k] = q[i + 1][k] + e[k];
        for (k = 0; k < 3; k++) d[k] = r[i][k] - s[i][k];
        for (k = 0; k < 3; k++) e[k] = d[k] * DAT_005995cf;
        for (k = 0; k < 3; k++) r[i][k] = r[i][k] + e[k];
    }
    col = sky_blend_color_by_factor(col);
    sky_project_points(0x11, view, &q[0][0], (float *)vq, fq, *(float *)&col);
    sky_project_points(0x11, view, &r[0][0], (float *)vr, fr, *(float *)&col);
    sky_project_points(0x11, view, &s[0][0], (float *)vs, fs, *(float *)&col);
    for (i = 0; i < 0x10; i++) {
        if ((fq[i + 1] & fq[i] & fr[i] & fs[i]) == 0 && rframe_alloc_node((int **)&pkt, RP_NODE(0xc0)) != 0) {
            float *src;

            t = idx0 + i;
            if (t > 0xf)
                t -= 0x10;
            *(short *)(pkt + 4) = 0;
            src = (float *)g_uv_table;
            for (k = 0; k < 8; k++)
                ((float *)(pkt + RP_BODY(0x20)))[k] = src[k];
            *(short *)(pkt + 6) = 4;
            *(char **)PSLOT(RPoly, pkt, 0x18) = RING_TEX[t];
            *(char **)PSLOT(RPoly, pkt, 0x8) = pkt + RP_BODY(0x40);
            *(char **)PSLOT(RPoly, pkt, 0xc) = pkt + RP_BODY(0x60);
            *(char **)PSLOT(RPoly, pkt, 0x10) = pkt + RP_BODY(0x80);
            *(char **)PSLOT(RPoly, pkt, 0x14) = pkt + RP_BODY(0xa0);
            if (DAT_007c84a4 == 0 || t <= 7) {
                *(SkyVtx *)(pkt + RP_BODY(0x40)) = vr[i];
                *(SkyVtx *)(pkt + RP_BODY(0x60)) = vs[i];
                *(SkyVtx *)(pkt + RP_BODY(0x80)) = vq[i + 1];
                *(SkyVtx *)(pkt + RP_BODY(0xa0)) = vq[i];
            } else {
                *(SkyVtx *)(pkt + RP_BODY(0x40)) = vs[i];
                *(SkyVtx *)(pkt + RP_BODY(0x60)) = vr[i];
                *(SkyVtx *)(pkt + RP_BODY(0x80)) = vq[i];
                *(SkyVtx *)(pkt + RP_BODY(0xa0)) = vq[i + 1];
            }
        }
        ret = (unsigned int *)(uintptr_t)i;     /* the loop index left in EAX */
    }
    return ret;
}

/* 32-byte screen-space point of the sphere/sun effects (x, y, z and 1/z as bit patterns, packet vertex layout) */
typedef struct SkyPt { float x, y; unsigned int z, zi, col; unsigned char code; unsigned char pad[11]; } SkyPt;

/* (c & 0xff00ff00) / (c & 0x00ff00ff) pair scaled by the top 8 bits of the 16-bit weight w (clamped to 0xffff) */
static unsigned int sky_scale_argb(unsigned int c, int w)
{
    unsigned int t = (unsigned int)(w >= 0x10000 ? 0xffff : w);
    unsigned int hi, lo;

    t = (t >> 8) & 0xff;
    hi = ((c & 0xff00ff00u) >> 8) * t;
    lo = (c & 0x00ff00ffu) * t;
    return (hi & 0xff00ff00u) | ((lo >> 8) & 0x00ff00ffu);
}

/* perspective projection of a camera-space point; a z of 0 (ignoring the sign) is replaced by 2^-16 + eps */
static void sky_project_pt(SkyPt *v, float x, float y, unsigned int zbits)
{
    CC_F32 float z;
    CC_F32 float zi;

    if ((zbits & 0x7fffffff) == 0)
        zbits = 0x37800080;
    z = *(float *)&zbits;
    zi = 1.0f / z;
    v->zi = *(unsigned int *)&zi;
    v->x = g_lens_x * zi * x + g_proj_ox;
    v->y = g_lens_y * zi * y + g_proj_oy;
    v->z = zbits;
    v->code = sky_clip_code(*(int *)&v->x, *(int *)&v->y, (int)v->zi);
}

/* world-to-camera transform (3x3 at view+0x44, row vector times matrix, translation at view+0x38) and projection */
static void sky_sphere_pt(SkyPt *v, const float *vf, float x, float y, float z, unsigned int col)
{
    const float *m = vf + 0x11, *t = vf + 0xe;
    CC_F32 float nx, ny;
    CC_F32 float nz;

    nx = x * m[0] + y * m[3] + z * m[6] + t[0];
    ny = x * m[1] + y * m[4] + z * m[7] + t[1];
    nz = x * m[2] + y * m[5] + z * m[8] + t[2];
    sky_project_pt(v, nx, ny, *(unsigned int *)&nz);
    v->col = col;
}

/* three glow spheres (records at 0x7c6010, 0x30 bytes each) as triangle packets in the frame arena,
   then up to 30 point sprites (table 0x7c5ae8, 0x2c bytes) as quad-less packets from the pool; night only.
   The original leaves a garbage EAX (unused by callers). */
/* 0x4cbcf0 */
void sky_draw_sphere_effects(int *view)
{
    const float *vf = (const float *)view;
    int s;

    if (g_glow_disable != 0 || view[0] == 1)
        return;
    if (g_opt_mir != 0 && DAT_007c8ab4 > 0) {
        for (s = 0; s < 3; s++) {
            char *rec = &DAT_007c6010 + s * 0x30;
            RPoly *head, *tail;
            CC_F32 float f;
            CC_F32 float s2f, r1, step, a0, a1;
            unsigned int c1, c2;
            int n, i, j, k, count, t;
            char *cur;
            SkyPt *pa = (SkyPt *)&DAT_007c60a0, *pb = (SkyPt *)&DAT_007c72a0;
            char *pkt;

            if (*(int *)(rec + 0) == 0)
                continue;
            if (*(int *)(rec + 0x2c) != 0 && ((*(unsigned char *)&g_frame_tick) & 3) == 0)
                continue;
            head = (*(RPoly * *)PSLOT(RList, &g_empty_list, 0x0));
            tail = DAT_0082905c;
            f = 1.0f - (float)*(int *)(rec + 0) / (float)*(int *)(rec + 4);
            n = *(int *)(rec + 0x28);
            if (n < 1)
                n = 1;
            else if (n > 12)
                n = 12;
            s2f = (1.0f - f) * *(float *)(rec + 0x18);
            r1 = f * *(float *)(rec + 0x14);
            t = cc_fistp(f * s2f * DAT_005995f3);
            c1 = vmath_lerp_argb(*(unsigned int *)(rec + 0x20), *(unsigned int *)(rec + 0x24), t);
            t = cc_fistp(f * DAT_005995f3);
            c2 = vmath_lerp_argb(*(unsigned int *)(rec + 0x20), *(unsigned int *)(rec + 0x24), t);
            t = cc_fistp(s2f * DAT_005995f3);
            c1 = sky_scale_argb(c1, t);
            if (*(int *)&f > 0x3f4ccccd) {
                t = cc_fistp((1.0f - f) * DAT_005995f7 * DAT_005995f3);
                c2 = sky_scale_argb(c2, t);
                c1 = sky_scale_argb(c1, t);
            }
            step = 1.0f / (float)n;
            k = 0;
            a1 = 0.0f;
            for (i = 0; i < n; i++) {
                a0 = 0.0f;
                for (j = 0; j < n; j++) {
                    CC_F32 float r = r1, rx, ry, rz, tmp;

                    tmp = (float)(cos_rev(a0) * r);
                    rx = (float)(cos_rev(a1) * tmp + *(float *)(rec + 8));
                    tmp = (float)(sin_rev(a0) * r);
                    ry = (float)(cos_rev(a1) * tmp + *(float *)(rec + 0xc) + *(float *)(rec + 0x1c));
                    rz = (float)(sin_rev(a1) * r * DAT_005995fb + (double)*(float *)(rec + 0x10));
                    sky_sphere_pt(&pa[k], vf, rx, ry, rz, c1);

                    r = r1 * s2f;
                    tmp = (float)(cos_rev(a0) * r);
                    rx = (float)(cos_rev(a1) * tmp + *(float *)(rec + 8));
                    tmp = (float)(sin_rev(a0) * r);
                    ry = (float)(cos_rev(a1) * tmp + *(float *)(rec + 0xc));
                    rz = (float)(sin_rev(a1) * r * DAT_005995fb + (double)*(float *)(rec + 0x10));
                    sky_sphere_pt(&pb[k], vf, rx, ry, rz, c2);
                    k++;
                    a0 = a0 + step;
                }
                a1 = a1 + step;
            }
            cur = ARENA_CUR;
            if ((int)(cur + n * n * RP_SIZE(0xc0) - ARENA_BASE) > g_node_limit)
                continue;
            count = 0;
            pkt = cur;
            for (i = 0; i < n * n; i++) {
                SkyPt v0, v1, v2;

                *(char **)PSLOT(RPoly, pkt, 0x8) = pkt + RP_BODY(0x40);
                *(char **)PSLOT(RPoly, pkt, 0xc) = pkt + RP_BODY(0x60);
                *(char **)PSLOT(RPoly, pkt, 0x10) = pkt + RP_BODY(0x80);
                v0 = pb[i];
                v1 = pa[i];
                v2 = pa[i];
                v2.x = 1.0f + v2.x;
                v2.y = 1.0f + v2.y;
                v2.code = sky_clip_code(*(int *)&v2.x, *(int *)&v2.y, (int)v2.zi);
                if ((v0.code & v1.code & v2.code) != 0)
                    continue;
                *(short *)(pkt + 4) = 1;
                *(short *)(pkt + 6) = 9;
                *(void **)PSLOT(RPoly, pkt, 0x18) = 0;
                *(SkyPt *)(pkt + RP_BODY(0x40)) = v0;
                *(unsigned int *)(pkt + RP_BODY(0x50)) = c1;
                *(SkyPt *)(pkt + RP_BODY(0x60)) = v1;
                *(unsigned int *)(pkt + RP_BODY(0x70)) = c1;
                *(SkyPt *)(pkt + RP_BODY(0x80)) = v2;
                *(unsigned int *)(pkt + RP_BODY(0x90)) = c2;
                if (head == NULL)
                    head = (RPoly *)pkt;
                if (tail != NULL)
                    tail->next = (RPoly *)pkt;
                tail = (RPoly *)pkt;
                pkt += RP_SIZE(0xc0);
                count++;
            }
            if (count == 0)
                continue;
            cur = ARENA_CUR;
            ARENA_CUR = cur + count * RP_SIZE(0xc0);
            ARENA_CUR = ARENA_CUR + 0x1f;
            ARENA_CUR = (char *)((uintptr_t)ARENA_CUR & ~(uintptr_t)0x1f);
            if ((int)(ARENA_CUR - ARENA_BASE) > g_node_limit)
                fatal_error(&DAT_005995d3);
            {
                RList l;
                l.head = head;
                l.tail = tail;
                rframe_append_list(l);
            }
        }
    }
    if (g_opt_mir != 0 && DAT_007c8abc != 0) {
        for (s = 0; s < 30; s++) {
            float *e = (float *)(&DAT_007c5ae8 + s * 0x2c);
            const float *m = vf + 0x11;
            CC_F32 float p[3], q[3];
            CC_F32 float val;
            SkyPt vp, vq, v3;
            int *node;
            char *pkt;
            unsigned int col;
            int t;

            if (*(int *)e == 0)
                continue;
            p[0] = e[1] * m[0] + e[2] * m[3] + e[3] * m[6];
            p[1] = e[1] * m[1] + e[2] * m[4] + e[3] * m[7];
            p[2] = e[1] * m[2] + e[2] * m[5] + e[3] * m[8];
            q[0] = e[4] * m[0] + e[5] * m[3] + e[6] * m[6];
            q[1] = e[4] * m[1] + e[5] * m[4] + e[6] * m[7];
            q[2] = e[4] * m[2] + e[5] * m[5] + e[6] * m[8];
            memset(&vp, 0, sizeof vp);          /* the original leaves the color/padding bytes uninitialised */
            memset(&vq, 0, sizeof vq);
            sky_project_pt(&vp, p[0], p[1], *(unsigned int *)&p[2]);
            sky_project_pt(&vq, q[0], q[1], *(unsigned int *)&q[2]);
            v3 = vp;
            v3.x = 1.0f + v3.x;
            v3.code = sky_clip_code(*(int *)&v3.x, *(int *)&v3.y, (int)v3.zi);
            if ((int)vp.z > 0x45bb8000)
                continue;
            if ((vp.code & vq.code & v3.code) != 0)
                continue;
            if (rframe_alloc_node(&node, RP_NODE(0xc0)) == 0)
                continue;
            pkt = (char *)node;
            *(char **)PSLOT(RPoly, pkt, 0x8) = pkt + RP_BODY(0x40);
            *(char **)PSLOT(RPoly, pkt, 0xc) = pkt + RP_BODY(0x60);
            *(char **)PSLOT(RPoly, pkt, 0x10) = pkt + RP_BODY(0x80);
            *(short *)(pkt + 4) = 1;
            *(short *)(pkt + 6) = 8;
            *(void **)PSLOT(RPoly, pkt, 0x18) = 0;
            val = (1.0f - *(float *)&vp.z * DAT_00599603) * e[10];
            t = cc_fistp(val * DAT_005995f3);
            col = sky_scale_argb(0xffffffffu, t);
            *(SkyPt *)(pkt + RP_BODY(0x40)) = vp;
            *(unsigned int *)(pkt + RP_BODY(0x50)) = col;
            *(SkyPt *)(pkt + RP_BODY(0x60)) = vq;
            *(unsigned int *)(pkt + RP_BODY(0x70)) = 0;
            *(SkyPt *)(pkt + RP_BODY(0x80)) = v3;
            *(unsigned int *)(pkt + RP_BODY(0x90)) = col;
        }
    }
}

/* draw the sun billboard (rotated by the camera or by the sun's own angle) and queue its lens flare */
/* 0x4cccf0 */
void sky_draw_sun(int *view)
{
    float *m = (float *)((char *)view + 0x44);
    float a[3];
    CC_F32 float b[3];
    float pt[12];
    CC_F32 float ang, s, c, fx, fy;
    SkyVtx pv[4];
    char *pkt;
    unsigned int col;
    int k;
    unsigned int f;

    if (g_sky_sun_loaded == 0)
        return;
    a[0] = DAT_007c8a7c * m[0] + DAT_007c8a80 * m[3] + DAT_007c8a84 * m[6];
    a[1] = DAT_007c8a7c * m[1] + DAT_007c8a80 * m[4] + DAT_007c8a84 * m[7];
    a[2] = DAT_007c8a7c * m[2] + DAT_007c8a80 * m[5] + DAT_007c8a84 * m[8];
    if (DAT_007c8a98 == 0) {
        b[0] = DAT_007c8a88 * m[0] + DAT_007c8a8c * m[3] + DAT_007c8a90 * m[6];
        b[1] = DAT_007c8a88 * m[1] + DAT_007c8a8c * m[4] + DAT_007c8a90 * m[7];
        b[2] = DAT_007c8a88 * m[2] + DAT_007c8a8c * m[5] + DAT_007c8a90 * m[8];
        ang = (float)(math_atan2(b[1] - a[1], b[0] - a[0]) + DAT_0059960b);
    } else {
        if (0.0f >= a[2])
            return;
        ang = a[0] / a[2];
    }
    s = (float)(sin_rev(ang) * DAT_007c8a94);
    c = (float)(cos_rev(ang) * DAT_007c8a94);
    pt[0] = a[0] - s;  pt[1] = a[1] + c;  pt[2] = a[2];
    pt[3] = a[0] + c;  pt[4] = a[1] + s;  pt[5] = a[2];
    pt[6] = a[0] + s;  pt[7] = a[1] - c;  pt[8] = a[2];
    pt[9] = a[0] - c;  pt[10] = a[1] - s; pt[11] = a[2];
    clip_project_verts(4, pt, (float *)pv);
    f = *(unsigned char *)&pv[0].d[5] & *(unsigned char *)&pv[1].d[5] & *(unsigned char *)&pv[2].d[5];
    if ((f & *(unsigned char *)&pv[3].d[5]) != 0)
        return;
    if (rframe_alloc_node((int **)&pkt, RP_NODE(0xc0)) == 0)
        return;
    *(char **)PSLOT(RPoly, pkt, 0x8) = pkt + RP_BODY(0x40);
    *(char **)PSLOT(RPoly, pkt, 0xc) = pkt + RP_BODY(0x60);
    *(char **)PSLOT(RPoly, pkt, 0x10) = pkt + RP_BODY(0x80);
    *(char **)PSLOT(RPoly, pkt, 0x14) = pkt + RP_BODY(0xa0);
    *(short *)(pkt + 4) = 0;
    *(short *)(pkt + 6) = 8;
    if (DAT_007c8a9c != 0)
        pkt[6] |= 1;
    *(char **)PSLOT(RPoly, pkt, 0x18) = (char *)&DAT_007c8ad0;
    for (k = 0; k < 4; k++) {
        *(SkyVtx *)(pkt + RP_BODY(0x40) + k * 0x20) = pv[k];
        *(unsigned int *)(pkt + RP_BODY(0x40) + k * 0x20 + 0x10) = 0xffffffff;
    }
    if ((g_render_flags & 1) != 0 || g_cfg_7c3d64 == 0)
        return;
    if ((DAT_007c8ac1 | DAT_007c8ac2 | DAT_007c8ac0) == 0)
        return;
    if (g_conntype == 1 || *view == 1)
        return;
    /* scale the flare color by 0x66/256 on two channels at a time */
    col = (*(unsigned int *)&DAT_007c8ac0);
    col = ((((col & 0xff00ff00u) >> 8) * 0x66) & 0xff00ff00u) | ((((col & 0x00ff00ffu) * 0x66) >> 8) & 0x00ff00ffu);
    fx = (VF(pv[0], 0) + VF(pv[1], 0) + VF(pv[2], 0) + VF(pv[3], 0)) * DAT_00599613;
    fy = (VF(pv[0], 1) + VF(pv[1], 1) + VF(pv[2], 1) + VF(pv[3], 1)) * DAT_00599613;
    glow_queue_sun_flare(col, fx, fy, DAT_007c8a94 * VF(pv[0], 3));
    g_sample_x = (**(float **)PSLOT(RPoly, pkt, 0x8) + **(float **)PSLOT(RPoly, pkt, 0xc) + **(float **)PSLOT(RPoly, pkt, 0x10) + **(float **)PSLOT(RPoly, pkt, 0x14)) * DAT_00599613;
    g_sample_y = ((*(float **)PSLOT(RPoly, pkt, 0x8))[1] + (*(float **)PSLOT(RPoly, pkt, 0xc))[1] + (*(float **)PSLOT(RPoly, pkt, 0x10))[1] + (*(float **)PSLOT(RPoly, pkt, 0x14))[1]) * DAT_00599613;
    g_sample_pend = 1;
}

/* sun (before/after the clouds depending on INFRONT), clouds, lightning overlay, sphere effects */
/* 0x4cd120 */
void sky_draw_celestial_layers(int *view)
{
    if (g_sky_sun_in_front == 0)
        sky_draw_sun(view);
    if (DAT_007c3d40 != 1 && *view != 1) {
        sky_draw_cloud_layer((char *)view);
        if (g_sky_lightning_chance != 0)
            lightning_draw(view);
    }
    if (g_sky_sun_in_front != 0)
        sky_draw_sun(view);
    sky_draw_sphere_effects(view);
}

/* sky colored quad over the cached clip rectangle (always returns 0) */
/* 0x4cd190 */
int sky_draw_background_fill(char *view)
{
    char *pkt;
    SkyVtx a, b, c, d;
    unsigned int col = (*(unsigned int *)&g_bg_b);
    CC_F32 float x0, y0, x1, y1;

    (void)view;
    if (rframe_alloc_node((int **)&pkt, RP_NODE(0xc0)) != 0) {
        x0 = (float)DAT_007c54bc;
        y0 = (float)DAT_007c54b4;
        x1 = (float)DAT_007c54c0;
        y1 = (float)DAT_007c54b8;
        memset(&a, 0, sizeof(a)); b = c = d = a;
        sky_make_vtx(&a, x0, y0, 0x44bb8000, 0x3a2ec33e);
        sky_make_vtx(&b, x1, y0, 0x44bb8000, 0x3a2ec33e);
        sky_make_vtx(&c, x1, y1, 0x44bb8000, 0x3a2ec33e);
        sky_make_vtx(&d, x0, y1, 0x44bb8000, 0x3a2ec33e);
        sky_init_quad(pkt, a, b, c, d, col, col, col, col, 0);
    }
    return 0;
}

/* top-level sky render of one view: fog setup, background, horizon rings, sun/clouds; returns the
   built polygon list */
/* 0x4cd4a0 */
RList sky_draw(int *view)
{
    int fog_scale, alpha;
    unsigned int color;

    fog_scale = cc_fistp((1.0f - DAT_007c85e8) * DAT_007c8518 * DAT_0059961b);
    sky_cache_clip_rect(view);
    sky_cmd_begin_state();
    sky_get_keyframe_color((char *)view, &color, &alpha);
    fog_set(color, alpha);
    if (sky_draw_fullscreen_black((char *)view) != 0) {
        if (*view == 1) {
            sky_draw_background_fill((char *)view);
            sky_cmd_submit(view);
        }
        return sky_cmd_end_state();
    }
    if (*view == 1) {
        if (sky_draw_background_fill((char *)view) != 0)
            return sky_cmd_end_state();
        sky_cmd_submit(view);
    }
    if (DAT_007c3d40 == 2)
        return sky_cmd_end_state();
    sky_draw_horizon_ring_a((char *)view);
    sky_cmd_submit(view);
    fog_set_amount_scaled(alpha, fog_scale);
    sky_draw_celestial_layers(view);
    sky_draw_horizon_ring_b((char *)view);
    if (DAT_007c84a8 != 0)
        sky_draw_horizon_ring_c((char *)view);
    sky_cmd_submit(view);
    fog_set_amount(alpha);
    return sky_cmd_end_state();
}

/* cloud grid vertex height: y = cc_cos(len(x,z) * k) * cloudHeight + cloudYOffset (dome curvature) */
/* 0x4cd600 */
void sky_set_cloud_vert_height(float *vert)
{
    float v[3];
    CC_F32 float len, ang;

    v[0] = vert[0];
    v[1] = 0.0f;
    v[2] = vert[2];
    len = (float)vec3_length(v);
    ang = (float)(len * DAT_00599623 * DAT_0059962b);
    vert[1] = (float)(cos_rev(ang) * DAT_007c85bc + DAT_007c85b8);
}

/* 0x4cd670 */
void sky_reset_lightning(void)
{
    lightning_clear_pool();
    DAT_007c85c0 = 0;
    DAT_007c85a4 = 0;
    DAT_007c85a8 = 0;
    memclear((void *)&DAT_007c5ae8, 0x528);
    memclear((void *)&DAT_007c6010, 0x90);
}

/* 0x4cd6b0 */
void sky_reset_lightning_wrapper(void)
{
    sky_reset_lightning();
}

/* 0x4cd6c0 */
void sky_noop_b(void)
{
}

/* light up the 3x3 cloud tiles around the lightning cell (0x7c85c4, 0x7c85c8) of the 13x13 grid */
/* 0x4cd6d0 */
void sky_flash_cloud_tiles(void)
{
    int a, b, da, db, absda;
    CC_F32 float w;
    unsigned char *cell;
    unsigned char old, nb;

    da = -1;
    for (a = DAT_007c85c4 - 1; a < DAT_007c85c4 + 2; a++, da++) {
        db = -1;
        for (b = DAT_007c85c8 - 1; b < DAT_007c85c8 + 2; b++, db++) {
            if (a < 0 || a >= 13 || b < 0 || b >= 13)
                continue;
            cell = ((unsigned char *)((char *)&DAT_007c9b40 + a * 0x1a0 + b * 0x20));
            old = cell[0x10];
            nb = DAT_007c85cc;
            absda = da > 0 ? da : -da;
            w = 1.0f - absda * DAT_00599633;
            nb = (unsigned char)(int)(nb * w);
            if (nb > old) {
                if (DAT_007c8580 == 2)
                    *(unsigned int *)(cell + 0x10) = (*(unsigned int *)(cell + 0x10) & 0xff000000u) | ((unsigned int)nb << 16) | ((unsigned int)nb << 8) | nb;
                else
                    *(unsigned int *)(cell + 0x10) = ((unsigned int)nb << 24) | ((unsigned int)nb << 16) | ((unsigned int)nb << 8) | nb;
            }
        }
    }
}

/* project count cloud grid points of a view and fill the UVs (+ du/dv scroll) of the 32-byte vertices */
/* 0x4cd850 */
void sky_build_cloud_grid_verts(char *view, int count, float *pos, float *uv, float *out, float du, float dv)
{
    float t[3];
    float *m = (float *)(view + 0x44);

    t[0] = 0.0f;
    t[1] = -*(float *)(view + 0xc);
    t[2] = 0.0f;
    {
        CC_F32 float x = t[0], y = t[1], z = t[2];
        t[0] = x * m[0] + y * m[3] + z * m[6];
        t[1] = x * m[1] + y * m[4] + z * m[7];
        t[2] = x * m[2] + y * m[5] + z * m[8];
    }
    clip_transform_project_verts(count, pos, m, t, out);
    while (--count != -1) {
        *(int *)(out + 4) = *(int *)(uv + 2);
        out[6] = uv[0] + du;
        out[7] = uv[1] + dv;
        uv += 3;
        out += 8;
    }
}

/* per-frame update of the sky weather effects: random lightning strikes (every DAT_007c85e4 frames, with
   a chance of DAT_007c85e0 percent) and their cloud tile flash, cloud scroll, the three glow-sphere
   records (0x7c6010) and the 30 point-sprite slots (0x7c5ae8). The original leaves a garbage EAX
   (callers ignore it). */
/* 0x4cd930 */
void sky_update_lightning(void)
{
    int s;

    if (g_sky_lightning_chance != 0 && g_sky_lightning_interval != 0) {
        if (g_frame_tick % g_sky_lightning_interval == 0 && rand_step() % 100 < (*(unsigned int *)&g_sky_lightning_chance)) {
            int range = 0x5dc, xi, zi;
            float v[3], n[3];
            CC_F32 float ang;

            xi = (int)(rand_step() % range) - (range >> 1);
            zi = (int)(rand_step() % range) - (range >> 1);
            v[0] = (float)xi;
            v[1] = 0.0f;
            v[2] = (float)zi;
            vec3_normalize(v, n);
            ang = (float)math_atan2(n[2], n[0]);
            sky_set_cloud_vert_height(v);
            lightning_spawn(v[0], v[1], v[2], ang);
            racesnd_schedule_delayed_event((float)xi, (float)zi);
        }
        {
            float pos[3];
            CC_F32 float a, b;
            int alpha[2], r;

            DAT_007c85c0 = lightning_get_active_params((int *)pos, alpha);
            if (DAT_007c85c0 != 0) {
                DAT_007c85cc = *(unsigned char *)alpha;
                a = (pos[0] + DAT_0059963b) * DAT_0059963f + DAT_00599643;
                b = (pos[2] + DAT_0059963b) * DAT_0059963f + DAT_00599643;
                r = cc_fistp(a);
                DAT_007c85c4 = r < 0 ? 0 : (cc_fistp(a) > 12 ? 12 : cc_fistp(a));
                r = cc_fistp(b);
                DAT_007c85c8 = r < 0 ? 0 : (cc_fistp(b) > 12 ? 12 : cc_fistp(b));
            }
        }
    }
    /* cloud scroll */
    (*(float *)&DAT_007c85a4) = DAT_007c859c + (*(float *)&DAT_007c85a4);
    (*(float *)&DAT_007c85a8) = DAT_007c85a0 + (*(float *)&DAT_007c85a8);
    if (DAT_007c85a4 > 0x3f800000)
        DAT_007c85a4 = 0;
    if (DAT_007c85a8 > 0x3f800000)
        DAT_007c85a8 = 0;

    if (g_glow_disable == 0 && g_opt_mir != 0 && DAT_007c8ab4 > 0) {
        for (s = 0; s < 3; s++) {
            char *rec = &DAT_007c6010 + s * 0x30;

            if (*(int *)rec == 0 && g_frame_tick % DAT_007c8ab4 == 0) {
                unsigned int pal[10];
                CC_F32 float ang, rad, tmp;
                int life;

                memcpy(pal, &DAT_005ba30c, sizeof pal);
                ang = (float)(rand_step_keep_arg() * DAT_0059964b + DAT_007c8ab8);
                rad = (float)(rand_step_keep_arg() * DAT_0059963b * DAT_00599653 + DAT_00599657);
                *(float *)(rec + 8) = (float)(sin_rev(ang) * rad);
                tmp = DAT_007c85bc * DAT_0059965b + DAT_007c85b8;
                *(float *)(rec + 0xc) = (float)(tmp - rand_step_keep_arg() * DAT_0059965f);
                *(float *)(rec + 0x10) = (float)(cos_rev(ang) * rad);
                *(float *)(rec + 0x14) = rand_step_keep_arg() * DAT_0059965f + DAT_00599663;
                *(unsigned int *)(rec + 0x18) = 0x3f800000;
                *(unsigned int *)(rec + 0x20) = pal[rand_step() % 10];
                *(unsigned int *)(rec + 0x24) = pal[rand_step() % 10];
                life = (int)(rand_step() & 0x3f) + 0x60;
                *(int *)(rec + 4) = life;
                *(int *)(rec + 0) = life;
                *(int *)(rec + 0x1c) = 0;
                *(int *)(rec + 0x28) = 0xc - (int)(rand_step() % 5);
                *(int *)(rec + 0x2c) = (rand_step() & 7) == 0 ? 1 : 0;
                racesnd_play_event_at_point(*(float *)(rec + 8), *(float *)(rec + 0xc), *(float *)(rec + 0x10));
            }
            if (*(int *)rec != 0) {
                *(int *)rec = *(int *)rec - 1;
                *(float *)(rec + 0x1c) = *(float *)(rec + 0x1c) + DAT_00599667;
            }
        }
    }

    if (g_opt_mir != 0 && DAT_007c8abc != 0) {
        int chance = DAT_007c8abc;

        for (s = 0; s < 30; s++) {
            char *e = &DAT_007c5ae8 + s * 0x2c;

            if (*(int *)e == 0) {
                if (((*(unsigned char *)&g_frame_tick) & 0xf) == 0 && rand_step() % 100 < (unsigned int)chance) {
                    CC_F32 float ang, rad;

                    ang = rand_step_keep_arg();
                    rad = (float)(rand_step_keep_arg() * DAT_0059963b);
                    *(float *)(e + 4) = (float)(sin_rev(ang) * rad);
                    *(float *)(e + 0xc) = (float)(cos_rev(ang) * rad);
                    *(float *)(e + 8) = DAT_007c85b8 + DAT_007c85bc;
                    memcpy(e + 0x10, e + 4, 12);
                    ang = rand_step_keep_arg();
                    rad = 67.5f;
                    *(float *)(e + 0x1c) = (float)(sin_rev(ang) * rad);
                    *(float *)(e + 0x24) = (float)(cos_rev(ang) * rad);
                    *(int *)(e + 0x20) = 0;
                    *(int *)e = (int)(rand_step() & 0x3f) + 0x40;
                    *(float *)(e + 0x28) = (float)*(int *)e * DAT_0059966b;
                }
                chance >>= 1;
            } else {
                *(int *)e = *(int *)e - 1;
                *(float *)(e + 4) = *(float *)(e + 0x1c) + *(float *)(e + 4);
                *(float *)(e + 0xc) = *(float *)(e + 0x24) + *(float *)(e + 0xc);
                *(float *)(e + 0x28) = (float)*(int *)e * DAT_0059966b;
                *(float *)(e + 0x10) = (float)(*(float *)(e + 0x1c) * DAT_00599673 + *(float *)(e + 0x10));
                *(float *)(e + 0x18) = (float)(DAT_00599673 * *(float *)(e + 0x24) + *(float *)(e + 0x18));
            }
        }
    }
}

/* 12x12 cloud grid quads (0x40-byte packets) appended to the polygon list; scrolled by view and wind */
/* 0x4ce1a0 */
uintptr_t sky_draw_cloud_layer(char *view)
{
    unsigned int flags;
    CC_F32 float du, dv;
    int diff, count, row, col;
    char *node, *start, *a, *b, *c, *d;
    RList l;

    if (DAT_007c8580 == 0)
        return (uintptr_t)view;
    flags = DAT_007c8580 == 1 ? 0x43 : 0x42;
    if (DAT_007c8590 == 0)
        flags |= 8;
    if (carsel_get_player_slot() == 2)
        flags |= 8;
    du = *(float *)(view + 8) * DAT_007c8598 + (*(float *)&DAT_007c85a4);
    dv = *(float *)(view + 0x10) * DAT_007c8598 + (*(float *)&DAT_007c85a8);
    sky_build_cloud_grid_verts(view, 0xa9, &DAT_007c8b68, &DAT_007c9354, ((float *)&DAT_007c9b40), du, dv);
    if (DAT_007c85c0 != 0)
        sky_flash_cloud_tiles();
    start = ARENA_CUR;
    diff = (int)(start + 0xa9 * RP_SIZE(0x40) - ARENA_BASE);     /* 0x2a40 on i686 */
    if (diff > g_node_limit)
        return diff;
    node = start;
    count = 0;
    for (row = 0; row < 12; row++) {
        for (col = 0; col < 12; col++) {
            a = (char *)((char *)((char *)&DAT_007c9b40 + col * 0x1a0 + row * 0x20));
            b = a + 0x20;
            c = a + 0x1a0;
            d = a + 0x1a0 + 0x20;
            if ((a[0x14] & c[0x14] & d[0x14] & b[0x14]) != 0)
                continue;
            *(short *)(node + 4) = 0;
            *(char **)PSLOT(RPoly, node, 0x0) = node + RP_SIZE(0x40);
            *(short *)(node + 6) = (short)flags;
            *(char **)PSLOT(RPoly, node, 0x8) = a;
            *(char **)PSLOT(RPoly, node, 0xc) = c;
            *(char **)PSLOT(RPoly, node, 0x10) = d;
            *(char **)PSLOT(RPoly, node, 0x14) = b;
            *(char **)PSLOT(RPoly, node, 0x18) = (char *)&DAT_007c85ac;
            count++;
            node += RP_SIZE(0x40);
        }
    }
    if (count == 0)
        return 11;          /* the original leaves the last row index in EAX */
    node -= RP_SIZE(0x40);
    start = ARENA_CUR;
    ARENA_CUR = (char *)((uintptr_t)(start + count * RP_SIZE(0x40) + 0x1f) & ~(uintptr_t)0x1f);
    if ((int)(ARENA_CUR - ARENA_BASE) > g_node_limit)
        fatal_error(&DAT_005995d3);
    *(char **)PSLOT(RPoly, node, 0x0) = 0;
    l.head = (RPoly *)start;
    l.tail = (RPoly *)node;
    rframe_append_list(l);
    return (uintptr_t)node; /* rframe_append_list leaves the tail pointer in EAX */
}
