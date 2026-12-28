#!/usr/bin/env python3
"""Makes high-resolution texture packs for the game (spec A15). The guide, with the whole procedure, is
docs/texture-packs.md; `texpack.py <command> --help` has the options.

    extract   run races without a window and write the game's textures and how they are used
    cars      take the pictures of every installed car from its file, in the game folder
    index     put the sessions of a dump together (after playing with [SDL] TextureDump)
    list      the textures, the ones that fill more of the screen first
    sheet     a picture with many textures and their names, to look at them together
    build     make the images as recipe.ini says, check them and write the pack
    check     only check the images of the pack
    compare   the same frame with and without the pack, side by side

The work folder (--work, default build/textures; never in git, it holds pictures of the game):
    dump/original/<hash>.png, dump/session-*.json    from the game
    textures.json                                    what is known of each texture
    recipe.ini                                       how to make the images (yours)
    manual/<hash>.png, svg/<hash>.svg                images and drawings made by hand or by another program
    made/<hash>.png                                  the images made
    packs/<name>/                                    the pack, ready for TexturePacks: Cars/<car>/<part>.<hash>.png,
                                                     Tracks/<track>/<hash>.png, as in the game's Data
"""
import argparse
import concurrent.futures as cf
import fnmatch
import glob
import hashlib
import json
import operator
import os
import re
import shlex
import shutil
import struct
import subprocess
import sys
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import localcfg  # noqa: E402
from sdlimg import LINEAR, NEAREST, Img  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MAX = 4096
DRIVER = b'\xbe\x96\x64\xff'           # the clothes of the driver, which the game paints for each AI driver (cardraw_recolor_texture)
DRIVERS = ('ffd573', '7d5415', 'fff9a0', 'b97a04', 'd2ca56', '965b5c', 'fffdfd', '80fffc')         # g_ai_assets_b
BANDS = (0x40, 0x80, 0xc4, 0xff)        # the paint of a car, by the alpha (src/include/platform/sdl_texpack.h)
PASS = ('alpha', 'filter', 'lodbias', 'color')          # from the recipe to pack.ini
IMAGE = re.compile(r'(?:.*\.)?[0-9a-f]{16}\.(png|dds)')    # as image_name of src/platform/sdl_texpack.c


class Error(Exception):
    pass


def die(msg):
    sys.exit('texpack: ' + msg)


def read_json(path):
    with open(path, encoding='utf-8') as f:
        return json.load(f)


def write_text(path, text):
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, 'w', encoding='utf-8', newline='') as f:
        f.write(text)


# ---- the textures ----

def index(work):
    out = {}
    for path in sorted(glob.glob(os.path.join(work, 'dump', 'session-*.json'))):
        d = read_json(path)
        for t in d['textures']:
            o = out.setdefault(t['hash'], dict(t, tags=[], area=0, places=[]))
            for k in ('paint', 'animated', 'scene', 'flat', 'repeat_u', 'repeat_v', 'mirror'):
                o[k] = bool(o[k] or t[k])
            o['blends'] |= t['blends']
            o['area'] += t['area']
            if d['tag'] not in o['tags']:
                o['tags'].append(d['tag'])
            p = [d.get('folder', ''), d.get('name', '')]        # where it is in Data; a session of playing does not know
            if p[0] and p not in o['places']:
                o['places'].append(p)
    if not out:
        die('no session in %s: run extract, or play with TextureDump' % os.path.join(work, 'dump'))
    for t in out.values():
        t['tags'].sort()
        t['places'].sort(key=lambda p: (p[0].lower(), p))
        if not t['tile'] and os.path.exists(original(work, t)):
            tileable(Img.load(original(work, t)), t)
    rows = sorted(out.values(), key=lambda t: (-t['area'], t['hash']))
    write_text(os.path.join(work, 'textures.json'), '[\n%s\n]\n' % ',\n'.join(json.dumps(t) for t in rows))
    return rows


def textures(work):
    path = os.path.join(work, 'textures.json')
    ts = read_json(path) if os.path.exists(path) else index(work)
    if any('places' not in t for t in ts):      # of an earlier version
        ts = index(work)
    d = os.path.join(work, 'manual')
    have = {os.path.splitext(f)[0] for f in os.listdir(d)} if os.path.isdir(d) else set()
    for t in ts:
        t['manual'] = t['hash'] in have         # there is an image made by hand
    return ts


def original(work, t):
    return os.path.join(work, 'dump', 'tiles' if t['tile'] else 'original', t['hash'] + '.png')


def seam(im, axis):
    """how much the opposite edges differ, and how much neighbors do inside: means of the color channels, as seen (times
    the alpha)"""
    w, h, px = im.w, im.h, im.px

    def line(i):
        if axis == 0:
            at = [(y * w + i) * 4 for y in range(h)]
        else:
            at = [(i * w + x) * 4 for x in range(w)]
        return [px[p + c] * px[p + 3] // 255 for p in at for c in range(3)]
    n = w if axis == 0 else h
    if n < 8:
        return 0.0, 0.0

    def diff(a, b):
        return sum(abs(p - q) for p, q in zip(a, b)) / len(a)
    inside = [diff(line(i), line(i + 1)) for i in range(1, n - 2, max(1, n // 16))]
    return diff(line(0), line(n - 1)), sum(inside) / len(inside)


def tileable(im, t):
    """tile_u, tile_v: the opposite edges meet, because the game repeats it or because they match in the original"""
    for axis, k in ((0, 'u'), (1, 'v')):
        edge, inside = seam(im, axis)
        t['tile_' + k] = bool(t['repeat_' + k] or (not t['paint'] and min(im.w, im.h) >= 16
                                                   and edge <= 1.5 * inside + 1))


def parse_match(text):
    """'scene=yes w>=64 tag=Uk*' -> tests on a texture"""
    tests = []
    for part in text.split():
        m = re.fullmatch(r'(\w+)(>=|<=|!=|=)(.+)', part)
        if not m:
            raise Error('match: %r is not key=value' % part)
        k, op, v = m.groups()
        if k not in ('tag', 'hash', 'w', 'h', 'alpha', 'paint', 'scene', 'flat', 'repeat_u', 'repeat_v', 'tile_u',
                     'tile_v', 'mirror', 'area', 'animated', 'manual'):
            raise Error('match: unknown key %r' % k)
        if op in ('>=', '<=') and k not in ('w', 'h', 'area'):
            raise Error('match: %s takes = or !=' % k)

        def test(t, k=k, op=op, v=v):
            x = t['tags'] if k == 'tag' else t.get(k)
            if op in ('>=', '<='):
                return x >= float(v) if op == '>=' else x <= float(v)
            if isinstance(x, bool):
                if v not in ('yes', 'no'):
                    raise Error('match: %s takes yes or no' % k)
                r = x == (v == 'yes')
            elif isinstance(x, list):
                r = any(fnmatch.fnmatch(i.lower(), v.lower()) for i in x)
            else:
                r = fnmatch.fnmatch(str(x), v.lower())
            return r == (op == '=')
        tests.append(test)
    return lambda t: all(f(t) for f in tests)


def usable(t):
    return not t['tile'] and not t['animated']


def select(work, a):
    ts = [t for t in textures(work) if usable(t) and (t['area'] > 0 or a.unseen)]
    f = parse_match(' '.join(a.match))
    return [t for t in ts if f(t)][:a.limit or None]


# ---- the game ----

def run_game(name, env, args, log, build):
    e = dict(os.environ)
    for k in list(e):
        if k.startswith('SDL3THRASH_TEXTURE'):
            del e[k]
    e['SDL3THRASH_TEXTURE_PACKS'] = 'none'   # the sandbox has the player's nfs4.ini, with the packs installed
    e.update(env)
    cmd = [sys.executable, '-I', os.path.join(ROOT, 'tools', 'headless_run.py'), '--sandbox', name, '--det', '--driver',
           'builtin', '--timeout', '280'] + (['--build', build] if build else []) + ['--', '--race', '--exit'] + args
    os.makedirs(os.path.dirname(log), exist_ok=True)
    with open(log, 'w', encoding='utf-8') as f:
        return subprocess.run(cmd, env=e, cwd=ROOT, stdout=f, stderr=f, check=False).returncode


def place(t):
    """(folder in the pack, name before the hash or ''): a car, a track, or Shared for what several tracks have"""
    cars = [p for p in t['places'] if p[0].startswith('Cars/')]
    if cars:                                    # the same picture in several cars is there once, in the first
        return tuple(cars[0])
    if t['paint']:
        return 'Cars/Shared', ''
    folders = {p[0] for p in t['places']}
    return ('Shared' if not folders else folders.pop() if len(folders) == 1 else 'Tracks/Shared'), ''


def track_folder(track):
    """the folder of a track, with the capital letters it has in the game; '' when --track is a number"""
    game = localcfg.get('game_dir')
    base = os.path.join(localcfg.native(game), 'Data', 'Tracks') if game else ''
    names = os.listdir(base) if os.path.isdir(base) else []
    return next(('Tracks/' + n for n in names if n.lower() == track.lower()), '')


def cmd_extract(a):
    runs = []
    for track in a.track or ['Uk']:
        for v in a.variant or ['']:
            opts = ['--' + x for x in v.split('+') if x]
            for car in a.car or [None]:
                tag = '-'.join(x for x in (track, v.replace('+', '-'), car and 'car' + car) if x)
                runs.append((tag, track_folder(track), ['--track', track, '--auto', '--ticks', str(a.ticks), '--camera', a.camera] + opts
                             + (['--car', car, '--opponent-car', car] if car else [])))
    dump = os.path.join(a.work, 'dump')
    os.makedirs(dump, exist_ok=True)

    def one(i):
        tag, folder, args = runs[i]
        log = os.path.join(a.work, 'logs', tag + '.log')
        rc = run_game('tex%d' % i, {'SDL3THRASH_TEXTURE_DUMP': dump, 'SDL3THRASH_TEXTURE_DUMP_TAG': tag}, args, log,
                      a.build)
        path = os.path.join(dump, 'session-%s.json' % re.sub(r'[^A-Za-z0-9-]', '_', tag))
        ok = rc == 0 and os.path.exists(path)
        if ok:
            write_text(path, json.dumps(dict(read_json(path), folder=folder)))
        print('%s: %s' % (tag, 'ok' if ok else 'failed (%d), see %s' % (rc, log)), flush=True)
        return ok
    with cf.ThreadPoolExecutor(a.jobs) as ex:
        ok = all(list(ex.map(one, range(len(runs)))))
    n = index(a.work)
    print('%d textures, %d of them for a pack: %s' % (len(n), sum(map(usable, n)), os.path.join(a.work, 'textures.json')))
    return 0 if ok else 1


def texture_hash(w, h, bgra):
    q = 0xcbf29ce484222325
    for b in struct.pack('<2I', w, h) + bytes(bgra):
        q = (q ^ b) * 0x100000001b3 & 0xffffffffffffffff
    return '%016x' % q


def viv_files(path):
    """{name: bytes} of a .viv archive"""
    with open(path, 'rb') as f:
        d = f.read()
    if d[:4] != b'BIGF':
        raise Error('%s: not a BIGF archive' % path)
    out, p = {}, 16
    try:
        for _ in range(struct.unpack_from('>I', d, 8)[0]):
            at, size = struct.unpack_from('>2I', d, p)
            end = d.index(b'\0', p + 8)
            if at + size > len(d):
                raise ValueError
            out[d[p + 8:end].decode('latin-1').lower()] = d[at:at + size]
            p = end + 1
    except (struct.error, ValueError):
        raise Error('%s: a damaged archive' % path) from None
    return out


def read_tga(d):
    """an uncompressed 32-bit TGA, turned as the game does (mrc_init_object_tga)"""
    if len(d) < 18 or d[2] != 2 or d[16] != 32:
        raise Error('not an uncompressed 32-bit TGA')
    w, h = struct.unpack_from('<2H', d, 12)
    px = d[18 + d[0]:18 + d[0] + w * h * 4]
    if not w or not h or len(px) != w * h * 4:
        raise Error('a truncated TGA')
    rows = [px[y * w * 4:(y + 1) * w * 4] for y in range(h)]
    if not d[17] & 0x20:
        rows.reverse()
    if d[17] & 0x10:
        rows = [b''.join(r[x * 4:x * 4 + 4] for x in range(w - 1, -1, -1)) for r in rows]
    im = Img(w, h, bytearray(b''.join(rows)))
    im.px[0::4], im.px[2::4] = im.px[2::4], im.px[0::4]
    return im


def plain(im):
    """the picture of a car the game does not paint, as the driver gets it: 5 bits a color, and the texels there or not"""
    five = bytes(v & 0xf8 | v >> 5 for v in range(256))
    out = Img(im.w, im.h)
    for c in range(3):
        out.set_plane(c, im.plane(c).translate(five))
    out.set_plane(3, im.plane(3).translate(bytes(255 if v else 0 for v in range(256))))
    return out


def as_in_game(im, traffic, police):
    """[(end of the tag, picture, painted)]: the forms in which the driver sees the picture of a car file"""
    out = [] if traffic else [('', im, True)]
    if traffic or police:                       # traffic, and the police that the game drives
        out.append(('' if traffic else '-plain', plain(im), False))
    at = [i for i in range(0, len(im.px), 4) if im.px[i:i + 4] == DRIVER] if not traffic and not police else []
    for n, color in enumerate(DRIVERS if at else (), 1):
        o = Img(im.w, im.h, bytearray(im.px))
        for i in at:
            o.px[i:i + 3] = bytes.fromhex(color)
        out.append(('-driver%d' % n, o, True))
    return out


def one_car(args):
    """the pictures of a car.viv: [(tag, folder, name, what is known of it, picture)]"""
    folder, path = args
    name = folder.replace('/', '-')
    out = []
    files = viv_files(path)
    for f, d in sorted(files.items()):
        m = re.fullmatch(r'(?:(car|hel|dash)(\d?)00|(uk|fran|germ|aus))\.tga', f)
        if not m:
            continue
        part = m.group(3) or ('dash' if m.group(1) == 'dash' else m.group(2) and 'upgrade' + m.group(2))
        tag = 'file-' + name + ('-' + part if part else '')
        try:
            im = read_tga(d)
        except Error as e:
            raise Error('%s: %s: %s' % (path, f, e)) from None
        for end, im, paint in as_in_game(im, name.upper().startswith('TRAFFIC'), 'cop.fce' in files and part != 'dash'):
            px = bytearray(im.px)
            px[0::4], px[2::4] = px[2::4], px[0::4]
            h = texture_hash(im.w, im.h, px)
            a = set(im.plane(3))
            t = dict(hash=h, w=im.w, h=im.h, alpha='opaque' if a == {255} else 'cutout' if a <= {0, 255} else 'blend',
                     paint=paint, tile=False, animated=False, scene=True, flat=False, repeat_u=False, repeat_v=False,
                     mirror=False, blends=0, area=1)
            out.append((tag + end, 'Cars/' + folder, (part or '') + end.replace('-', '' if not part else '-') or 'body', t, im))
    return out


def cmd_cars(a):
    game = a.game or localcfg.get('game_dir')
    if not game:
        die('no game folder: set game_dir in local.cfg')
    base = os.path.join(localcfg.native(game), 'Data', 'Cars')
    todo = []
    for d, _, files in os.walk(base):
        todo += [(os.path.relpath(d, base).replace(os.sep, '/'), os.path.join(d, f)) for f in files if f.lower() == 'car.viv']
    if a.car:
        todo = [t for t in todo if any(fnmatch.fnmatch(t[0].lower().replace('/', '-'), c.lower()) for c in a.car)]
    if not todo:
        die('no car.viv in %s' % base)
    dump = os.path.join(a.work, 'dump')
    os.makedirs(os.path.join(dump, 'original'), exist_ok=True)
    try:
        with cf.ProcessPoolExecutor(a.jobs) as ex:
            got = [x for r in ex.map(one_car, sorted(todo)) for x in r]
    except Error as e:
        die(str(e))
    done = set()
    for tag, folder, name, t, im in got:                      # written here: two cars may have the same picture
        if t['hash'] not in done:
            im.save(os.path.join(dump, 'original', t['hash'] + '.png'))
        done.add(t['hash'])
        write_text(os.path.join(dump, 'session-%s.json' % tag), json.dumps({'tag': tag, 'folder': folder, 'name': name, 'textures': [t]}))
    index(a.work)
    print('%d cars, %d pictures, %d different' % (len(todo), len(got), len(done)))
    return 0


def cmd_index(a):
    n = index(a.work)
    print('%d textures, %d of them for a pack' % (len(n), sum(map(usable, n))))
    return 0


def cmd_list(a):
    ts = select(a.work, a)
    if a.json:
        print(json.dumps(ts, indent=1))
        return 0
    print('hash              size     alpha   area(k)  flags')
    for t in ts:
        flags = [k for k in ('paint', 'scene', 'flat', 'tile_u', 'tile_v', 'mirror') if t.get(k)]
        print('%s %4dx%-4d %-7s %8d  %s  [%s]' % (t['hash'], t['w'], t['h'], t['alpha'], t['area'] // 1000,
                                                  ' '.join(flags), ' '.join(t['tags'])))
    print('%d textures' % len(ts))
    return 0


FONT = {'0': 0x7b6f, '1': 0x2c97, '2': 0x73e7, '3': 0x73cf, '4': 0x5bc9, '5': 0x79cf, '6': 0x79ef, '7': 0x7249,
        '8': 0x7bef, '9': 0x7bcf, 'a': 0x7bed, 'b': 0x6bae, 'c': 0x7927, 'd': 0x6b6e, 'e': 0x79e7, 'f': 0x79e4}


def write_label(im, text, x, y, z=2):
    for ch in text:
        bits = FONT.get(ch, 0)
        for i in range(15):
            if bits >> (14 - i) & 1:
                im.paste(Img(z, z, bytearray(b'\xff' * (z * z * 4))), x + i % 3 * z, y + i // 3 * z)
        x += 4 * z


def cmd_sheet(a):
    ts = select(a.work, a)
    cell, gap = a.cell, 8
    cell_w = max(cell, 16 * 8)
    cols = max(1, a.width // (cell_w + gap))
    rows = (len(ts) + cols - 1) // cols
    if rows == 0:
        die('no texture matches')
    out = Img(cols * (cell_w + gap), rows * (cell + gap + 14), bytearray(b'\x60\x30\x60\xff') * (cols * (cell_w + gap) * rows
                                                                                           * (cell + gap + 14)))
    for i, t in enumerate(ts):
        path = os.path.join(a.work, 'made', t['hash'] + '.png') if a.made else original(a.work, t)
        if not os.path.exists(path):
            continue
        im = Img.load(path)
        k = min(cell / im.w, cell / im.h)
        im = im.scaled(max(1, int(im.w * k)), max(1, int(im.h * k)), LINEAR if a.made or k < 1 else NEAREST)
        if t['paint']:                          # its alpha tells the paint: the colors, all of them
            im.set_plane(3, b'\xff' * (im.w * im.h))
        else:
            al = im.plane(3)
            for c, back in enumerate((0x60, 0x30, 0x60)):
                im.set_plane(c, bytes((p * q + back * (255 - q)) // 255 for p, q in zip(im.plane(c), al)))
            im.set_plane(3, b'\xff' * len(al))
        x, y = i % cols * (cell_w + gap), i // cols * (cell + gap + 14)
        out.paste(im, x, y)
        write_label(out, t['hash'], x, y + cell + 2)
    out.save(a.out)
    print('%s: %d textures, %dx%d' % (a.out, len(ts), out.w, out.h))
    return 0


# ---- the recipe ----

def read_ini(path):
    """[(section, {key: value}, line)]; ';' and '#' at the start of a line, or ';' after a blank, start a comment"""
    out = []
    try:
        with open(path, encoding='utf-8-sig') as f:
            lines = f.read().split('\n')
    except OSError as e:
        raise Error(str(e))
    for i, line in enumerate(lines, 1):
        line = re.sub(r'(^|\s);.*', '', line).strip()
        if not line or line[0] == '#':
            continue
        if line[0] == '[' and line[-1] == ']':
            out.append((line[1:-1].strip(), {}, i))
        elif '=' in line and out:
            k, v = line.split('=', 1)
            out[-1][1][k.strip().lower()] = v.strip()
        else:
            raise Error('%s, line %d: %s' % (path, i, line))
    return out


def read_recipe(work, path=None):
    path = path or os.path.join(work, 'recipe.ini')
    r = {'name': 'pack', 'scale': 4, 'max': 2048, 'methods': {}, 'groups': [], 'same': {}, 'dds': None}
    for name, kv, line in read_ini(path):
        where = '%s, [%s]' % (path, name)
        if name == 'pack':
            r['name'] = kv.get('name', r['name'])
            r['scale'], r['max'] = int(kv.get('scale', r['scale'])), int(kv.get('max', r['max']))
            r['dds'] = kv.get('dds')
            if not re.fullmatch(r'[\w-]+', r['name']) or not 1 <= r['scale'] <= 32 or not 4 <= r['max'] <= MAX:
                raise Error('%s: a bad name, scale (1 to 32) or max (up to %d)' % (where, MAX))
        elif name == 'same':
            for k, v in kv.items():
                r['same'][k] = v.lower().replace(',', ' ').split()
        elif name.startswith('method.'):
            if kv.get('type') not in ('command', 'svg') or 'run' not in kv:
                raise Error('%s: needs type = command or svg, and run' % where)
            r['methods'][name[7:]] = kv
        else:
            for k in kv:
                if k not in ('method', 'match', 'hash', 'scale', 'pad', 'keep_alpha', 'match_color', 'resize') + PASS:
                    raise Error('%s: unknown key %s' % (where, k))
            if ('match' in kv) == ('hash' in kv):
                raise Error('%s: needs match or hash (one of them)' % where)
            if kv.get('keep_alpha', 'no') not in ('yes', 'no'):
                raise Error('%s: keep_alpha takes yes or no' % where)
            if kv.get('match_color', 'no') not in ('yes', 'no'):
                raise Error('%s: match_color takes yes or no' % where)
            if kv.get('resize', 'no') not in ('yes', 'no') or ('resize' in kv and kv.get('method') != 'manual'):
                raise Error('%s: resize takes yes or no, and is for method = manual' % where)
            kv['name'] = name
            r['groups'].append(kv)
    for g in r['groups']:
        if g.get('method') not in ('copy', 'manual', 'skip') and g.get('method') not in r['methods']:
            raise Error('[%s]: no method %s' % (g['name'], g.get('method')))
    return r


def plan(work, r):
    """[(texture, group)]: the first group that takes a texture has it"""
    ts = [t for t in textures(work) if usable(t)]
    byhash = {t['hash']: t for t in ts}
    out, seen = [], set()
    for hs in r['same'].values():               # they use the image of another
        seen.update(hs)
    for g in r['groups']:
        if 'hash' in g:
            mine = []
            for h in g['hash'].lower().replace(',', ' ').split():
                if h not in byhash:
                    raise Error('[%s]: no texture %s in the dump' % (g['name'], h))
                mine.append(byhash[h])
        else:
            f = parse_match(g['match'])
            mine = [t for t in ts if t['area'] > 0 and f(t)]
        for t in mine:
            if t['hash'] not in seen:
                seen.add(t['hash'])
                if g['method'] != 'skip':
                    out.append((t, g))
    return out


# ---- making an image ----

def steep(k):
    return bytes(max(0, min(255, int((i - 127.5) * k + 128))) for i in range(256))


def big_alpha(im, kind, w, h):
    """the alpha of the original at another size. A cut-out keeps a sharp edge; in the paint of a car the alpha is a number
    of a color, not to be mixed: each texel takes the class with most weight there"""
    if kind == 'opaque':
        return b'\xff' * (w * h)
    a = im.plane(3)
    if kind != 'paint':
        big = Img(im.w, im.h, bytearray(b''.join(bytes((v,)) * 4 for v in a))).scaled(w, h).plane(0)
        return big.translate(steep(max(1.0, w / im.w))) if kind == 'cutout' else big
    values = sorted(set(a))
    classes = {}
    for v in values:
        classes.setdefault(0 if v == 0 else 1 + sum(v >= b for b in BANDS), []).append(v)
    near = Img(im.w, im.h, bytearray(b''.join(bytes((v,)) * 4 for v in a))).scaled(w, h, NEAREST).plane(0)
    res = int.from_bytes(near, 'little')
    for vs in classes.values():
        inside = a.translate(bytes(255 if i in vs else 0 for i in range(256)))
        m = Img(im.w, im.h, bytearray(b''.join(bytes((v,)) * 4 for v in inside))).scaled(w, h).plane(0)
        m = m.translate(bytes(255 if i > 127 else 0 for i in range(256)))
        fill = max(vs, key=a.count)             # the texels that change class
        out = near.translate(bytes(i if i in vs else fill for i in range(256)))
        mi = int.from_bytes(m, 'little')
        res = (res | mi) ^ mi | (int.from_bytes(out, 'little') & mi)
    return res.to_bytes(w * h, 'little')


def filled(im, rounds=8):
    """the colors with the transparent texels filled from their neighbors, all opaque: what an upscaler can take. Without it
    the color key (black, mostly) comes into the edges"""
    w, h, px = im.w, im.h, bytearray(im.px)
    todo = [i for i in range(w * h) if px[i * 4 + 3] == 0]
    for _ in range(rounds):
        left, new = [], []
        for i in todo:
            x, y = i % w, i // w
            s, n = [0, 0, 0], 0
            for j in (i - 1 if x else -1, i + 1 if x < w - 1 else -1, i - w, i + w if y < h - 1 else -1):
                if j >= 0 and px[j * 4 + 3]:
                    n += 1
                    for c in range(3):
                        s[c] += px[j * 4 + c]
            if n:
                new.append((i, [v // n for v in s]))
            else:
                left.append(i)
        for i, s in new:
            px[i * 4:i * 4 + 4] = bytes(s + [255])
        todo = left
        if not new:
            break
    out = Img(w, h, px)
    out.set_plane(3, b'\xff' * (w * h))
    return out


def padded(im, pad, wrap_u, wrap_v):
    """a border, from the other side where the edges meet and from the edge elsewhere: the upscaler sees what comes after"""
    out = Img(im.w + 2 * pad, im.h + 2 * pad)

    def src(i, n, wrap):
        return i % n if wrap else max(0, min(n - 1, i))
    xs = [src(x - pad, im.w, wrap_u) for x in range(out.w)]
    for y in range(out.h):
        row = im.px[src(y - pad, im.h, wrap_v) * im.w * 4:][:im.w * 4]
        out.px[y * out.w * 4:(y + 1) * out.w * 4] = b''.join(bytes(row[x * 4:x * 4 + 4]) for x in xs)
    return out


def run_tool(run, subst, where):
    try:
        words = shlex.split(run)
    except ValueError as e:
        raise Error('%s: run: %s' % (where, e))
    cmd = [re.sub(r'\{(\w+)\}', lambda m: str(subst.get(m.group(1), m.group(0))), w) for w in words]
    if cmd and re.search(r'\{\w+\}', ' '.join(cmd)):
        raise Error('%s: run: an unknown %s' % (where, re.search(r'\{\w+\}', ' '.join(cmd)).group(0)))
    try:
        p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, check=False)
    except OSError as e:
        raise Error('%s: %s: %s' % (where, cmd[0], e))
    if p.returncode != 0:
        raise Error('%s: exit code %d: %s\n%s' % (where, p.returncode, ' '.join(cmd),
                                                  p.stdout.decode('utf-8', 'replace')[-1500:]))


def resized(im, w, h, paint):
    """a finished image at another size. Transparent texels give no color to the edges; the alpha of a paint is a number of a
    color, not to be mixed: each texel takes the class with most weight there, and no value that was not in the image"""
    if (w, h) == (im.w, im.h):
        return im
    out, a, n = im.scaled(w, h), im.plane(3), im.w * im.h

    def cut(plane, mask):
        return (int.from_bytes(plane, 'little') & int.from_bytes(mask, 'little')).to_bytes(len(mask), 'little')

    def weight(mask):
        m = Img(im.w, im.h)
        m.set_plane(0, mask)
        return m.scaled(w, h).plane(0)
    if min(a) == 0 and max(a) > 0:
        seen, part = a.translate(bytes(1) + b'\xff' * 255), Img(im.w, im.h)
        for c in range(3):
            part.set_plane(c, cut(im.plane(c), seen))
        part.set_plane(3, seen)
        part = part.scaled(w, h)
        for i, v in enumerate(part.plane(3)):
            if 0 < v < 255:
                for c in range(i * 4, i * 4 + 3):
                    out.px[c] = min(255, (part.px[c] * 255 + v // 2) // v)
    if not paint:
        return out
    near = im.scaled(w, h, NEAREST).plane(3)
    best, res = bytes(w * h), near
    classes = {}
    for v in sorted(set(a), reverse=True):
        classes.setdefault(paint_class(v), []).append(v)
    for vs in classes.values():
        inside = bytes(255 if i in vs else 0 for i in range(256))
        m = weight(a.translate(inside))
        won = bytes(map(operator.gt, m, best)).translate(b'\0' + b'\xff' * 255)
        lost = won.translate(b'\xff' + bytes(255))
        fill = max(vs, key=a.count)             # where the nearest texel is of another class
        mine = near.translate(bytes(i if i in vs else fill for i in range(256)))
        best = bytes(map(max, m, best))
        res = bytes(map(operator.or_, cut(mine, won), cut(res, lost)))
    out.set_plane(3, res)
    return out


def target(t, g, r):
    k = min(int(g.get('scale', r['scale'])), max(1, r['max'] // max(t['w'], t['h'])))
    return t['w'] * k, t['h'] * k, k


def kind_of(t):
    return 'paint' if t['paint'] else t['alpha']


def job_key(work, t, g, r):
    """what the image depends on: when it is the same, the image is not made again"""
    m = r['methods'].get(g['method'], {})
    h = hashlib.sha256(repr((t['hash'], kind_of(t), t['tile_u'], t['tile_v'], g['method'], m.get('run'), m.get('type'),
                             target(t, g, r), g.get('pad'), g.get('keep_alpha'), g.get('match_color'), 5)).encode())
    if g.get('resize') == 'yes':
        h.update(b'resize 1')
    src = source_file(work, t, g, r)
    if src and os.path.exists(src):
        with open(src, 'rb') as f:
            h.update(f.read())
    return h.hexdigest()


def source_file(work, t, g, r):
    if g['method'] == 'manual':
        for ext in ('.dds', '.png'):
            p = os.path.join(work, 'manual', t['hash'] + ext)
            if os.path.exists(p):
                return p
        return os.path.join(work, 'manual', t['hash'] + '.png')
    if r['methods'].get(g['method'], {}).get('type') == 'svg':
        return os.path.join(work, 'svg', t['hash'] + '.svg')
    return None


def match_color(im, o, t):
    """the colors of an image back to those of the original, by large areas: programs and models shift them. With its own
    alpha, only the average of what is seen"""
    if kind_of(t) in ('cutout', 'blend') and min(im.plane(3)) < 255:
        a, b = o.plane(3), im.scaled(o.w, o.h)
        seen = [i for i, v in enumerate(a) if v > 127 and b.px[i * 4 + 3] > 127]
        if seen:
            for c in range(3):
                p, q = o.plane(c), b.plane(c)
                d = round(sum(p[i] - q[i] for i in seen) / len(seen))
                im.set_plane(c, im.plane(c).translate(bytes(max(0, min(255, v + d)) for v in range(256))))
        return
    lw, lh = max(2, o.w // 8), max(2, o.h // 8)
    p, q = (o if t['paint'] else filled(o)).scaled(lw, lh), im.scaled(lw, lh)       # the alpha of a paint hides nothing
    more, less = Img(lw, lh), Img(lw, lh)           # the difference, in two images: it has a sign
    for i in range(lw * lh * 4):
        d = p.px[i] - q.px[i]
        more.px[i], less.px[i] = max(0, d), max(0, -d)
    kx, ky = -(-im.w // lw), -(-im.h // lh)
    big = []
    for d in (more, less):
        d.set_plane(3, b'\xff' * (lw * lh))
        d = padded(d, 1, t['tile_u'], t['tile_v'])
        big.append(d.scaled(d.w * kx, d.h * ky).crop(kx, ky, lw * kx, lh * ky).scaled(im.w, im.h))
    for c in range(3):
        im.set_plane(c, bytes(v + m - n if 0 <= v + m - n <= 255 else 0 if v + m < n else 255
                              for v, m, n in zip(im.plane(c), big[0].plane(c), big[1].plane(c))))


def finish(work, t, g, r, im, own_alpha):
    """the image of a method to its size, with the alpha it needs"""
    w, h, _ = target(t, g, r)
    if g['method'] != 'manual':
        im = im.scaled(w, h)
    elif g.get('resize') == 'yes' and im.w * t['h'] == im.h * t['w'] and im.w >= t['w']:       # else check says what is wrong
        im = resized(im, w, h, t['paint'])
    by_program = r['methods'].get(g['method'], {}).get('type') == 'command'
    o = Img.load(original(work, t))
    if g.get('match_color', 'yes' if by_program else 'no') == 'yes':
        match_color(im, o, t)
    if not own_alpha:
        im.set_plane(3, big_alpha(o, kind_of(t), im.w, im.h))
    im.save(os.path.join(work, 'made', t['hash'] + '.png'))


def _manual(args):
    """(hash, error or None) of an image made by hand"""
    work, t, g, r = args
    src = source_file(work, t, g, r)
    try:
        if not os.path.exists(src):
            raise Error('%s is not there yet' % src)
        if not src.endswith('.dds'):
            finish(work, t, g, r, Img.load(src), own_alpha=g.get('keep_alpha', 'yes') == 'yes')
        elif g.get('resize') == 'yes':
            raise Error('[%s]: resize needs a PNG' % g['name'])
        else:
            shutil.copyfile(src, os.path.join(work, 'made', t['hash'] + '.dds'))
    except (Error, OSError) as e:
        return t['hash'], str(e)
    return t['hash'], None


def make_group(work, jobs, g, r):
    """the images of a group; {hash: error}"""
    errors = {}
    m = r['methods'].get(g['method'], {})
    where = '[%s]' % g['name']
    keep = g.get('keep_alpha') == 'yes'
    made = os.path.join(work, 'made')
    os.makedirs(made, exist_ok=True)

    def attempt(t, f):
        try:
            f()
        except (Error, OSError) as e:
            errors[t['hash']] = str(e)
    if g['method'] == 'manual':
        with cf.ProcessPoolExecutor(max(1, min(8, len(jobs), (os.cpu_count() or 4) // 2))) as ex:
            return {h: e for h, e in ex.map(_manual, [(work, t, g, r) for t in jobs]) if e}
    if m.get('type') == 'svg':
        for t in jobs:
            src = source_file(work, t, g, r)

            def one(t=t, src=src):
                if not os.path.exists(src):
                    raise Error('%s is not there yet' % src)
                w, h, k = target(t, g, r)
                out = os.path.join(made, t['hash'] + '.tmp.png')
                run_tool(m['run'], {'in': src, 'out': out, 'w': w, 'h': h, 'scale': k}, where)
                im = Img.load(out)
                os.remove(out)
                finish(work, t, g, r, im, own_alpha=g.get('keep_alpha', 'yes') == 'yes')
            attempt(t, one)
        return errors
    if g['method'] == 'copy':
        for t in jobs:
            attempt(t, lambda t=t: finish(work, t, g, r, filled(Img.load(original(work, t))), False))
        return errors
    # an upscaler: it gets the colors, opaque, with a border; the alpha is made here
    pad = int(g.get('pad', 16))
    with tempfile.TemporaryDirectory(dir=work) as tmp:
        ind, outd = os.path.join(tmp, 'in'), os.path.join(tmp, 'out')
        os.makedirs(ind)
        os.makedirs(outd)
        for t in jobs:
            o = Img.load(original(work, t))
            src = o
            if t['paint'] and keep:
                raise Error('%s: keep_alpha: an upscaler would mix the alpha of a paint' % where)
            if not keep:
                src = filled(o) if not t['paint'] else Img(o.w, o.h, bytearray(o.px))
                src.set_plane(3, b'\xff' * (o.w * o.h))
            padded(src, pad, t['tile_u'], t['tile_v']).save(os.path.join(ind, t['hash'] + '.png'))
        scale = target(jobs[0], g, r)[2] if len({target(t, g, r)[2] for t in jobs}) == 1 else r['scale']
        if '{indir}' in m['run']:
            run_tool(m['run'], {'indir': ind, 'outdir': outd, 'scale': scale}, where)
        else:
            def one(t):
                attempt(t, lambda: run_tool(m['run'], {'in': os.path.join(ind, t['hash'] + '.png'),
                                                       'out': os.path.join(outd, t['hash'] + '.png'),
                                                       'scale': target(t, g, r)[2]}, where))
            with cf.ThreadPoolExecutor(int(m.get('jobs', 1))) as ex:
                list(ex.map(one, jobs))
        for t in jobs:
            if t['hash'] in errors:
                continue

            def take(t=t):
                p = os.path.join(outd, t['hash'] + '.png')
                if not os.path.exists(p):
                    raise Error('%s: the command left no %s.png' % (where, t['hash']))
                im = Img.load(p)
                kx, ky = im.w / (t['w'] + 2 * pad), im.h / (t['h'] + 2 * pad)
                if kx < 1 or abs(kx - ky) > 0.01 * kx:
                    raise Error('%s: the command turned %dx%d into %dx%d' % (where, t['w'] + 2 * pad, t['h'] + 2 * pad,
                                                                             im.w, im.h))
                finish(work, t, g, r, im.crop(round(pad * kx), round(pad * ky), round(t['w'] * kx), round(t['h'] * ky)),
                       keep)
            attempt(t, take)
    return errors


# ---- checking an image ----

def dds_size(path):
    with open(path, 'rb') as f:
        d = f.read(148)
    if len(d) < 128 or d[:4] != b'DDS ':
        raise Error('not a DDS')
    h, w = struct.unpack_from('<2I', d, 12)
    four = d[84:88]
    dxgi = struct.unpack_from('<I', d, 128)[0] if four == b'DX10' and len(d) == 148 else 0
    if four not in (b'DXT1', b'DXT5') and dxgi not in (71, 72, 77, 78, 98, 99):
        raise Error('a DDS that is not BC1, BC3 or BC7')
    if struct.unpack_from('<I', d, 28)[0] < 2:
        raise Error('a DDS without mip levels: it would shimmer far away')
    return w, h


def image_size(base):
    """(w, h) of the .dds or .png made"""
    if os.path.exists(base + '.dds'):
        return dds_size(base + '.dds')
    with open(base + '.png', 'rb') as f:
        return struct.unpack('>2I', f.read(24)[16:24])


def paint_class(v):
    return 0 if v == 0 else 1 + sum(v >= b for b in BANDS)


def check_image(work, t):
    """(errors, warnings) of the image made for a texture"""
    errs, warns = [], []
    base = os.path.join(work, 'made', t['hash'])
    dds = os.path.exists(base + '.dds')
    path = base + ('.dds' if dds else '.png')
    if not os.path.exists(path):
        return ['no image'], []
    try:
        im = None if dds else Img.load(path)
        w, h = dds_size(path) if dds else (im.w, im.h)
    except (Error, OSError) as e:
        return [str(e)], []
    if w > MAX or h > MAX:
        errs.append('%dx%d: the greatest size is %d' % (w, h, MAX))
    if w * t['h'] != h * t['w']:
        errs.append('%dx%d: not the shape of the original (%dx%d)' % (w, h, t['w'], t['h']))
    if w < t['w']:
        errs.append('%dx%d: smaller than the original' % (w, h))
    if dds and t['paint']:
        errs.append('the paint of a car needs a PNG')
    if dds or errs:
        return errs, warns
    o = Img.load(original(work, t))
    a, b = o.plane(3), im.plane(3)
    if t['paint']:
        lut = bytes(paint_class(v) for v in range(256))
        near = im.scaled(t['w'], t['h'], NEAREST).plane(3).translate(lut)
        bad = sum(p != q for p, q in zip(a.translate(lut), near)) * 100 / len(a)
        if bad > 5:
            errs.append('the alpha tells the places of the paint, and %.0f%% of them changed' % bad)
    else:
        small = im.scaled(t['w'], t['h'])
        if t['alpha'] == 'opaque' and min(b) < 255:
            errs.append('it has transparency and the original does not')
        elif t['alpha'] != 'opaque' and min(b) == 255:
            errs.append('the transparency of the original is gone')
        elif t['alpha'] != 'opaque':
            d = sum(abs(p - q) for p, q in zip(a, small.plane(3))) / len(a)
            if d > 25:
                warns.append('the outline changed (the alpha differs by %.0f on average)' % d)
        solid = [i for i, v in enumerate(a) if v > 127]
        if solid:
            for c, name in enumerate(('red', 'green', 'blue')):
                p, q = o.plane(c), small.plane(c)
                d = sum(q[i] - p[i] for i in solid) / len(solid)
                if abs(d) > 12:
                    warns.append('%s is %+.0f on average' % (name, d))
    for axis, k, name in ((0, 'u', 'left and right'), (1, 'v', 'top and bottom')):
        if t['tile_' + k]:
            e0, i0 = seam(o, axis)
            e1, i1 = seam(im, axis)
            if e1 > max(6, 3 * i1, 1.5 * e0):
                warns.append('a seam: %s differ by %.0f, neighbors by %.0f' % (name, e1, i1))
    return errs, warns


def _check(args):
    return check_image(*args)


# ---- commands ----

def cmd_build(a):
    try:
        r = read_recipe(a.work, a.recipe)
        todo = plan(a.work, r)
    except Error as e:
        die(str(e))
    if not todo:
        die('the recipe takes no texture')
    made = os.path.join(a.work, 'made')
    state_path = os.path.join(made, 'state.json')
    state = read_json(state_path) if os.path.exists(state_path) else {}
    errors, count = {}, 0
    for g in r['groups']:
        jobs = [t for t, x in todo if x is g]
        new = []
        for t in jobs:
            key = job_key(a.work, t, g, r)
            have = [e for e in ('.png', '.dds') if os.path.exists(os.path.join(made, t['hash'] + e))]
            if a.force or state.get(t['hash']) != key or not have:
                for e in have:
                    os.remove(os.path.join(made, t['hash'] + e))
                state.pop(t['hash'], None)
                new.append((t, key))
        if jobs:
            print('[%s] %s: %d textures, %d to make' % (g['name'], g['method'], len(jobs), len(new)), flush=True)
        if not new:
            continue
        try:
            errs = make_group(a.work, [t for t, _ in new], g, r)
        except (Error, OSError) as e:
            errs = {t['hash']: str(e) for t, _ in new}
        errors.update(errs)
        for t, key in new:
            if t['hash'] not in errs:
                state[t['hash']] = key
                count += 1
        write_text(state_path, json.dumps(state, indent=1, sort_keys=True))
    shown = set()
    for h, e in errors.items():
        if e not in shown:                      # one failure of a command is that of all its images
            print('ERROR %s: %s' % (h, e))
        shown.add(e)
    bad = check_all(a.work, [t for t, _ in todo if t['hash'] not in errors], a.jobs)
    good = [(t, g) for t, g in todo if t['hash'] not in errors and t['hash'] not in bad]
    for g in r['groups']:
        sizes = {}
        for t in (t for t, x in good if x is g):
            sizes.setdefault(image_size(os.path.join(made, t['hash']))[0] / t['w'], []).append(t['hash'])
        if len(sizes) > 1:
            print('warning [%s]: images of several sizes: %s (for method = manual, resize = yes makes them one)' % (g['name'], ', '.join(
                '%d of %g times the original' % (len(v), k) for k, v in sorted(sizes.items()))))
    dest = write_pack(a.work, r, good, a.jobs)
    print('%d made now, %d in the pack, %d left out: %s' % (count, len(good), len(todo) - len(good), dest))
    return 0 if len(good) == len(todo) else 1


def check_all(work, ts, jobs):
    """prints what is wrong; the hashes with errors"""
    bad, warned = set(), 0
    with cf.ProcessPoolExecutor(jobs) as ex:
        for t, (errs, warns) in zip(ts, ex.map(_check, [(work, t) for t in ts], chunksize=4)):
            for e in errs:
                print('ERROR %s: %s' % (t['hash'], e))
            for e in warns:
                print('warning %s: %s' % (t['hash'], e))
            warned += bool(warns)
            if errs:
                bad.add(t['hash'])
    print('checked %d images: %d with errors, %d with warnings' % (len(ts), len(bad), warned))
    return bad


def is_pack(path):
    return os.path.isfile(os.path.join(path, 'pack.ini')) or any(True for _ in pack_images(path))


def pack_images(path):
    """the images in a pack, 'Cars/FF50/dash.<hash>.png'; not those in a hidden folder, which the game does not read"""
    for d, dirs, files in os.walk(path):
        dirs[:] = [x for x in dirs if x[0] != '.']
        yield from (os.path.relpath(os.path.join(d, f), path).replace(os.sep, '/') for f in files
                    if f[0] != '.' and IMAGE.fullmatch(f))


def write_pack(work, r, good, jobs):
    dest = os.path.join(work, 'packs', r['name'])
    if os.path.exists(dest) and os.listdir(dest) and not is_pack(dest):
        die('%s is not a pack: not touched' % dest)
    os.makedirs(dest, exist_ok=True)
    ini, keep = [], set()

    def put(item):
        t, g = item
        src = os.path.join(work, 'made', t['hash'])
        ext = '.dds' if os.path.exists(src + '.dds') else '.png'
        folder, name = place(t)
        rel = folder + '/' + (name + '.' if name else '') + t['hash']
        os.makedirs(os.path.join(dest, folder), exist_ok=True)
        if r['dds'] and ext == '.png' and not t['paint']:
            out = os.path.join(dest, rel + '.dds')
            if not os.path.exists(out) or os.path.getmtime(out) < os.path.getmtime(src + ext):
                with tempfile.TemporaryDirectory(dir=work) as tmp:      # some programs choose the name themselves
                    new = os.path.join(tmp, t['hash'] + '.dds')
                    run_tool(r['dds'], {'in': src + ext, 'out': new, 'outdir': tmp}, '[pack] dds')
                    if not os.path.exists(new):
                        raise Error('[pack] dds: the command left no %s' % os.path.basename(new))
                    dds_size(new)
                    os.replace(new, out)
            return rel + '.dds'
        out = os.path.join(dest, rel + ext)
        if not os.path.exists(out) or os.path.getmtime(out) != os.path.getmtime(src + ext):
            shutil.copy2(src + ext, out)
        return rel + ext
    try:
        with cf.ThreadPoolExecutor(jobs) as ex:
            files = list(ex.map(put, good))
    except Error as e:
        die(str(e))
    for (t, g), name in zip(good, files):
        keep.add(name)
        same, opts = r['same'].get(t['hash'], []), ['%s = %s\n' % (k, g[k]) for k in PASS if k in g]
        if same or opts:                        # the name of the image tells the rest
            ini.append('\n[%s %s]\nhash = %s\n%s%s' % (g['name'], t['hash'], ', '.join([t['hash']] + same),
                                                      'file = %s\n' % name if same else '', ''.join(opts)))
    keep = {os.path.normcase(f) for f in keep}
    for f in [f for f in pack_images(dest) if os.path.normcase(f) not in keep]:     # images of an earlier build of this pack
        os.remove(os.path.join(dest, f))
        d = os.path.dirname(f)
        while d and not os.listdir(os.path.join(dest, d)):      # and the folders they leave empty
            os.rmdir(os.path.join(dest, d))
            d = os.path.dirname(d)
    lost = sum(place(t)[0] in ('Shared', 'Cars/Shared') for t, _ in good)
    if lost:
        print('%d images in Shared, of no known car or track: run cars or extract in this work folder to know them' % lost)
    path = os.path.join(dest, 'pack.ini')
    if ini:
        write_text(path, '[pack]\nname = %s\n' % r['name'] + ''.join(ini))
    elif os.path.exists(path):
        os.remove(path)
    return dest


def cmd_check(a):
    try:
        todo = plan(a.work, read_recipe(a.work, a.recipe))
    except Error as e:
        die(str(e))
    return 1 if check_all(a.work, [t for t, _ in todo], a.jobs) else 0


def cmd_compare(a):
    try:
        name = a.pack or read_recipe(a.work, a.recipe)['name']
    except Error as e:
        die(str(e))
    pack = os.path.join(a.work, 'packs', name)
    if not is_pack(pack):
        die('no pack in %s' % pack)
    race = a.race[1:] if a.race[:1] == ['--'] else a.race
    os.makedirs(a.out, exist_ok=True)
    shots = {}

    def one(side):
        args, files = [], []
        for tick in a.tick:
            p = os.path.join(a.out, '%s-%d.png' % (side, tick))
            if os.path.exists(p):
                os.remove(p)
            files.append(p)
            args += ['--shot', '%d:%s' % (tick, p)]
        env = {'SDL3THRASH_SCALE': str(a.scale), 'SDL3THRASH_MSAA': '4', 'SDL3THRASH_TEXTURE_WAIT': '1'}
        if side == 'after':
            env.update(SDL3THRASH_TEXTURE_PACKS=os.path.abspath(pack))
        log = os.path.join(a.out, side + '.log')
        rc = run_game('tex' + side, env, race + ['--auto', '--ticks', str(max(a.tick) + 20)] + args, log, a.build)
        shots[side] = files
        if rc != 0 or not all(map(os.path.exists, files)):
            print('%s: failed (%d), see %s' % (side, rc, log))
            return False
        return True
    with cf.ThreadPoolExecutor(2) as ex:
        if not all(list(ex.map(one, ('before', 'after')))):
            return 1
    for tick, b, c in zip(a.tick, shots['before'], shots['after']):
        x, y = Img.load(b), Img.load(c)
        out = Img(x.w * 2 + 8, x.h, bytearray(b'\xff' * ((x.w * 2 + 8) * x.h * 4)))
        out.paste(x, 0, 0)
        out.paste(y, x.w + 8, 0)
        p = os.path.join(a.out, 'both-%d.png' % tick)
        out.save(p)
        print('%s%s' % (p, '  (no difference: does the pack have a texture of this place?)' if x.px == y.px else ''))
    return 0


def main():
    sys.stdout.reconfigure(encoding='utf-8', errors='replace')         # the messages of the system may not be in ASCII
    cpu = os.cpu_count() or 4
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--work', default=os.path.join(ROOT, 'build', 'textures'), help='the work folder')
    sub = ap.add_subparsers(dest='cmd', required=True)

    def cmd(name, fn, text):
        p = sub.add_parser(name, help=text, description=text)
        p.set_defaults(fn=fn)
        return p
    p = cmd('extract', cmd_extract, 'run races without a window and write the game\'s textures')
    p.add_argument('--track', action='append', help='a track of nfs4_sdl --list; repeatable (default Uk)')
    p.add_argument('--car', action='append', help='a car for every place of the grid; repeatable')
    p.add_argument('--variant', action='append', help='"night", "weather", "night+weather", "mirror"; repeatable; "" is '
                                                      'the plain race')
    p.add_argument('--ticks', type=int, default=6000, help='the length of each race, 64 a second')
    p.add_argument('--jobs', type=int, default=max(1, min(6, cpu // 3)))
    p.add_argument('--build', help='of headless_run.py')
    p.add_argument('--camera', default='chase', help='incar shows the instruments of the car (default chase)')
    p = cmd('cars', cmd_cars, 'take the pictures of the installed cars from their files, only reading the game folder: outside, '
                              'instruments, upgrades, police of each country, traffic')
    p.add_argument('--car', action='append', help='a folder of Data/Cars (P911, TRAFFIC-*); repeatable; default all')
    p.add_argument('--game', help='the game folder (default: game_dir of local.cfg)')
    p.add_argument('--jobs', type=int, default=max(1, min(12, cpu // 2)))
    cmd('index', cmd_index, 'put the sessions of a dump together in textures.json')
    for name, fn, text in (('list', cmd_list, 'the textures, the ones that fill more of the screen first'),
                           ('sheet', cmd_sheet, 'a picture with many textures and their names')):
        p = cmd(name, fn, text)
        p.add_argument('match', nargs='*', help='tests as in the recipe: scene=yes w>=64 tag=Uk* paint=no')
        p.add_argument('--limit', type=int, default=0)
        p.add_argument('--unseen', action='store_true', help='also the ones loaded and never drawn')
        if name == 'list':
            p.add_argument('--json', action='store_true')
        else:
            p.add_argument('--out', default=None)
            p.add_argument('--made', action='store_true', help='the images made, not the original ones')
            p.add_argument('--cell', type=int, default=128)
            p.add_argument('--width', type=int, default=1100)
    for name, fn, text in (('build', cmd_build, 'make the images of recipe.ini, check them and write the pack'),
                           ('check', cmd_check, 'check the images made')):
        p = cmd(name, fn, text)
        p.add_argument('--recipe', help='another recipe (default <work>/recipe.ini)')
        p.add_argument('--jobs', type=int, default=max(1, min(12, cpu // 2)))
        if name == 'build':
            p.add_argument('--force', action='store_true', help='make every image again')
    p = cmd('compare', cmd_compare, 'the same frame with and without the pack, side by side')
    p.add_argument('--recipe')
    p.add_argument('--pack', help='default: the one of the recipe')
    p.add_argument('--tick', type=int, action='append', help='repeatable (default 700)')
    p.add_argument('--scale', type=int, default=2, help='times 640x480')
    p.add_argument('--out', default=None, help='default <work>/compare')
    p.add_argument('--build')
    p.add_argument('race', nargs=argparse.REMAINDER, help='-- and the options of the race (--track Uk --node 300...)')
    a = ap.parse_args()
    a.work = os.path.abspath(a.work)
    if a.cmd == 'sheet' and a.out is None:
        a.out = os.path.join(a.work, 'sheet.png')
    if a.cmd == 'compare':
        a.tick = a.tick or [700]
        a.out = os.path.abspath(a.out or os.path.join(a.work, 'compare'))
    try:
        return a.fn(a)
    except Error as e:
        die(str(e))


if __name__ == '__main__':
    sys.exit(main())
