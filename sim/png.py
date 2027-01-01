# PPM frames -> one PNG contact sheet: two columns at 3x, four at 2x when there are many. Stdlib only.
import glob, struct, sys, zlib
src = sys.argv[1] if len(sys.argv) > 1 else "sim/out"
dst = sys.argv[2] if len(sys.argv) > 2 else src + "/sheet.png"
frames = []
for p in sorted(glob.glob(src + "/*.ppm")):
    data = open(p, "rb").read().split(b"\n", 1)[1]
    frames.append([data[y * 720:(y + 1) * 720] for y in range(135)])
G = 12
S, N = (2, 4) if len(frames) > 8 else (3, 2)
R = (len(frames) + N - 1) // N
W, H = N * 240 * S + (N + 1) * G, R * 135 * S + (R + 1) * G
img = [bytearray(b"\x80\x80\x80" * W) for _ in range(H)]
for i, f in enumerate(frames):
    x0, y0 = G + (i % N) * (240 * S + G), G + (i // N) * (135 * S + G)
    for y in range(135 * S):
        row = f[y // S]
        line = b"".join(row[x * 3:x * 3 + 3] * S for x in range(240))
        img[y0 + y][x0 * 3:x0 * 3 + len(line)] = line
def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))
def save(path, W, H, img):
    open(path, "wb").write(b"\x89PNG\r\n\x1a\n"
    + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0))
    + chunk(b"IDAT", zlib.compress(b"".join(b"\0" + bytes(r) for r in img))) + chunk(b"IEND", b""))
save(dst, W, H, img)
if len(sys.argv) == 1:  # for the Hub: the icons of the menus, and him as he grows
    for name in ("guide", "growth"):
        head, data = open(src + "/" + name + ".sheet", "rb").read().split(b"\n", 1)
        w, h = (int(n) for n in head.split()[1:3])
        save("server/src/" + name + ".png", w, h, [data[y * w * 3:(y + 1) * w * 3] for y in range(h)])
