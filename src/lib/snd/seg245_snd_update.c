/* seg245: sound engine tick (snd_update_voices), sound lock and update callback table. */
#include "nfs4.h"
#include "plat_win32.h"

#define VOICES          ((unsigned char *)&g_voice_base)   /* voice table: 32 x 100 bytes */
#define VOICE(i)        (VOICES + (i) * 100)
#define VI(v, off)      (*(int *)((v) + (off)))
#define VPTR(v, off)    (*(char **)PSLOT_DATA((v) + (off)))   /* a pointer slot of the voice (+0x40..+0x54), in the data block (R09b) */
#define fn_54937c       ((void (*)(void))(uintptr_t)snd_stop_driver_nop)    /* empty function in the original (just `ret`) */

typedef void (*snd_update_cb_t)(int);

/* periodic engine tick: runs the update callbacks, then per live voice steps the pitch/vibrato
   counters (+0x3b/+0x3a), the volume ramp (+0x14 step, +0x18 target, +0x1c current), the envelope
   (+0x20 step, +0x24 value, +0x28 remaining ticks, +0x40 table of {ticks, value} pairs) and stops
   voices whose volume fell below 0 or whose envelope ended. */
/* 0x54b760 */
void snd_update_voices(void)
{
    int i, k, update;
    unsigned char *v;
    int *e;

    g_snd_tick8++;
    g_snd_dword_9ef378++;
    fn_54937c();
    for (k = 0; k < g_snd_ncb; k++)
        ((snd_update_cb_t)(&g_snd_cbtab)[k])(k * 4);

    for (i = 0; i < 32; i++) {
        v = VOICE(i);
        if (v[0xc] != 1 || VI(v, 0) < 0)
            continue;
        if (VPTR(v, 0x54) != 0) {
            v[0x3b] = (unsigned char)(v[0x3b] + 1);
            if (v[0x3b] >= v[0x39])
                v[0x3b] = 0;
            *(short *)(v + 0x5e) = 0;
            sndeng_update_voice_pitch(i);
            sndeng_set_voice_rate(i, *(unsigned short *)(v + 0x62));
        }
        update = 0;
        if (VPTR(v, 0x50) != 0) {
            v[0x3a] = (unsigned char)(v[0x3a] + 1);
            update = 1;
            if (v[0x3a] >= v[0x38])
                v[0x3a] = 0;
        }
        if (VI(v, 0x14) != 0) {
            update = 1;
            VI(v, 0x1c) = VI(v, 0x1c) + VI(v, 0x14);
            if (VI(v, 0x14) < 0) {
                if (VI(v, 0x1c) <= VI(v, 0x18)) {
                    VI(v, 0x14) = 0;
                    VI(v, 0x1c) = VI(v, 0x18);
                }
            } else if (VI(v, 0x1c) >= VI(v, 0x18)) {
                VI(v, 0x14) = 0;
                VI(v, 0x1c) = VI(v, 0x18);
            }
            if (VI(v, 0x1c) < 0) {
                snd_stop_voice(VI(v, 0));
                continue;
            }
        }
        if (VI(v, 0x20) != 0) {
            VI(v, 0x24) += VI(v, 0x20);
            update = 1;
        }
        if (VI(v, 0x28) == 0) {
            v[0x31] = (unsigned char)(v[0x31] + 1);
            if (!((signed char)v[0x31] < (signed char)v[0x30])) {
                snd_stop_voice(VI(v, 0));
                continue;
            }
            e = (int *)(VPTR(v, 0x40) + (*(signed char *)(v + 0x31)) * 8);
            VI(v, 0x28) = e[0];
            if (VI(v, 0x28) < 0)
                VI(v, 0x28) = 0x7fffffff;
            VI(v, 0x20) = ((e[1] << 16) - VI(v, 0x24)) / VI(v, 0x28);
        }
        VI(v, 0x28)--;
        if (update) {
            sndeng_update_voice_volume(i);
            if (VI(v, 0) >= 0)
                sndeng_update_voice_pan(i, *(signed char *)(v + 0x2d));
        }
    }
    g_snd_tick8--;
}

/* enters the sound critical section and counts the nesting depth */
/* 0x54b904 */
void snd_lock(void)
{
    CS_ENTER((*(CRITICAL_SECTION * *)&g_snd_cs));
    g_snd_lock_depth++;
}

/* 0x54b91c */
void snd_unlock(void)
{
    g_snd_lock_depth--;
    CS_LEAVE((*(CRITICAL_SECTION * *)&g_snd_cs));
}

/* appends cb to the update callback table */
/* 0x54b934 */
void snd_add_update_callback(void *cb)
{
    (&g_snd_cbtab)[g_snd_ncb] = cb;
    g_snd_ncb++;
}

/* removes cb from the table (shifting the rest down); unknown callbacks are ignored */
/* 0x54b950 */
void snd_remove_update_callback(void *cb)
{
    int i = 0;

    for (;;) {
        if (i >= g_snd_ncb)
            return;
        if ((&g_snd_cbtab)[i] == cb)
            break;
        i++;
    }
    g_snd_ncb--;
    for (; i < g_snd_ncb; i++)
        (&g_snd_cbtab)[i] = (&g_snd_cbtab)[i + 1];
}
