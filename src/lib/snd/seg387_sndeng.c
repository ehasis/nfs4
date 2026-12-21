/* seg387: sound engine effects (reverb) init. */
#include "nfs4.h"


typedef int (__stdcall *direct_fxinit_fn)(int, int, int);   /* callee pops its arguments */

void snd_fx_chan_hook(unsigned char *, int, void *, int);
void snd_fx_post_init(void);
void snd_fx_pre_out(int, void *);
/* Initialises the effects of the direct sound layer (enable, plus two engine words); when
   enabling, also resets the software reverb delay lines and installs its kernels. `a`, `b`, `c`
   of names.tsv are phantoms: only EAX is read, the others are pushed and preserved. */
/* 0x568500 */
void sndeng_fx_init(int enable)
{
    ((direct_fxinit_fn)(*(void * *)&p_iSNDdirectfxinit))(enable, DAT_009f0340, DAT_009f0344);
    if (enable != 0) {
        mix_init_delay_lines(g_mix_rate);
        g_mx_post_init_fn = (void *)(uintptr_t)snd_fx_post_init;
        g_mx_chan_hook_fn = (void *)(uintptr_t)snd_fx_chan_hook;
        g_mx_pre_out_fn = (void *)(uintptr_t)snd_fx_pre_out;
    }
}

/* Registers sndeng_fx_init as the fx init hook (0x9e6dbc) and runs it right away with
   `enable` if the engine is up. Always returns 0. `a` (EAX) is unused; EBX/ECX are not read. */
/* 0x568558 */
int sndeng_set_fx_init_hook(int a, int enable)
{
    (void)a;
    g_snd_pre_start_cb = (void *)(uintptr_t)sndeng_fx_init;
    if (snd_ready_flag != 0)
        sndeng_fx_init(enable);
    return 0;
}

/* 0x568570 */
int sndeng_stub_return_0b(void)
{
    return 0;
}
