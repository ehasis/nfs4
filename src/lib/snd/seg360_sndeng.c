/* seg360: sound engine zones/entries (sndeng_*): zone parameter blocks, voice start, entry
   register/unregister, callback pump. */
#include "nfs4.h"

/* voice table: 32 voices of 100 bytes at 0x9ef3b8 */
#define VOICE(i) ((&g_voice_base) + (i) * 100)
typedef void (*sndeng_cb_fn)(int);
/* pointer slots of a voice record (+0x40 pitch envelope, +0x44 output curve, +0x48 volume curve,
   +0x4c pitch LFO table, +0x50 volume LFO table, +0x54 second modulator table; R09a) */
#define VPTR(v, o)  (*(char **)PSLOT_DATA((unsigned char *)(v) + (o)))   /* voices: in the data block (R09b) */
/* the zone block: 0x26 words, the local z of sndeng_play_entry. Its slots 0x12, 0x15, 0x17, 0x19, 0x1d and 0x20
   hold the tag value (a relative offset) and then, once sndeng_add_zone_modifiers ran, a pointer in the same word
   (0x19 also gets the default &DAT_005c61fc, and a tag value may overwrite it). So every word has the size of a
   pointer (a ZoneWord: intptr_t, int on i686; R09b), read through ZI and ZP, written through ZW and ZP; the functions keep the int * of
   names.tsv */
typedef union ZoneWord { intptr_t i; char *p; } ZoneWord;
#define ZW(z, k)    (((ZoneWord *)(z))[k].i)          /* the word, written */
#define ZI(z, k)    ((int)((ZoneWord *)(z))[k].i)     /* the word read as the int of the i686 */
#define ZP(z, k)    (((ZoneWord *)(z))[k].p)

/* Callees of other modules whose prototypes are not final: called through the original address
   with the register signature seen in the asm (snd_hdr_create_3d_buffer also clobbers EBX, so it
   has a third register parameter; snd_hdr_remove_direct_buf clobbers EDX). */
typedef int (*create_3d_buffer_fn)(unsigned char *hdr, char *base, void *arg3);
typedef int (*remove_direct_buf_fn)(unsigned char *hdr, void *arg);
#define call_create_3d_buffer ((create_3d_buffer_fn)(uintptr_t)snd_hdr_create_3d_buffer)
#define call_remove_direct_buf ((remove_direct_buf_fn)(uintptr_t)snd_hdr_remove_direct_buf)

/* start of a parse-state block: z[0]=1, z[0x24]=0, z[0x1b]=0xf */
/* 0x563c10 */
void sndeng_init_zone_header(int *z)
{
    ZW(z, 0) = 1;
    ZW(z, 0x24) = 0;
    ZW(z, 0x1b) = 0xf;
}

/* clears the 0x26-dword parameter block `params` and puts the defaults into the zone block `z`
   (the original zeroes the SECOND argument and fills the first one) */
/* 0x563c28 */
void sndeng_reset_zone_params(int *z, char **params)
{
    ZoneWord *zp = (ZoneWord *)z;
    int i;

    for (i = 0; i < 0x26; i++)
        params[i] = 0;
    zp[1].i = 0;
    zp[2].i = 0x7f;
    zp[3].i = 0;
    zp[4].i = 0x7f;
    zp[5].i = -1;
    zp[6].i = 0;
    zp[7].i = 0x3c;
    zp[8].i = -1;
    zp[9].i = 1;
    zp[10].i = 0;
    zp[11].i = 1;
    zp[12].i = 0x40;
    zp[13].i = 0;
    zp[14].i = 0x7f;
    zp[15].i = 0;
    zp[16].i = 0;
    zp[17].i = 0;
    zp[18].i = 0;
    zp[19].i = 0;
    zp[21].i = 0;
    zp[23].i = 0;
    zp[28].i = 0x7f;
    zp[29].i = 0;
    zp[30].i = 0;
    zp[31].i = 0;
    zp[32].i = 0;
    zp[33].i = 0;
    zp[35].i = 0;
    zp[34].i = 0;
    zp[37].i = 1;
    ZP(zp, 25) = (char *)&DAT_005c61fc;
}

/* dst[+0x48,+0x54,+0x5c,+0x74,+0x80] += src[...]; dst[+0x64] += src[+0x64] only if dst[+0x64] != 0 */
/* 0x563d2c */
void sndeng_add_zone_modifiers(int *dst, char **src)
{
    ZoneWord *d = (ZoneWord *)dst;
    char **s = src;

    /* tag value (relative offset, read as an int) + the address of the value: the pointer (R09a) */
    ZP(d, 0x12) = s[0x12] + d[0x12].i;
    ZP(d, 0x15) = s[0x15] + d[0x15].i;
    ZP(d, 0x17) = s[0x17] + d[0x17].i;
    ZP(d, 0x1d) = s[0x1d] + d[0x1d].i;
    ZP(d, 0x20) = s[0x20] + d[0x20].i;
    if (ZP(d, 0x19) != 0)
        ZP(d, 0x19) = s[0x19] + d[0x19].i;   /* the default pointer stays (s[0x19] is NULL then) */
}

/* next voice generation byte (1..255), skipping any value an active voice already carries.
   Returns the zero-extended byte in EAX. */
/* 0x563d88 */
unsigned int sndeng_next_voice_generation(void)
{
    unsigned char gen = g_voice_generation;
    int i;

    for (;;) {
        gen++;
        if (gen == 0)
            gen++;
        for (i = 0; i < 32; i++) {
            unsigned char *v = VOICE(i);
            if (v[0xc] != 0 && v[0x37] == gen)
                break;
        }
        if (i == 32)
            break;
    }
    g_voice_generation = gen;
    return gen;
}

/* Allocates a voice for one zone and fills its 100-byte record from the zone block z (+ the
   modifier block `src`), then starts the sample through the mixer. `entry` (EAX) and the
   register DWORD `b` (EDX) are the first two register arguments: `entry` is unused, `b` is the
   sample header chunk handed to snd_start_sample_from_header. Returns the voice handle or a
   negative error code. */
/* 0x563dc8 */
int sndeng_start_voice_from_zone(char *entry, unsigned char *b, void *req_, int *z, char **src, int key, int vel, int rnd)
{
    signed char *req = (signed char *)req_;
    unsigned int handle;
    unsigned char *v;
    int idx, level, pan_mode, vel_pan, tmp, r;
    int *pitch_ofs;
    int vol_a, vol_b, vol_c;

    (void)entry;                    /* unused by the original too */
    vol_a = req[7];
    vol_b = req[8];
    vol_c = req[9];
    pan_mode = req[10];
    sndeng_add_zone_modifiers(z, src);
    level = ZI(z, 12);
    if (ZI(z, 13) != 0)
        level += snd_rand_signed_scaled(ZI(z, 13));
    if (level > 0x7f)
        level = 0x7f;
    else if (level < 0)
        level = 0;

    idx = sndeng_alloc_voice(ZI(z, 5), ZI(z, 11), (char)ZI(z, 6), &handle);
    if (idx < 0)
        return idx;
    v = VOICE(idx);

    v[0x33] = (unsigned char)ZI(z, 0x25);
    *(short *)(v + 0x5c) = (short)ZI(z, 0x10);
    *(short *)(v + 0x5c) -= (short)((ZI(z, 7) - key) * 100);
    if (ZI(z, 0x24) != 0)
        *(short *)(v + 0x5c) += (short)rnd;
    if (ZI(z, 0x11) != 0)
        *(short *)(v + 0x5c) += (short)snd_rand_signed_scaled(ZI(z, 0x11));
    VPTR(v, 0x44) = ZP(z, 0x12);
    VPTR(v, 0x48) = ZP(z, 0x15);
    VPTR(v, 0x4c) = ZP(z, 0x17);
    v[0xd] = (unsigned char)ZI(z, 0);
    *(int *)(v + 0x1c) = vol_b << 16;
    v[0x3d] = (unsigned char)vol_a;
    *(int *)(v + 0x14) = 0;
    if (v[0x33] != 1)
        vol_a = ((signed char)v[0x33]) * (vol_a - 0x40) + 0x40;
    vol_a = level + vol_a - 0x40;
    if (vol_a < 0)
        vol_a = 0;
    else if (vol_a > 0x7f)
        vol_a = 0x7f;
    if (VPTR(v, 0x48) != 0)
        vol_a = *(signed char *)(VPTR(v, 0x48) + vol_a);

    vel_pan = ZI(z, 14);
    if (ZI(z, 15) != 0)
        vel_pan += snd_rand_signed_scaled(ZI(z, 15));
    if (vel_pan > 0x7f)
        vel_pan = 0x7f;
    else if (vel_pan < -0x80)
        vel_pan = -0x80;
    v[0x2c] = (unsigned char)((vel_pan * vel) / 0x7f);
    v[0x2e] = (unsigned char)level;
    v[0xf] = (unsigned char)vol_a;
    *(short *)(v + 0x5a) = (short)(ZI(z, 10) * 100);
    v[0x2f] = (unsigned char)vol_c;
    VPTR(v, 0x40) = ZP(z, 0x19);
    *(int *)(v + 0x24) = ZI(z, 0x1c) << 16;
    v[0x31] = 0;
    v[0x30] = (unsigned char)ZI(z, 9);
    v[0x32] = (unsigned char)ZI(z, 8);
    pitch_ofs = (int *)VPTR(v, 0x40);
    *(int *)(v + 0x28) = *pitch_ofs;
    if (*(int *)(v + 0x28) < 0)
        *(int *)(v + 0x28) = 0x7fffffff;
    *(int *)(v + 0x20) = (int)((((int *)VPTR(v, 0x40))[1] << 16) - *(int *)(v + 0x24)) / *(int *)(v + 0x28);
    VPTR(v, 0x50) = ZP(z, 0x1d);
    VPTR(v, 0x54) = ZP(z, 0x20);
    v[0x38] = (unsigned char)ZI(z, 0x1e);
    v[0x39] = (unsigned char)ZI(z, 0x21);
    *(short *)(v + 0x58) = (short)ZI(z, 0x22);
    if (ZI(z, 0x1f) != 0)
        v[0x3a] = (unsigned char)(rand_step() % (unsigned int)ZI(z, 0x1e));
    else
        v[0x3a] = 0;
    if (ZI(z, 0x23) != 0)
        v[0x3b] = (unsigned char)(rand_step() % (unsigned int)ZI(z, 0x21));
    else
        v[0x3b] = 0;
    *(short *)(v + 0x60) = *(short *)(req + 0xc);
    *(short *)(v + 0x5e) = 0;
    sndeng_update_voice_pitch(idx);
    v[0xb] = (unsigned char)ZI(z, 0x1b);
    v[0x34] = (unsigned char)ZI(z, 0x13);
    v[0x35] = (unsigned char)pan_mode;
    v[0xa] = (unsigned char)req[4];
    *(short *)(v + 8) = *(short *)req;
    sndeng_update_voice_volume(idx);

    tmp = ((signed char)v[0x34] * DAT_009f033c * (signed char)v[0x35]) / 0x3f01;
    r = snd_start_sample_from_header(b, ZI(z, 0), idx, vol_a,
                                     (signed char)v[0x2d], *(unsigned short *)(v + 0x62), tmp,
                                     *(unsigned short *)(req + 0x10), *(short *)(req + 0x12),
                                     req[0xb] == 0);
    if (r < 0) {
        sndeng_release_voice_state(idx);
        return r;
    }
    return (int)handle;
}

/* Walks the chunk list of a sound entry (tag 0xfd = sample header, 0xfe = end of a zone, other
   tags < 0x26 = zone parameters), starts one voice per zone whose velocity/key ranges match the
   request `req` and links the voices of a multi-zone note into a group (voice +0x36/+0x37).
   Returns the handle of the last voice, -8 for a NULL entry, -9 if no zone matched, or the
   negative error of a failed start (all voices started so far are stopped again). */
/* 0x564154 */
int sndeng_play_entry(char *entry, int *req_)
{
    signed char *req = (signed char *)req_;
    ZoneWord z[0x26];       /* zone block (defaults + chunk values; words of pointer size, R09b) */
    char *params[0x26];     /* parameter block (addresses of the chunk values) */
    unsigned int handles[32];
    unsigned char *cursor;
    unsigned char *last_hdr;
    unsigned int tag;
    int value;
    unsigned char *data;
    int key, vel;
    int result = -9;
    int nvoices = 0;
    int rnd = 0;
    unsigned char *last_voice = NULL;
    unsigned char gen;
    int off = 0;

    if (entry == 0)
        return -8;
    key = req[5];
    vel = req[6];
    if ((*(unsigned char *)(entry + 3) & 2) == 0)
        cursor = (unsigned char *)(entry + 4);
    else
        cursor = (unsigned char *)(entry + 8);
    sndeng_init_zone_header((int *)z);
    sndeng_reset_zone_params((int *)z, params);
    snd_lock();
    gen = (unsigned char)sndeng_next_voice_generation();
    last_hdr = NULL;
    while (snd_hdr_next_tag(&cursor, &tag, &value, &data) != 0) {
        if (tag == 0xfd) {
            last_hdr = cursor;
            continue;
        }
        if (tag == 0xfe) {
            if (vel < z[1].i || vel > z[2].i || key < z[3].i || key > z[4].i) {
                sndeng_reset_zone_params((int *)z, params);
            } else {
                result = sndeng_start_voice_from_zone(entry, last_hdr, req, (int *)z, params, key, vel, rnd);
                if (result < 0)
                    goto fail;
                handles[off / 4] = (unsigned int)result;
                off += 4;
                nvoices++;
                sndeng_reset_zone_params((int *)z, params);
            }
        } else if ((int)tag < 0x26) {
            z[tag].i = value;
            params[tag] = (char *)data;
            if (tag == 0x24)
                rnd = snd_rand_signed_scaled(value);
        }
    }
    if (vel >= z[1].i && vel <= z[2].i && key >= z[3].i && key <= z[4].i) {
        result = sndeng_start_voice_from_zone(entry, last_hdr, req, (int *)z, params, key, vel, rnd);
        if (result < 0)
            goto fail;
        handles[off / 4] = (unsigned int)result;
        nvoices++;
    }
    if (nvoices == 0)
        goto fail;
    if (nvoices == 1) {
        int idx = (int)sndeng_voice_index_from_handle(handles[0]);
        if (idx >= 0) {
            VOICE(idx)[0x37] = 0;
            VOICE(idx)[0x36] = 0;
        }
    } else {
        int i;
        for (i = 0; i < nvoices; i++) {
            int idx = (int)sndeng_voice_index_from_handle(handles[i]);
            if (idx >= 0) {
                last_voice = VOICE(idx);
                last_voice[0x36] = 0;
                last_voice[0x37] = gen;
            }
        }
        last_voice[0x36] = 1;       /* crashes if no handle was valid, like the original */
    }
    snd_unlock();
    return result;

fail:
    snd_unlock();
    {
        int i;
        for (i = 0; i < nvoices; i++)
            snd_stop_voice(handles[i]);
    }
    return result;
}

/* Creates the 3D/direct buffer of every sample header chunk (tag 0xfd) of an entry; flags the
   entry as registered (bit 0 of entry[3]) if the last buffer was created. Returns that last
   result (-1 if there was no sample chunk). */
/* 0x5644ac */
int sndeng_register_entry(char *entry, void *arg, void *arg2)
{
    unsigned char *cursor;
    unsigned int tag;
    int value;
    unsigned char *data;
    int result = -1;

    if ((*(unsigned char *)(entry + 3) & 2) == 0)
        cursor = (unsigned char *)(entry + 4);
    else
        cursor = (unsigned char *)(entry + 8);
    while (snd_hdr_next_tag(&cursor, &tag, &value, &data) != 0) {
        if (tag == 0xfd)
            result = call_create_3d_buffer(cursor, (char *)arg, arg2);
    }
    if (result >= 0)
        *(unsigned char *)(entry + 3) |= 1;
    return result;
}

/* Removes the direct buffer of every sample header chunk of an entry and clears its
   registered bit. */
/* 0x564520 */
void sndeng_unregister_entry(char *entry, void *arg)
{
    unsigned char *cursor;
    unsigned int tag;
    int value;
    unsigned char *data;

    if ((*(unsigned char *)(entry + 3) & 2) == 0)
        cursor = (unsigned char *)(entry + 4);
    else
        cursor = (unsigned char *)(entry + 8);
    while (snd_hdr_next_tag(&cursor, &tag, &value, &data) != 0) {
        if (tag == 0xfd)
            call_remove_direct_buf(cursor, arg);
    }
    *(unsigned char *)(entry + 3) &= 0xfe;
}

/* Runs the engine callback g_sndeng_callback(a) under the thread-create critical section (unless
   called from the timer thread). Without a callback only flags "done" and signals the event.
   `b` of names.tsv is a phantom: the original preserves EDX. */
/* 0x564590 */
void sndeng_run_callback_locked(int a)
{
    int lock = (thread_is_current(0) == 0);

    if ((*(HANDLE *)&g_callback_event) == NULL)
        (*(HANDLE *)&g_callback_event) = event_create();
    if ((*(sndeng_cb_fn *)&g_sndeng_callback) != NULL) {
        if (lock)
            CS_ENTER((*(CRITICAL_SECTION * *)&g_thread_create_cs));
        g_callback_done = 0;
        (*(sndeng_cb_fn *)&g_sndeng_callback)(a);
        if (lock)
            CS_LEAVE((*(CRITICAL_SECTION * *)&g_thread_create_cs));
        return;
    }
    g_callback_done = 1;
    event_set_arg2(0, (*(HANDLE *)&g_callback_event));
}

/* If a callback and the timer exist: run it, then wait until it finished. The original's second
   half is the shared body of sndeng_wait_callback_done. */
/* 0x564690 */
void sndeng_pump_callback(unsigned int a)
{
    if ((*(sndeng_cb_fn *)&g_sndeng_callback) != NULL && g_timer_rate_hz != 0) {
        sndeng_run_callback_locked((int)a);
        sndeng_wait_callback_done();
    }
}

/* no-op, called from the sound engine init (1 byte: too small to hook) */
/* 0x5646b0 */
void sndeng_stub_nop(void)
{
}

/* Waits for the callback: from the timer thread polls (thread_sleep + timer_dispatch) until it
   is done, from another thread blocks on the event. */
/* 0x5646c0 */
void sndeng_wait_callback_done(void)
{
    if (thread_is_current(0) == 0) {
        if ((*(HANDLE *)&g_callback_event) != NULL)
            event_wait((*(HANDLE *)&g_callback_event));
    } else {
        while ((*(HANDLE *)&g_callback_event) != NULL && g_callback_done == 0) {
            thread_sleep(1);
            timer_dispatch(0);
        }
    }
}

/* 0x5646f0 */
int sndeng_stub_return_1000(void)
{
    return 1000;
}

/* 0x564700 */
int sndeng_stub_return_0(void)
{
    return 0;
}
