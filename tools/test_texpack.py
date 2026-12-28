#!/usr/bin/env python3
"""Test of tools/texpack.py (spec A15) on images made here, with small programs in the place of the upscalers: no game and no
game files. Work folder: build/unit/texpack.  python -I tools/test_texpack.py"""
import json
import os
import shutil
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import texpack  # noqa: E402
from sdlimg import NEAREST, Img  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
W = os.path.join(ROOT, 'build', 'unit', 'texpack')
PY = '"%s" -I' % sys.executable.replace('\\', '/')
checks = fails = 0

# an upscaler: x4, opaque, by the nearest; argv[3:] what it does wrong. With two folders, every file
TOOL = '''import os, sys
sys.path.insert(0, %r)
from sdlimg import Img, NEAREST
def one(a, b):
    im = Img.load(a)
    assert min(im.plane(3)) == 255
    open(%r, 'a').write(os.path.basename(a) + "\\n")
    if 'fail' in sys.argv: print("no such model"); sys.exit(3)
    if 'nothing' in sys.argv: return
    k = 4
    o = im.scaled(im.w * k, im.h * (k + ('shape' in sys.argv)), NEAREST)
    if 'dark' in sys.argv:
        for c in range(3): o.set_plane(c, bytes(v // 2 for v in o.plane(c)))
    o.save(b)
a, b = sys.argv[1:3]
if os.path.isdir(a):
    for f in os.listdir(a): one(os.path.join(a, f), os.path.join(b, f))
else: one(a, b)
''' % (os.path.join(ROOT, 'tools'), os.path.join(W, 'calls.txt'))
SVG = '''import sys
sys.path.insert(0, %r)
from sdlimg import Img
w, h = int(sys.argv[3]), int(sys.argv[4])
assert '<svg' in open(sys.argv[1]).read()
Img(w, h, bytearray(b"\\x78\\x78\\x78\\xff") * (w * h)).save(sys.argv[2])
''' % os.path.join(ROOT, 'tools')


def check(ok, what):
    global checks, fails
    checks += 1
    if not ok:
        fails += 1
        print('FAIL: ' + what)


def tool(*args):
    p = subprocess.run([sys.executable, '-I', os.path.join(ROOT, 'tools', 'texpack.py'), '--work', W, *args],
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, encoding='utf-8', check=False)
    return p.returncode, p.stdout


def recipe(text):
    texpack.write_text(os.path.join(W, 'recipe.ini'), '[pack]\nname = t\n[method.up]\ntype = command\nrun = %s %s {in} {out}\n%s'
                       % (PY, os.path.join(W, 'up.py').replace('\\', '/'), text))


def packed(k, pack=os.path.join(W, 'packs', 't')):
    """the image of a hash in the pack"""
    got = [f for f in texpack.pack_images(pack) if k + '.' in f]
    return os.path.join(pack, got[0] if len(got) == 1 else 'none')


def pack_files(pack=os.path.join(W, 'packs', 't')):
    return sorted(os.path.relpath(os.path.join(d, f), pack).replace(os.sep, '/') for d, _, fs in os.walk(pack) for f in fs)


def calls():
    p = os.path.join(W, 'calls.txt')
    n = len(open(p).read().split()) if os.path.exists(p) else 0
    if n:
        os.remove(p)
    return n


def picture(n, alpha):
    """64x64: a pattern whose edges meet, or not"""
    im = Img(64, 64)
    for y in range(64):
        for x in range(64):
            v = 80 + (abs(x - 32) + abs(y - 32)) * 2
            im.px[(y * 64 + x) * 4:(y * 64 + x) * 4 + 4] = bytes((v, v - n, 90, alpha(x, y)))
    return im


def main():
    shutil.rmtree(W, ignore_errors=True)
    os.makedirs(W)
    texpack.write_text(os.path.join(W, 'up.py'), TOOL)
    texpack.write_text(os.path.join(W, 'svg.py'), SVG)
    kinds = {'opaque': lambda x, y: 255, 'cutout': lambda x, y: 255 if (x - 32) ** 2 + (y - 32) ** 2 < 600 else 0,
             'blend': lambda x, y: x * 4, 'paint': lambda x, y: (0, 32, 100, 150, 224, 255)[x * 6 // 64]}
    ts, H = [], {}
    for i, (k, f) in enumerate(kinds.items()):
        h = H[k] = '%016x' % (0xabc0 + i)
        picture(i, f).save(os.path.join(W, 'dump', 'original', h + '.png'))
        ts.append({'hash': h, 'w': 64, 'h': 64, 'alpha': 'blend' if k == 'paint' else k, 'paint': k == 'paint', 'tile': False,
                   'animated': False, 'scene': k != 'blend', 'flat': k == 'blend', 'repeat_u': k == 'opaque',
                   'repeat_v': False, 'mirror': False, 'blends': 1, 'area': 1000 * (i + 1)})
    ts.append(dict(ts[0], hash='%016x' % 1, tile=True))
    ts.append(dict(ts[0], hash='%016x' % 2, area=0))
    for tag in ('Uk', 'Uk-night'):
        texpack.write_text(os.path.join(W, 'dump', 'session-%s.json' % tag),
                           json.dumps({'tag': tag, 'folder': 'Tracks/UK', 'textures': ts if tag == 'Uk' else ts[:1]}))

    rc, out = tool('index')
    t = {x['hash']: x for x in json.load(open(os.path.join(W, 'textures.json')))}
    check(rc == 0 and len(t) == 6 and t[H['opaque']]['area'] == 2000 and t[H['opaque']]['tags'] == ['Uk', 'Uk-night'], 'index')
    check(t[H['opaque']]['tile_u'] and t[H['cutout']]['tile_u'] and not t[H['blend']]['tile_u']
          and not t[H['paint']]['tile_v'], 'tileable')
    rc, out = tool('list')
    check(rc == 0 and '4 textures' in out, 'list')
    check('2 textures' in tool('list', 'scene=yes', 'paint=no')[1], 'list with a match')
    check('1 textures' in tool('list', 'tag=*-NIGHT')[1], 'list by tag')
    check('texpack: match' in tool('list', 'color=red')[1], 'a bad match')
    rc, out = tool('sheet')
    check(rc == 0 and Img.load(os.path.join(W, 'sheet.png')).w > 500, 'sheet')

    # the pictures of the cars, from an archive made here
    def tga(px, desc):
        return struct.pack('<3B9x2H2B', 2, 0, 2, 2, 2, 32, desc) + b'id' + b''.join(px)
    A, B, C2, D = b'\1\2\3\xff', b'\4\5\6\x20', b'\7\x08\x09\0', b'\x0a\x0b\x0c\xe0'      # blue, green, red, alpha

    def viv(files):
        head, body = 16 + sum(9 + len(n) for n in files), b''
        table = b''
        for n, d in files.items():
            table += struct.pack('>2I', head + len(body), len(d)) + n.encode() + b'\0'
            body += d
        return b'BIGF' + struct.pack('>3I', head + len(body), len(files), head) + table + body
    up, down = tga((A, B, C2, D), 0x20), tga((C2, D, A, B), 0)
    game, cw = os.path.join(W, 'game'), os.path.join(W, 'cars')
    for d, n, files in (('AAAA', 'CAR.VIV', {'car.fce': b'x', 'car00.tga': up, 'DASH00.TGA': tga((B, A, D, C2), 0x30),
                                             'car200.tga': tga((A, A, A, A), 0x20), 'uk.tga': tga((B, B, B, B), 0x20), 'dash.tga': b'x'}),
                        ('TRAFFIC/BUS', 'car.viv', {'car00.tga': down}), ('COPS', 'CAR.VIV', {'cop.fce': b'x', 'car00.tga': down}),
                        ('DRIV', 'car.viv', {'car00.tga': tga((A, b'\x64\x96\xbe\xff', C2, D), 0x20)}), ('OFF', '--car.viv', {'car00.tga': up})):
        os.makedirs(os.path.join(game, 'Data', 'Cars', d))
        with open(os.path.join(game, 'Data', 'Cars', d, n), 'wb') as f:
            f.write(viv(files))
    rc, out = tool('--work', cw, 'cars', '--game', game)
    check(rc == 0 and '4 cars, 16 pictures, 13 different' in out, 'cars: ' + out)
    t = {x['hash']: x for x in json.load(open(os.path.join(cw, 'textures.json')))}
    h = texpack.texture_hash(2, 2, A + B + C2 + D)
    check(t[h]['tags'] == ['file-AAAA', 'file-AAAA-dash', 'file-COPS'] and t[h]['paint'], 'cars: the same picture, turned')
    check(bytes(Img.load(os.path.join(cw, 'dump', 'original', h + '.png')).px[:4]) == b'\3\2\1\xff', 'cars: the colors')
    check({g for x in t.values() for g in x['tags']} == {'file-AAAA', 'file-AAAA-dash', 'file-AAAA-upgrade2', 'file-AAAA-uk',
                                                         'file-TRAFFIC-BUS', 'file-COPS', 'file-COPS-plain', 'file-DRIV'}
          | {'file-DRIV-driver%d' % n for n in range(1, 9)}, 'cars: tags')
    by = {g: x for x in t.values() for g in x['tags']}
    check(t[h]['places'] == [['Cars/AAAA', 'body'], ['Cars/AAAA', 'dash'], ['Cars/COPS', 'body']]
          and by['file-TRAFFIC-BUS']['places'] == [['Cars/COPS', 'plain'], ['Cars/TRAFFIC/BUS', 'body']]
          and by['file-DRIV-driver3']['places'] == [['Cars/DRIV', 'driver3']]
          and ['Cars/AAAA', 'upgrade2'] in by['file-AAAA-upgrade2']['places'], 'cars: places')
    p = Img.load(os.path.join(cw, 'dump', 'original', by['file-COPS-plain']['hash'] + '.png')).px
    check(by['file-TRAFFIC-BUS'] is by['file-COPS-plain'] and not by['file-COPS-plain']['paint'] and p[3::4] == b'\xff\xff\0\xff'
          and by['file-COPS-plain']['alpha'] == 'cutout' and p[8:11] == b'\x08\x08\0', 'cars: not painted')
    p = Img.load(os.path.join(cw, 'dump', 'original', by['file-DRIV-driver1']['hash'] + '.png')).px
    check(p[4:8] == b'\xff\xd5\x73\xff' and p[:4] == b'\3\2\1\xff' and by['file-DRIV-driver1']['paint'], 'cars: a driver')
    for what, d in (('not a BIGF', b'BIGX' + bytes(20)), ('damaged', viv({'car00.tga': up})[:-3]),
                    ('car00.tga: a truncated', viv({'car00.tga': up[:-3]})), ('car00.tga: not an uncompressed', viv({'car00.tga': b'\0' * 40}))):
        with open(os.path.join(game, 'Data', 'Cars', 'AAAA', 'CAR.VIV'), 'wb') as f:
            f.write(d)
        rc, out = tool('--work', cw, 'cars', '--game', game, '--car', 'aaaa')
        check(rc == 1 and what in out and 'Traceback' not in out, 'cars: %s: %s' % (what, out))

    # every kind through copy and through a command
    for m, n in (('copy', 0), ('up', 4)):
        recipe('[all]\nmatch = area>=1\nmethod = %s\nlodbias = -0.5\n' % m)
        rc, out = tool('build')
        check(rc == 0 and '4 in the pack' in out and 'ERROR' not in out and '0 with warnings' in out, 'build %s: %s' % (m, out))
        check(calls() == n, 'calls of %s' % m)
        a = {k: Img.load(packed(H[k])) for k in kinds}
        check(all(i.w == 256 and i.h == 256 for i in a.values()), 'sizes %s' % m)
        check(set(a['opaque'].plane(3)) == {255}, 'opaque %s' % m)
        check(set(a['paint'].plane(3)) == {0, 32, 100, 150, 224, 255}, 'the classes of the paint %s' % m)
        o = Img.load(os.path.join(W, 'dump', 'original', H['paint'] + '.png')).scaled(256, 256, NEAREST).plane(3)
        check(sum(p != q for p, q in zip(o, a['paint'].plane(3))) < 65536 * 0.05, 'the places of the paint %s' % m)
        soft = sum(0 < v < 255 for v in a['cutout'].plane(3))
        check(0 < soft < 65536 * 0.06, 'a sharp edge %s: %d' % (m, soft))
        i = a['cutout'].plane(3).index(0)
        check(a['cutout'].px[i * 4] > 30, 'the color under the transparent texels %s' % m)
    ini = open(os.path.join(W, 'packs', 't', 'pack.ini')).read()
    check(ini.count('hash = ') == 4 and ini.count('lodbias = -0.5') == 4, 'pack.ini')

    # only what changed is made again
    rc, out = tool('build')
    check(rc == 0 and calls() == 0 and out.count(' 0 to make') == 1, 'nothing to do')
    os.remove(os.path.join(W, 'made', H['blend'] + '.png'))
    check(tool('build')[0] == 0 and calls() == 1, 'one image gone')
    check(tool('build', '--force')[0] == 0 and calls() == 4, 'force')

    # without options the names of the images say it all: no pack.ini, and the pack is still known as one
    path = os.path.join(W, 'recipe.ini')
    text = ''.join(x for x in open(path) if not x.startswith('lodbias'))
    texpack.write_text(path, text)
    for _ in range(2):
        rc, out = tool('build')
        check(rc == 0 and pack_files() == sorted(('Cars/Shared/' if k == 'paint' else 'Tracks/UK/') + H[k] + '.png' for k in kinds),
              'no pack.ini: ' + out)

    # groups: the first one has the texture; skip; same; a folder at a time; the scale
    recipe('[method.all]\ntype = command\nrun = %s %s {indir} {outdir}\n'
           '[no]\nmatch = alpha=blend paint=no\nmethod = skip\n[one]\nhash = %s\nmethod = all\nscale = 2\n'
           '[rest]\nmatch = area>=1\nmethod = all\nfilter = blocks\n[same]\n%s = %s\n'
           % (PY, os.path.join(W, 'up.py').replace('\\', '/'), H['opaque'], H['opaque'], H['paint']))
    rc, out = tool('build')
    ini = open(os.path.join(W, 'packs', 't', 'pack.ini')).read()
    check(rc == 0 and '2 in the pack' in out and '%s, %s' % (H['opaque'], H['paint']) in ini and ini.count('blocks') == 1, 'groups: '
          + out)
    check(Img.load(packed(H['opaque'])).w == 128, 'scale')
    check(pack_files() == sorted(['Tracks/UK/' + H['opaque'] + '.png', 'Tracks/UK/' + H['cutout'] + '.png', 'pack.ini']),
          'old images leave the pack')

    check('file = Tracks/UK/%s.png' % H['opaque'] in ini, 'the path in pack.ini')

    # the folders of a pack: cars, tracks, what several have; and a pack of before, with all in one folder
    fw = os.path.join(W, 'folders')
    pk = os.path.join(fw, 'packs', 't')

    def session(tag, hs, **more):
        texpack.write_text(os.path.join(fw, 'dump', 'session-%s.json' % tag),
                           json.dumps(dict({'tag': tag, 'textures': [t for t in ts if t['hash'] in hs]}, **more)))
    for k in kinds:
        os.makedirs(os.path.join(fw, 'dump', 'original'), exist_ok=True)
        shutil.copy(os.path.join(W, 'dump', 'original', H[k] + '.png'), os.path.join(fw, 'dump', 'original'))
    session('Uk', [H['opaque'], H['cutout'], H['paint']], folder='Tracks/UK')
    session('Hills', [H['opaque'], H['paint']], folder='Tracks/Hills')
    session('played', [H['blend'], H['cutout']])
    session('file-b', [H['paint']], folder='Cars/TRAFFIC/Pursuit_HOT/x', name='body')
    session('file-a', [H['paint']], folder='Cars/TRAFFIC/PURSUIT/X', name='body-plain')
    texpack.write_text(os.path.join(fw, 'recipe.ini'), '[pack]\nname = t\n[all]\nmatch = area>=1\nmethod = copy\n')
    for f in (H['opaque'] + '.png', 'notes.txt', 'Old/x.%s.png' % H['cutout'], 'Mine/notes.txt', 'Mine/y.%s.dds' % H['blend'],
              'Cars/.off/body.%s.png' % H['paint']):
        texpack.write_text(os.path.join(pk, f), 'x')
    want = sorted(['Tracks/Shared/%s.png' % H['opaque'], 'Tracks/UK/%s.png' % H['cutout'], 'Shared/%s.png' % H['blend'],
                   'Cars/TRAFFIC/PURSUIT/X/body-plain.%s.png' % H['paint'], 'notes.txt', 'Mine/notes.txt',
                   'Cars/.off/body.%s.png' % H['paint']])
    for _ in range(2):
        rc, out = tool('--work', fw, 'build')
        check(rc == 0 and pack_files(pk) == want and '1 images in Shared' in out, 'folders: %s %s' % (pack_files(pk), out))
    check(not os.path.exists(os.path.join(pk, 'Old')), 'folders: an empty one goes')
    if os.name == 'nt':                         # the file system there takes uk for UK
        os.rename(os.path.join(pk, 'Tracks', 'UK'), os.path.join(pk, 'Tracks', 'tmp'))
        os.rename(os.path.join(pk, 'Tracks', 'tmp'), os.path.join(pk, 'Tracks', 'uk'))
        rc, out = tool('--work', fw, 'build')
        check(rc == 0 and sorted(f.lower() for f in pack_files(pk)) == sorted(f.lower() for f in want),
              'folders: other capital letters: %s' % pack_files(pk))
        shutil.rmtree(os.path.join(pk, 'Tracks'))
    texpack.write_text(os.path.join(fw, 'textures.json'), json.dumps([{k: v for k, v in x.items() if k != 'places'}
                                                                      for x in texpack.read_json(os.path.join(fw, 'textures.json'))]))
    check(tool('--work', fw, 'build')[0] == 0 and pack_files(pk) == want, 'folders: textures.json of before')
    dd = os.path.join(W, 'dds.py').replace('\\', '/')        # as texconv: it chooses the name, in the folder given
    texpack.write_text(dd, 'import os, struct, sys\nd = bytearray(16512)\nd[:4], d[84:88] = b"DDS ", b"DXT1"\n'
                       'for at, v in ((4, 124), (12, 128), (16, 128), (28, 8), (76, 32), (80, 4)): struct.pack_into("<I", d, at, v)\n'
                       'open(os.path.join(sys.argv[2], os.path.basename(sys.argv[1])[:-3] + "dds"), "wb").write(d)\n')
    texpack.write_text(os.path.join(fw, 'recipe.ini'), '[pack]\nname = t\ndds = %s %s {in} {outdir}\n[all]\nmatch = area>=1\nmethod = copy\n'
                       % (PY, dd))
    rc, out = tool('--work', fw, 'build')
    check(rc == 0 and pack_files(pk) == sorted(f if 'Cars' in f or 'notes' in f else f[:-3] + 'dds' for f in want), 'folders: DDS: %s' % out)
    texpack.write_text(os.path.join(fw, 'packs', 'other', 'a', 'x.txt'), 'x')
    texpack.write_text(os.path.join(fw, 'recipe.ini'), '[pack]\nname = other\n[all]\nmatch = area>=1\nmethod = copy\n')
    rc, out = tool('--work', fw, 'build')
    check(rc == 1 and 'is not a pack' in out and pack_files(os.path.join(fw, 'packs', 'other')) == ['a/x.txt'], 'folders: not a pack')

    # what goes wrong is told, and the rest is done
    def bad(what, rec, text, inpack=0):
        recipe(rec)
        r, o = tool('build')
        check((r != 0) == (text.startswith(('ERROR', 'texpack'))) and text.split('|')[-1] in o
              and ('%d in the pack' % inpack in o or text.startswith('texpack')), '%s: %s' % (what, o))
    one = '[x]\nhash = %s\nmethod = up\n' % H['opaque']
    up = os.path.join(W, 'up.py').replace('\\', '/')

    def cmd(how):
        return '[method.bad]\ntype = command\nrun = %s %s {in} {out} %s\n' % (PY, up, how) + one.replace('= up', '= bad')
    bad('a command that fails', cmd('fail'), 'ERROR|no such model')
    bad('a command that makes nothing', cmd('nothing'), 'ERROR|left no')
    bad('another shape', cmd('shape'), 'ERROR|turned')
    bad('darker', cmd('dark') + 'match_color = no\n', 'warning|red is -', 1)
    recipe(cmd('dark'))
    r, o = tool('build')
    check(r == 0 and '0 with warnings' in o, 'the colors of the original come back: ' + o)
    bad('no program', '[method.bad]\ntype = command\nrun = no_such_program {in}\n' + one.replace('= up', '= bad'),
        'ERROR|no_such_program')
    bad('an unknown place', cmd('{model}'), 'ERROR|unknown {model}')
    for text, what in (('[x]\nmethod = up\n', 'match or hash'), ('[x]\nhash = 12\nmethod = up\n', 'no texture 12'),
                       ('[x]\nmatch = w>=1\nmethod = none\n', 'no method none'),
                       ('[x]\nmatch = w>=1\nmethod = up\nsize = 3\n', 'unknown key size'),
                       ('[x]\nmatch = w>=1\nmethod = up\nresize = yes\n', 'resize takes'),
                       ('[method.q]\ntype = magic\nrun = x\n', 'type = command or svg'), ('nothing\n', 'line ')):
        bad(what, text, 'texpack|' + what)

    # by hand
    man = os.path.join(W, 'manual')

    def by_hand(k, im, more=''):
        shutil.rmtree(man, ignore_errors=True)
        if im is not None:
            im.save(os.path.join(man, H[k] + '.png'))
        recipe('[x]\nhash = %s\nmethod = manual\n%s' % (H[k], more))
        r, o = tool('build')
        return r, o

    def orig(k):
        return Img.load(os.path.join(W, 'dump', 'original', H[k] + '.png'))

    def solid(im):
        im.set_plane(3, b'\xff' * (im.w * im.h))
        return im
    r, o = by_hand('opaque', None)
    check(r == 1 and 'not there yet' in o, 'manual: missing')
    r, o = by_hand('opaque', orig('opaque').scaled(200, 200))
    check(r == 0 and Img.load(packed(H['opaque'])).w == 200, 'manual: ' + o)
    recipe('[hand]\nmatch = manual=yes\nmethod = manual\n[rest]\nmatch = area>=1\nmethod = skip\n')
    r, o = tool('build')
    check(r == 0 and '1 in the pack' in o, 'match = manual=yes: ' + o)
    r, o = by_hand('opaque', orig('opaque').scaled(200, 100))
    check(r == 1 and 'not the shape' in o, 'manual: shape')
    r, o = by_hand('opaque', orig('opaque').scaled(32, 32))
    check(r == 1 and 'smaller' in o, 'manual: small')
    r, o = by_hand('cutout', solid(orig('cutout').scaled(256, 256)))
    check(r == 1 and 'transparency of the original is gone' in o, 'manual: alpha gone')
    r, o = by_hand('cutout', solid(orig('cutout').scaled(256, 256)), 'keep_alpha = no\n')
    check(r == 0 and '0 with warnings' in o, 'manual: the alpha of the original: ' + o)
    r, o = by_hand('opaque', Img(256, 256, bytearray(b'\x90\x90\x5a\x80' * 65536)))
    check(r == 1 and 'the original does not' in o, 'manual: alpha from nowhere')
    im = orig('cutout').scaled(256, 256)
    im.set_plane(3, bytes(255 if i % 256 < 128 else 0 for i in range(65536)))
    r, o = by_hand('cutout', im)
    check(r == 0 and 'outline changed' in o, 'manual: another outline')
    im = orig('cutout').scaled(256, 256)
    im.set_plane(0, bytes(v // 2 for v in im.plane(0)))
    r, o = by_hand('cutout', im)
    check(r == 0 and 'red is -' in o, 'manual: another color')
    r, o = by_hand('cutout', im, 'match_color = yes\n')
    check(r == 0 and '0 with warnings' in o, 'manual: match_color: ' + o)
    im = orig('paint').scaled(256, 256, NEAREST)
    im.set_plane(3, bytes(im.plane(3)[::-1]))
    r, o = by_hand('paint', im)
    check(r == 1 and 'places of the paint' in o, 'manual: another paint')
    # to the size of the recipe
    def back(k):
        return Img.load(packed(H[k]))
    big = orig('paint').scaled(512, 512, NEAREST)
    big.set_plane(0, big.plane(3))                              # red tells the class: it must go with the alpha
    r, o = by_hand('paint', big, 'resize = yes\n')
    im = back('paint')
    check(r == 0 and (im.w, im.h) == (256, 256) and set(im.plane(3)) == set(big.plane(3)), 'resize: paint: ' + o)
    check(im.plane(3) == big.scaled(256, 256, NEAREST).plane(3), 'resize: the places of the paint')
    r, o = by_hand('paint', big, 'resize = yes\nscale = 2\n')
    check(r == 0 and back('paint').w == 128, 'resize: the scale of the group: ' + o)
    same = orig('paint').scaled(256, 256, NEAREST)
    r, o = by_hand('paint', same, 'resize = yes\n')
    check(r == 0 and back('paint').px == same.px, 'resize: the same size, the same image')
    tie = Img(4, 2, bytearray(b'\x64\x64\x64\x20' * 8))        # 3 to 1 wins; the key color of the transparent stays out
    for i in (0, 1, 4):
        tie.px[i * 4:i * 4 + 4] = b'\xc8\xc8\xc8\xe0'
    tie.px[7 * 4:7 * 4 + 4] = b'\0\0\0\0'
    im = texpack.resized(tie, 2, 1, True)
    check(im.plane(3) == b'\xe0\x20' and im.px[4] in (99, 100, 101), 'resize: most weight: %s' % bytes(im.px))
    big = orig('cutout').scaled(512, 512, NEAREST)
    for i in range(0, len(big.px), 4):
        big.px[i:i + 3] = b'\xc8\xc8\xc8' if big.px[i + 3] else b'\0\0\0'
    im = texpack.resized(big, 100, 100, False)
    check(all(im.px[i] > 190 for i in range(0, len(im.px), 4) if im.px[i + 3] >= 16) and 0 in im.plane(3),
          'resize: no dark edge')
    r, o = by_hand('opaque', orig('opaque').scaled(512, 512), 'resize = yes\n')
    check(r == 0 and back('opaque').w == 256 and set(back('opaque').plane(3)) == {255}, 'resize: opaque: ' + o)
    r, o = by_hand('opaque', orig('opaque').scaled(512, 256), 'resize = yes\n')
    check(r == 1 and 'not the shape' in o, 'resize: another shape: ' + o)
    orig('cutout').scaled(128, 128).save(os.path.join(man, H['cutout'] + '.png'))
    orig('opaque').scaled(512, 512).save(os.path.join(man, H['opaque'] + '.png'))
    for more, warns in (('', True), ('resize = yes\n', False)):
        recipe('[x]\nmatch = manual=yes\nmethod = manual\n' + more)
        r, o = tool('build')
        check(r == 0 and ('1 of 2 times the original, 1 of 8 times' in o) == warns, 'several sizes: ' + o)
    im = orig('opaque').scaled(256, 256)
    for y in range(256):
        for x in range(200, 256):
            im.px[(y * 256 + x) * 4] = min(255, im.px[(y * 256 + x) * 4] + (x - 200))
    r, o = by_hand('opaque', im)
    check(r == 0 and 'a seam: left and right' in o, 'manual: a seam: ' + o)
    texpack.write_text(os.path.join(man, H['opaque'] + '.png'), 'not an image')
    r, o = tool('build')
    check(r == 1 and 'ERROR' in o, 'manual: not an image')

    def dds(levels):
        d = bytearray(128)
        d[:4], d[84:88] = b'DDS ', b'DXT1'
        for at, v in ((4, 124), (12, 128), (16, 128), (28, levels), (76, 32), (80, 4)):
            struct.pack_into('<I', d, at, v)
        return bytes(d) + bytes(16384)
    for k, levels, text in (('opaque', 8, ''), ('opaque', 1, 'without mip levels'), ('paint', 8, 'needs a PNG')):
        by_hand(k, None)
        os.makedirs(man, exist_ok=True)
        with open(os.path.join(man, H[k] + '.dds'), 'wb') as f:
            f.write(dds(levels))
        r, o = tool('build')
        check((r == 0) == (text == '') and text in o, 'DDS %s %d: %s' % (k, levels, o))

    # a drawing
    svg = '[method.draw]\ntype = svg\nrun = %s %s {in} {out} {w} {h}\n[x]\nhash = %s\nmethod = draw\n' \
        % (PY, os.path.join(W, 'svg.py').replace('\\', '/'), H['cutout'])
    recipe(svg)
    check('not there yet' in tool('build')[1], 'svg: missing')
    texpack.write_text(os.path.join(W, 'svg', H['cutout'] + '.svg'), '<svg/>')
    check('transparency of the original is gone' in tool('build')[1], 'svg: its own alpha')
    recipe(svg + 'keep_alpha = no\n')
    r, o = tool('build')
    im = Img.load(packed(H['cutout']))
    check(r == 0 and im.w == 256 and min(im.plane(3)) == 0, 'svg: ' + o)

    print('test_texpack: %d checks, %d failures' % (checks, fails))
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
