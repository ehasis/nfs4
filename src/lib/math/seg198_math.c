/* seg198: x87 math primitives (float mul/div/sqrt, sin/cos/tan in revolutions, atan2). */
#include "nfs4.h"
#include <math.h>



/* a * b, result left unrounded in ST0 */
/* 0x547180 */
double math_fmul(float a, float b)
{
    return (double)a * b;
}

/* a / b, result left unrounded in ST0 */
/* 0x547190 */
double math_fdiv(float a, float b)
{
    return (double)a / b;
}

/* 1 / a */
/* 0x5471a0 */
double math_frecip(float a)
{
    return 1.0 / a;
}

/* Despite the name this is fsqrt (math_fpass is probably a mis-name for math_fsqrt) */
/* 0x5471b0 */
double math_fpass(float x)
{
    return cc_sqrt((double)x);
}

/* sin of an angle in revolutions */
/* 0x5471c0 */
double sin_rev(float turns)
{
    return cc_sin((double)turns * g_turns_to_rad);
}

/* cos of an angle in revolutions */
/* 0x5471e0 */
double cos_rev(float turns)
{
    return cc_cos((double)turns * g_turns_to_rad_c);
}

/* both at once, stored as floats */
/* 0x547200 */
void sincos_rev(float *turns, float *out_sin, float *out_cos)
{
    *out_sin = (float)sin_rev(*turns);
    *out_cos = (float)cos_rev(*turns);
}

/* tan = sin / cc_cos (the original has a phantom eax saved; only the float is an argument) */
/* 0x547220 */
double tan_rev(float turns)
{
    float s, c;
    sincos_rev(&turns, &s, &c);
    return math_fdiv(s, c);
}

/* atan2(a, b) in revolutions (a = y, b = x) */
/* 0x547250 */
double math_atan2(float a, float b)
{
    return cc_atan2((double)a, (double)b) * g_rad_to_turns;
}
