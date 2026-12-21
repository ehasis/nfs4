/* seg201: vector length and angle between two vectors. */
#include "nfs4.h"
#include <math.h>


/* cc_sqrt(x*x + y*y + z*z), unrounded x87 result */
/* 0x547600 */
double vec3_length(float *v)
{
    return cc_sqrt((double)v[0] * v[0] + (double)v[1] * v[1] + (double)v[2] * v[2]);
}
