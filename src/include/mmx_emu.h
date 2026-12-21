/* mmx_emu.h: the MMX arithmetic of the mixer kernels, lane by lane in portable C (spec R06 T09, D1, D13).
   Each macro is one lane of the instruction it is named after; the kernels loop over the lanes. The arguments
   are evaluated more than once: pass plain values. Tested against the real instructions by the difftest's
   src/test/seg469_mixs16m.c, until spec R07 (tag compat-original). */
#ifndef MMX_EMU_H
#define MMX_EMU_H

/* a 32-bit value saturated to a signed word */
#define MMX_SAT16(x)        ((short)((x) > 32767 ? 32767 : (x) < -32768 ? -32768 : (x)))
/* paddsw: signed words added with saturation */
#define MMX_PADDSW(a, b)    MMX_SAT16((int)(short)(a) + (int)(short)(b))
/* pmulhw: high word of the signed product */
#define MMX_PMULHW(a, b)    ((short)(((int)(short)(a) * (int)(short)(b)) >> 16))
/* psrlw: logical shift right of a word */
#define MMX_PSRLW(a, n)     ((short)((unsigned short)(a) >> (n)))
/* packuswb: a signed word to an unsigned byte with saturation */
#define MMX_PACKUSWB(a)     ((unsigned char)((short)(a) < 0 ? 0 : (short)(a) > 255 ? 255 : (short)(a)))
/* a volume byte as the mixer keeps it in a word lane: (v & 0xff) << 8 */
#define MMX_VOLW(v)         ((short)(((unsigned int)(v) & 0xff) << 8))


/* emms. The C kernels use no MMX; MMX_EMMS keeps the emms of the functions that did one (mix_zero_dwords,
   mix_emms_nop), for the MMX assembly that is still in the original image and counts on it */
#include "cc.h"
#define MMX_EMMS()          cc_emms()

#endif
