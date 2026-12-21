"""Compare the frames two runs saved (headless_run.py --dump <dir>: frame_NNNNNN.png) and, optionally, a per-tick
trace against a reference (spec R04).

  python -I tools/frames_diff.py A B                 the frames that differ between A and B (or exist in one only)
  python -I tools/frames_diff.py A B --noise C D     ... leaving out the frames that also differ between C and D
                                                     (two runs of the same build: what is not deterministic)
  python -I tools/frames_diff.py --trace REF GOT [--channels MCAF]
                                                     per-channel comparison of two traces (tests/headless/ref/*.trace
                                                     and headless_run.py --trace), as headless_check.py does it

Frames are compared byte for byte: the driver writes them with the same SDL_SavePNG, so equal pixels give equal
files. Exit code 0 when nothing (unexplained) differs, 1 otherwise.
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import headless_check  # noqa: E402  (by_channel, compare, show_diff)


def frames(d):
    return {f for f in os.listdir(d) if f.startswith('frame_') and f.endswith('.png')}


def differing(a, b):
    """Names present in only one folder or with different bytes."""
    fa, fb = frames(a), frames(b)
    out = set(fa ^ fb)
    for f in fa & fb:
        with open(os.path.join(a, f), 'rb') as x, open(os.path.join(b, f), 'rb') as y:
            if x.read() != y.read():
                out.add(f)
    return out, len(fa | fb)


def trace_cmp(ref, got, channels):
    def lines(p):
        with open(p, encoding='utf-8', errors='replace') as f:
            return [l.rstrip('\n') for l in f if l.strip()]
    want, have = headless_check.by_channel(lines(ref)), headless_check.by_channel(lines(got))
    bad = 0
    for c in channels:
        w, h = want.get(c, []), have.get(c, [])
        first = headless_check.compare(w, h, 0)
        if first is None:
            print('  %s: equal (%d lines)' % (c, len(w)))
        else:
            bad += 1
            print('  %s: differs from line %d (ref %d lines, now %d)' % (c, first + 1, len(w), len(h)))
            headless_check.show_diff(w, h, first, 0)
    return bad == 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('a', help='frames folder (or, with --trace, the reference trace)')
    ap.add_argument('b', help='frames folder (or, with --trace, the trace to check)')
    ap.add_argument('--noise', nargs=2, metavar=('C', 'D'),
                    help='two runs of one build: the frames that differ between them are left out')
    ap.add_argument('--trace', action='store_true', help='compare two traces instead of two frame folders')
    ap.add_argument('--channels', default='MCAF', help='with --trace: the channels to compare (default MCAF)')
    a = ap.parse_args()
    if a.trace:
        sys.exit(0 if trace_cmp(a.a, a.b, a.channels.upper()) else 1)
    for d in [a.a, a.b] + (a.noise or []):
        if not frames(d):
            sys.exit('%s: no frames (did the run save any? see its log)' % d)
    diff, total = differing(a.a, a.b)
    noise = set()
    if a.noise:
        noise, _ = differing(*a.noise)
        print('noise (differ between %s and %s): %d' % (a.noise[0], a.noise[1], len(noise)))
    rest = sorted(diff - noise)
    print('%d frames; %d differ; %d not explained by the noise' % (total, len(diff), len(rest)))
    for f in rest:
        print('  ' + f)
    sys.exit(1 if rest else 0)


if __name__ == '__main__':
    main()
