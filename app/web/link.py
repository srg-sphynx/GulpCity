"""link.py <web.o> <gulp.wasm>: turns clang's one WebAssembly object into a module a browser loads.

A single object needs very little linking, and doing it here means that clang is the only tool
the browser version needs. Memory and the stack pointer stay imports; game.js supplies them:
the stack is the first 128 KB and data follows it."""
import sys

DATA, PAGES = 128 * 1024, 128
src = open(sys.argv[1], 'rb').read()


class Reader:
    def __init__(self, data, at=0):
        self.d, self.at = data, at
    def byte(self):
        self.at += 1
        return self.d[self.at - 1]
    def u(self):
        v = s = 0
        while True:
            b = self.byte(); v |= (b & 127) << s; s += 7
            if b < 128: return v
    def s(self):
        v = s = 0
        while True:
            b = self.byte(); v |= (b & 127) << s; s += 7
            if b < 128: return v - (1 << s) if b & 64 else v
    def raw(self, n):
        self.at += n
        return self.d[self.at - n:self.at]
    def name(self):
        return self.raw(self.u()).decode()


def leb(v):
    out = b''
    while True:
        b = v & 127; v >>= 7
        if v: out += bytes([b | 128])
        else: return out + bytes([b])


def padded(v):                                  # clang leaves five bytes for every address
    return bytes([v >> 7 * i & 127 | (128 if i < 4 else 0) for i in range(5)])


def text(s):
    return leb(len(s)) + s.encode()


assert src[:8] == b'\0asm\1\0\0\0'
r, sections, custom, order = Reader(src, 8), {}, {}, []        # order: section number -> kind
while r.at < len(src):
    kind = r.byte(); body = r.raw(r.u())
    order.append(kind)
    if kind: sections[kind] = bytearray(body)
    else: c = Reader(body); n = c.name(); custom[n] = body[c.at:]

q, imports = Reader(sections[2]), []
for _ in range(q.u()):
    begin = q.at; module, field, kind = q.name(), q.name(), q.byte()
    assert module == 'env' and (kind, field) in ((2, '__linear_memory'), (3, '__stack_pointer'), (1, '__indirect_function_table')), f'needs {field}: the game must not call anything outside itself'
    if kind == 1: q.byte()
    if kind == 3: q.byte(); q.byte()
    elif q.u() & 1: q.u(); q.u()
    else: q.u()
    if kind != 1: imports.append(q.d[begin:q.at])       # no function pointers, so no table (checked below)

q = Reader(sections[11]); segments = []
for _ in range(q.u()):
    assert q.u() == 0 and q.byte() == 0x41; q.s(); assert q.byte() == 0x0b
    n = q.u(); segments.append((q.at, n)); q.raw(n)

q = Reader(custom['linking']); assert q.u() == 2
align, symbols, exports = [], [], []
while q.at < len(q.d):
    kind, size = q.byte(), q.u(); end = q.at + size
    if kind == 5:
        for _ in range(q.u()): q.name(); align.append(1 << q.u()); q.u()
    elif kind == 8:
        for _ in range(q.u()):
            t, flags = q.byte(), q.u()
            if t == 1:
                n = q.name(); symbols.append((q.u(), q.u(), q.u()) if not flags & 16 else None)
            elif t == 3: q.u(); symbols.append(None)
            else:
                i = q.u(); n = q.name() if not flags & 16 or flags & 64 else ''
                symbols.append(None)
                if t == 0 and n.startswith('web_'): exports.append((n, i))
    q.at = end

where, at = [], DATA
for (_, n), a in zip(segments, align):
    at = (at + a - 1) // a * a; where.append(at); at += n
assert at < PAGES * 65536, f'{at} bytes of memory is more than game.js provides'

for name, body in custom.items():
    if not name.startswith('reloc.'): continue
    q = Reader(body); target = sections[order[q.u()]]
    for _ in range(q.u()):
        kind, off, i = q.byte(), q.u(), q.u()
        add = q.s() if kind in (3, 4, 5, 8, 9) else 0
        if kind in (0, 6, 7): continue           # functions, types and globals keep their numbers
        assert kind in (3, 4, 5), f'relocation {kind} is not handled'
        seg, base, _ = symbols[i]; v = where[seg] + base + add
        target[off:off + (4 if kind == 5 else 5)] = v.to_bytes(4, 'little') if kind == 5 else padded(v)

out = b''; data = sections[11]; kept = []
for (o, n), w in zip(segments, where):
    b = bytes(data[o:o + n]).rstrip(b'\0')       # memory starts as zeros
    if b: kept.append(b'\0\x41' + padded(w) + b'\x0b' + leb(len(b)) + b)
new = {2: leb(len(imports)) + b''.join(bytes(i) for i in imports), 11: leb(len(kept)) + b''.join(kept), 7: leb(len(exports)) + b''.join(text(n) + b'\0' + leb(i) for n, i in exports)}
for kind in (1, 2, 3, 6, 7, 10, 11):
    body = new.get(kind) or bytes(sections.get(kind, b''))
    if body: out += bytes([kind]) + leb(len(body)) + body
open(sys.argv[2], 'wb').write(src[:8] + out)
print(f'{sys.argv[2]}: {len(out) + 8} bytes, {(at - DATA) // 1024} KB of memory, {len(exports)} functions')
