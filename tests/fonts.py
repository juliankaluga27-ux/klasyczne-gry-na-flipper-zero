"""Wyciaga czcionki z firmware.elf SDK do naglowka C: fonts.py firmware.elf > fonts.h"""
import subprocess, struct, sys
elf = sys.argv[1]
d = open(elf, 'rb').read()
sym = {l.split()[2]: int(l.split()[0], 16) for l in subprocess.check_output(['nm', elf], text=True).splitlines() if len(l.split()) == 3}
off, = struct.unpack_from('<I', d, 32); n = struct.unpack_from('<H', d, 48)[0]
secs = [struct.unpack_from('<10I', d, off + 40 * i) for i in range(n)]
def at(a):
    s = next(s for s in secs if s[3] and s[1] == 1 and s[3] <= a < s[3] + s[5])
    return d[s[4] + a - s[3]:]
print('typedef struct { int8_t w, h, x, y, d; uint32_t r[16]; } Glyph;')
for name, f in (('F1', 'u8g2_font_helvB08_tr'), ('F2', 'u8g2_font_haxrcorp4089_tr')):
    b = at(sym[f]); _, _, b0, b1, bw, bh, bx, by, bd = b[:9]
    p = 23; print('static const Glyph %s[128] = {' % name)
    while b[p + 1]:
        v = int.from_bytes(b[p + 2:p + b[p + 1] + 8], 'little'); pos = 0
        def u(k):
            global pos
            r = v >> pos & (1 << k) - 1; pos += k; return r
        w, h, x, y, de = u(bw), u(bh), u(bx) - (1 << bx - 1), u(by) - (1 << by - 1), u(bd) - (1 << bd - 1)
        bits = []
        while len(bits) < w * h:
            z, o = u(b0), u(b1); bits += [0] * z + [1] * o
            while u(1): bits += [0] * z + [1] * o
        rows = [sum(bits[j * w + i] << i for i in range(w)) for j in range(h)]
        if b[p] < 128: print('[%d]={%d,%d,%d,%d,%d,{%s}},' % (b[p], w, h, x, y, de, ','.join(map(str, rows)) or 0))
        p += b[p + 1]
    print('};')
