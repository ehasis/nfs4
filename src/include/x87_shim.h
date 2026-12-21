/* x87_shim.h: the x87 build of verification of x86-64 (spec R09b T01, D18). Force-included (-include) in every file
   of that build but the shim itself (CMakeLists.txt, NFS4_X87).

   With -mno-sse the floats of x86-64 are x87, as on i686, and the traces of the network come out bit for bit (spec
   R09a T02); but in that ABI a float or double argument or result goes in an integer register, so a call with a float
   that leaves the code compiled so (the UCRT, SDL), which expects it in an SSE register, goes wrong. Each such call
   goes here instead: an inline wrapper turns the value into its bits in an integer, which both ABIs pass alike, and
   calls src/runtime/x87_shim.c, compiled with SSE, which makes the real call. tools/x87_scan.py (at the end of the build)
   lists the external functions with a float in the signature that the objects call, and fails on one not covered.

   Varargs need nothing: in the Windows x64 ABI a variadic double goes in the integer register, read from there. */
#ifndef X87_SHIM_H
#define X87_SHIM_H

#if defined(__x86_64__) && !defined(__SSE__)
#define NFS4_X87_SHIM 1

#include <stdint.h>
#include <math.h>
#include <time.h>

uint64_t x87shim_floor(uint64_t x);
uint64_t x87shim_ceil(uint64_t x);
uint64_t x87shim_exp(uint64_t x);
uint64_t x87shim_fmod(uint64_t x, uint64_t y);
uint64_t x87shim_pow(uint64_t x, uint64_t y);
uint64_t x87shim_atof(const char *s);
uint64_t x87shim_strtod(const char *s, char **end);
uint64_t x87shim_difftime(time_t a, time_t b);
struct SDL_Window;
uint32_t x87shim_SDL_GetWindowPixelDensity(struct SDL_Window *w);
void x87shim_SDL_WarpMouseInWindow(struct SDL_Window *w, uint32_t x, uint32_t y);

typedef union { double d; uint64_t u; } X87ShimD;
typedef union { float f; uint32_t u; } X87ShimF;

static inline double x87shim_d(uint64_t u) { X87ShimD v; v.u = u; return v.d; }
static inline uint64_t x87shim_u(double d) { X87ShimD v; v.d = d; return v.u; }

static inline double nfs4_x87_floor(double x) { return x87shim_d(x87shim_floor(x87shim_u(x))); }
static inline double nfs4_x87_ceil(double x) { return x87shim_d(x87shim_ceil(x87shim_u(x))); }
static inline double nfs4_x87_exp(double x) { return x87shim_d(x87shim_exp(x87shim_u(x))); }
static inline double nfs4_x87_fmod(double x, double y)
{
    return x87shim_d(x87shim_fmod(x87shim_u(x), x87shim_u(y)));
}
static inline double nfs4_x87_pow(double x, double y) { return x87shim_d(x87shim_pow(x87shim_u(x), x87shim_u(y))); }
static inline double nfs4_x87_atof(const char *s) { return x87shim_d(x87shim_atof(s)); }
static inline double nfs4_x87_strtod(const char *s, char **end) { return x87shim_d(x87shim_strtod(s, end)); }
static inline double nfs4_x87_difftime(time_t a, time_t b) { return x87shim_d(x87shim_difftime(a, b)); }
static inline void nfs4_x87_SDL_WarpMouseInWindow(struct SDL_Window *w, float x, float y)
{
    X87ShimF a, b;
    a.f = x;
    b.f = y;
    x87shim_SDL_WarpMouseInWindow(w, a.u, b.u);
}
static inline float nfs4_x87_SDL_GetWindowPixelDensity(struct SDL_Window *w)
{
    X87ShimF v;
    v.u = x87shim_SDL_GetWindowPixelDensity(w);
    return v.f;
}

#define floor(x) nfs4_x87_floor(x)
#define ceil(x) nfs4_x87_ceil(x)
#define exp(x) nfs4_x87_exp(x)
#define fmod(x, y) nfs4_x87_fmod(x, y)
#define pow(x, y) nfs4_x87_pow(x, y)
#define atof(s) nfs4_x87_atof(s)
#define strtod(s, e) nfs4_x87_strtod(s, e)
#define difftime(a, b) nfs4_x87_difftime(a, b)
/* fabs: a builtin, inline as the x87 fabs (tools/x87_scan.py would see a call)
   SDL_GetWindowPixelDensity, SDL_WarpMouseInWindow: by name in sdl_plat.c, and SDL_fabsf in sdl_video.c (the SDL
   header is included after this one, and would take the macro in its declaration) */

#endif
#endif
