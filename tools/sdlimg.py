"""Images for the Python tools, through the SDL3 library the game uses (spec A15): no package of Python is needed.
An image is Img(w, h, px), px being RGBA bytes from the top left."""
import ctypes as C
import glob
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RGBA32, BGRA32 = 0x16762004, 0x16362004         # SDL_PIXELFORMAT_ABGR8888, ARGB8888 (little-endian)
NEAREST, LINEAR = 0, 1


class Surface(C.Structure):
    _fields_ = [('flags', C.c_uint32), ('format', C.c_uint32), ('w', C.c_int), ('h', C.c_int), ('pitch', C.c_int),
                ('pixels', C.c_void_p)]


def _load():
    if sys.platform.startswith('linux'):
        names = ['libSDL3.so.0']
    else:
        names = sorted(glob.glob(os.path.join(ROOT, 'ext', 'sdl3-mingw', '*', 'x86_64-w64-mingw32', 'bin', 'SDL3.dll'))) \
            + glob.glob(os.path.join(ROOT, 'build', '*', 'SDL3.dll'))
    for n in names:
        try:
            lib = C.CDLL(n)
            break
        except OSError:
            continue
    else:
        sys.exit('SDL3 not found: build the game first (BUILDING.md)')
    ps = C.POINTER(Surface)
    for name, res, args in (('SDL_LoadPNG', ps, [C.c_char_p]), ('SDL_SavePNG', C.c_bool, [ps, C.c_char_p]),
                            ('SDL_ConvertSurface', ps, [ps, C.c_uint32]), ('SDL_DestroySurface', None, [ps]),
                            ('SDL_ScaleSurface', ps, [ps, C.c_int, C.c_int, C.c_int]),
                            ('SDL_CreateSurfaceFrom', ps, [C.c_int, C.c_int, C.c_uint32, C.c_void_p, C.c_int]),
                            ('SDL_GetError', C.c_char_p, [])):
        f = getattr(lib, name)
        f.restype, f.argtypes = res, args
    return lib


_sdl = None


def sdl():
    global _sdl
    if _sdl is None:
        _sdl = _load()
    return _sdl


class Img:
    def __init__(self, w, h, px=None):
        self.w, self.h = w, h
        self.px = bytearray(w * h * 4) if px is None else px
        assert len(self.px) == w * h * 4

    def _surface(self):
        buf = (C.c_char * len(self.px)).from_buffer(self.px if isinstance(self.px, bytearray) else bytearray(self.px))
        s = sdl().SDL_CreateSurfaceFrom(self.w, self.h, RGBA32, C.addressof(buf), self.w * 4)
        return s, buf

    @staticmethod
    def _take(s):
        """the pixels of a surface, which goes"""
        if not s:
            raise OSError(sdl().SDL_GetError().decode())
        c = sdl().SDL_ConvertSurface(s, RGBA32)
        sdl().SDL_DestroySurface(s)
        if not c:
            raise OSError(sdl().SDL_GetError().decode())
        w, h, pitch = c[0].w, c[0].h, c[0].pitch
        raw = C.string_at(c[0].pixels, pitch * h)
        sdl().SDL_DestroySurface(c)
        if pitch != w * 4:
            raw = b''.join(raw[y * pitch:y * pitch + w * 4] for y in range(h))
        return Img(w, h, bytearray(raw))

    @staticmethod
    def load(path):
        return Img._take(sdl().SDL_LoadPNG(os.fspath(path).encode('utf-8')))

    def save(self, path):
        os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
        s, _buf = self._surface()
        ok = sdl().SDL_SavePNG(s, os.fspath(path).encode('utf-8'))
        sdl().SDL_DestroySurface(s)
        if not ok:
            raise OSError('%s: %s' % (path, sdl().SDL_GetError().decode()))

    def scaled(self, w, h, mode=LINEAR):
        """every channel by itself: the color of transparent texels counts like the others"""
        if (w, h) == (self.w, self.h):
            return Img(w, h, bytearray(self.px))
        if mode == LINEAR and (w < self.w or h < self.h):       # by halves: linear alone would skip texels
            im = self
            while im.w >= 2 * w or im.h >= 2 * h:
                im = im._scale(max(w, im.w // 2), max(h, im.h // 2), mode)
            return im._scale(w, h, mode)
        return self._scale(w, h, mode)

    def _scale(self, w, h, mode):
        s, _buf = self._surface()
        r = sdl().SDL_ScaleSurface(s, w, h, mode)
        sdl().SDL_DestroySurface(s)
        return Img._take(r)

    def crop(self, x, y, w, h):
        out = bytearray()
        for j in range(y, y + h):
            out += self.px[(j * self.w + x) * 4:(j * self.w + x + w) * 4]
        return Img(w, h, out)

    def paste(self, im, x, y):
        for j in range(im.h):
            if 0 <= y + j < self.h:
                n = min(im.w, self.w - x)
                self.px[((y + j) * self.w + x) * 4:((y + j) * self.w + x + n) * 4] = im.px[j * im.w * 4:(j * im.w + n) * 4]

    def plane(self, c):
        return bytes(self.px[c::4])

    def set_plane(self, c, data):
        self.px[c::4] = data
