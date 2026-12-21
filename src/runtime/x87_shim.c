/* x87_shim.c: the SSE side of the x87 build of verification of x86-64 (spec R09b T01, D18). The only file of that
   build compiled with SSE (CMakeLists.txt, NFS4_X87): it takes the floats by their bits in an integer, from code built
   with -mno-sse (src/include/x87_shim.h), and makes the real call with the SSE ABI of the UCRT and SDL. */
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_mouse.h>

typedef union { double d; uint64_t u; } ShimD;
typedef union { float f; uint32_t u; } ShimF;

static double d_of(uint64_t u) { ShimD v; v.u = u; return v.d; }
static uint64_t u_of(double d) { ShimD v; v.d = d; return v.u; }

uint64_t x87shim_floor(uint64_t x) { return u_of(floor(d_of(x))); }
uint64_t x87shim_ceil(uint64_t x) { return u_of(ceil(d_of(x))); }
uint64_t x87shim_exp(uint64_t x) { return u_of(exp(d_of(x))); }
uint64_t x87shim_fmod(uint64_t x, uint64_t y) { return u_of(fmod(d_of(x), d_of(y))); }
uint64_t x87shim_pow(uint64_t x, uint64_t y) { return u_of(pow(d_of(x), d_of(y))); }
uint64_t x87shim_atof(const char *s) { return u_of(atof(s)); }
uint64_t x87shim_strtod(const char *s, char **end) { return u_of(strtod(s, end)); }

uint64_t x87shim_difftime(time_t a, time_t b) { return u_of(difftime(a, b)); }

uint32_t x87shim_SDL_GetWindowPixelDensity(SDL_Window *w)
{
    ShimF v;
    v.f = SDL_GetWindowPixelDensity(w);
    return v.u;
}

void x87shim_SDL_WarpMouseInWindow(SDL_Window *w, uint32_t x, uint32_t y)
{
    ShimF a, b;
    a.u = x;
    b.u = y;
    SDL_WarpMouseInWindow(w, a.f, b.f);
}
