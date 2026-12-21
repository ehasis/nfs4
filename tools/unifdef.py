"""Resolve preprocessor conditionals on macros with a known value, like unifdef(1) (spec R07, D10).

Only the conditionals that depend on the given macros are resolved: the branch that the preprocessor would take is
kept (without its #if/#else/#endif lines), the others are deleted. A conditional with a macro the tool was not told
about stays as it is (its contents are still processed). One that mixes known and unknown macros is simplified
(three-valued: `defined(H) || defined(K)` with K defined is true; `defined(K) && defined(H)` becomes `#ifdef H`).
An #elif chain that starts with an unknown condition and goes on with a known one is listed as unresolved and left
alone, to be done by hand. Beware of files that #define or #undef a given macro: the tool does not see it.

    python -I tools/unifdef.py -D NFS4_SDL -D NFS4_STATIC -D RE_SHIMS=0 -U THRASH_BUILTIN [--check] files...

-D NAME / -D NAME=VALUE: defined (VALUE is an integer, default 1); -U NAME: not defined.
--check: change nothing, list the files that would change and the unresolved conditionals (exit 1 if any change).
Files are read and written as bytes (LF stays LF). Exit 2 on a malformed conditional (unbalanced #endif...).
"""
import argparse
import re
import sys

DIRECTIVE = re.compile(r'^(\s*)#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)$')
TOKEN = re.compile(r'\s*(defined\s*\(\s*\w+\s*\)|defined\s+\w+|\d+[uUlL]*|\w+|&&|\|\||!=|==|>=|<=|[!()<>])')


def strip_comment(s):
    s = re.sub(r'/\*.*?\*/', ' ', s)
    s = s.split('/*')[0]
    return s.split('//')[0].strip()


def comment_state(line, in_comment):
    """Whether a /* */ comment is open at the end of the line (string and char literals skipped)."""
    i, n = 0, len(line)
    while i < n:
        if in_comment:
            j = line.find('*/', i)
            if j < 0:
                return True
            in_comment, i = False, j + 2
            continue
        c = line[i]
        if c in '"\'':
            j = i + 1
            while j < n and line[j] != c:
                j += 2 if line[j] == '\\' else 1
            i = j + 1
        elif line.startswith('//', i):
            return False
        elif line.startswith('/*', i):
            in_comment, i = True, i + 2
        else:
            i += 1
    return in_comment


def parse(expr):
    """Expression of #if as a tree: ('or'|'and', a, b), ('not', a), ('def', name), ('id', name), ('num', n);
    None for anything else (comparisons, arithmetic)."""
    toks = []
    pos = 0
    while pos < len(expr):
        m = TOKEN.match(expr, pos)
        if m is None or m.end() == pos:
            if expr[pos:].strip() == '':
                break
            return None
        toks.append(m.group(1))
        pos = m.end()

    def prim(i):
        if i >= len(toks):
            raise ValueError
        t = toks[i]
        if t == '!':
            a, i = prim(i + 1)
            return ('not', a), i
        if t == '(':
            a, i = orx(i + 1)
            if i >= len(toks) or toks[i] != ')':
                raise ValueError
            return a, i + 1
        if t.startswith('defined'):
            return ('def', re.search(r'(\w+)\s*\)?\s*$', t[len('defined'):]).group(1)), i + 1
        if t[0].isdigit():
            return ('num', int(re.match(r'\d+', t).group(0))), i + 1
        if re.match(r'\w+$', t):
            return ('id', t), i + 1
        raise ValueError

    def andx(i):
        a, i = prim(i)
        while i < len(toks) and toks[i] == '&&':
            b, i = prim(i + 1)
            a = ('and', a, b)
        return a, i

    def orx(i):
        a, i = andx(i)
        while i < len(toks) and toks[i] == '||':
            b, i = andx(i + 1)
            a = ('or', a, b)
        return a, i

    try:
        tree, i = orx(0)
    except ValueError:
        return None
    return tree if i == len(toks) else None


def simplify(t, defs, undefs):
    """Three-valued: 1, 0, or a tree with only unknown macros left."""
    k = t[0]
    if k == 'num':
        return 1 if t[1] else 0
    if k == 'def':
        return 1 if t[1] in defs else 0 if t[1] in undefs else t
    if k == 'id':
        if t[1] in defs:
            return 1 if defs[t[1]] else 0
        return 0 if t[1] in undefs else t
    if k == 'not':
        a = simplify(t[1], defs, undefs)
        return (1 - a) if a in (0, 1) else ('not', a)
    a, b = simplify(t[1], defs, undefs), simplify(t[2], defs, undefs)
    if k == 'and':
        if a == 0 or b == 0:
            return 0
        if a == 1:
            return b
        return a if b == 1 else ('and', a, b)
    if a == 1 or b == 1:
        return 1
    if a == 0:
        return b
    return a if b == 0 else ('or', a, b)


def known_in(t, defs, undefs):
    if t[0] in ('def', 'id'):
        return t[1] in defs or t[1] in undefs
    if t[0] == 'num':
        return False
    return any(known_in(x, defs, undefs) for x in t[1:])


def text(t, top=True):
    k = t[0]
    if k == 'def':
        return 'defined(%s)' % t[1]
    if k == 'id':
        return t[1]
    if k == 'num':
        return str(t[1])
    if k == 'not':
        return '!' + text(t[1], False)
    s = (' && ' if k == 'and' else ' || ').join(text(x, False) for x in t[1:])
    return s if top else '(' + s + ')'


def evaluate(expr, defs, undefs):
    """1 or 0 when the given macros decide it; a simplified expression (str) when unknown macros are left but known
    ones were in it; None when it names none of the given macros (or cannot be read)."""
    tree = parse(strip_comment(expr))
    if tree is None or not known_in(tree, defs, undefs):
        return None
    v = simplify(tree, defs, undefs)
    return v if v in (0, 1) else text(v)


def process(text, defs, undefs, path, unresolved):
    lines = text.split(b'\n')
    out = []
    # frame: [resolved, taking, taken_any]; unresolved frames keep their lines
    stack = []
    in_comment = False      # a /* */ comment open at the start of the line: a '#' there is text

    def emitting():
        return all(f[1] for f in stack if f[0])

    i = 0
    while i < len(lines):
        raw = lines[i]
        full = raw
        n = 1
        while full.rstrip(b'\r').endswith(b'\\') and i + n < len(lines):    # continued directive
            full = full.rstrip(b'\r')[:-1] + b' ' + lines[i + n]
            n += 1
        m = None if in_comment else DIRECTIVE.match(full.decode('latin-1'))
        block = lines[i:i + n]
        i += n
        in_comment = comment_state(full.decode('latin-1'), in_comment)
        if m is None:
            if emitting():
                out.extend(block)
            continue
        kind, arg = m.group(2), m.group(3)
        if kind in ('if', 'ifdef', 'ifndef'):
            name = strip_comment(arg)
            if kind == 'ifdef':
                v = 1 if name in defs else 0 if name in undefs else None
            elif kind == 'ifndef':
                v = 0 if name in defs else 1 if name in undefs else None
            else:
                v = evaluate(arg, defs, undefs)
            if isinstance(v, str):                  # only unknown macros left: the simpler #if stays
                m2 = re.fullmatch(r'(!?)defined\((\w+)\)', v)
                d = (('#ifndef ' if m2.group(1) else '#ifdef ') + m2.group(2)) if m2 else '#if ' + v
                block = [m.group(1).encode('latin-1') + d.encode('latin-1')]
                v = None
            if v is None:
                stack.append([False, True, False])
                if emitting():
                    out.extend(block)
            else:
                stack.append([True, bool(v), bool(v)])
        elif kind == 'elif':
            if not stack:
                raise SystemExit('%s:%d: #elif without #if' % (path, i))
            f = stack[-1]
            if not f[0]:
                v = evaluate(arg, defs, undefs)
                if v is not None:
                    unresolved.append('%s:%d: #elif%s in an unresolved #if' % (path, i - n + 1, arg))
                if emitting():
                    out.extend(block)
                continue
            v = evaluate(arg, defs, undefs)
            if v is None or isinstance(v, str):
                # the chain goes on with an unknown condition: turn it into an #if of its own when no branch was
                # taken yet, otherwise the rest is dead
                if f[2]:
                    f[1] = False
                else:
                    unresolved.append('%s:%d: #elif%s after resolved branches' % (path, i - n + 1, arg))
                    raise SystemExit('unsupported: ' + unresolved[-1])
            else:
                f[1] = bool(v) and not f[2]
                f[2] = f[2] or bool(v)
        elif kind == 'else':
            if not stack:
                raise SystemExit('%s:%d: #else without #if' % (path, i))
            f = stack[-1]
            if not f[0]:
                if all(g[1] for g in stack[:-1] if g[0]):
                    out.extend(block)
                continue
            f[1] = not f[2]
            f[2] = True
        else:   # endif
            if not stack:
                raise SystemExit('%s:%d: #endif without #if' % (path, i))
            f = stack.pop()
            if not f[0] and emitting():
                out.extend(block)
    if stack:
        raise SystemExit('%s: #if without #endif' % path)
    return b'\n'.join(out)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('-D', action='append', default=[], metavar='NAME[=VALUE]')
    ap.add_argument('-U', action='append', default=[], metavar='NAME')
    ap.add_argument('--check', action='store_true')
    ap.add_argument('files', nargs='+')
    a = ap.parse_args()
    defs = {}
    for d in a.D:
        name, _, val = d.partition('=')
        defs[name] = int(val, 0) if val else 1
    undefs = set(a.U)
    changed, unresolved = [], []
    for p in a.files:
        with open(p, 'rb') as f:
            text = f.read()
        new = process(text, defs, undefs, p, unresolved)
        if new != text:
            changed.append(p)
            if not a.check:
                with open(p, 'wb') as f:
                    f.write(new)
    for p in changed:
        print(('would change ' if a.check else 'changed ') + p)
    for u in unresolved:
        print('unresolved: ' + u)
    print('%d of %d files %s, %d unresolved' % (len(changed), len(a.files), 'to change' if a.check else 'changed',
                                               len(unresolved)))
    sys.exit(1 if a.check and changed else 0)


if __name__ == '__main__':
    main()
