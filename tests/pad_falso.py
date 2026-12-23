"""A pretend GamePad on 127.0.0.1 for WUP Stream PC. It announces itself ('B' to port 50001) while nobody is connected,
answers with reports every 5 ms, and plays a script from the moment a computer connects.
usage: padfalso.py SECONDS SCRIPT     SCRIPT: "t:buttonshex[:x,y];..." (t in s; x,y = a finger on the screen); "mudo" stops answering"""
import os, socket, struct, sys, time
V3 = os.environ.get("PAD_V3") == "1"; old = 0; NAME = None        # PAD_V3=1: as strict as the Homebrew Menu's Stream
end = time.perf_counter() + float(sys.argv[1]); steps = []
for p in (sys.argv[2] if len(sys.argv) > 2 else "").split(";"):
    if p:
        a = p.split(":"); steps.append((float(a[0]), a[1], a[2] if len(a) > 2 else None))
s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); s.bind(("127.0.0.1", 50000)); s.setblocking(False)
P = 0.0166833; t0 = time.perf_counter(); peer = None; last = 0; nextb = 0; nextr = 0; seq = 0
kinds = {}; got = {}; done = set(); frames = keys = stalls = queue = 0; need = 1; bytes_v = 0; nextref = t0 + P; t_on = 0; loud = 0
def rep(b, touch, gyro=(700, -300, 450)):
    r = bytearray(128); struct.pack_into("<H", r, 0, seq & 0xffff); r[2] = b >> 8 & 0xff; r[3] = b & 0xff
    r[0x50] = (0x80 if b & 0x10000 else 0) | (0x40 if b & 0x20000 else 0) | (0x20 if b & 0x40000 else 0)
    for i in range(4): struct.pack_into("<H", r, 6 + 2 * i, 0x800)
    struct.pack_into("<hhh", r, 15, 0, 0, -8192)
    for i, v in enumerate(gyro): r[21 + 3 * i:24 + 3 * i] = (v & 0xffffff).to_bytes(3, "little")
    if touch:
        x, y = (int(v) for v in touch.split(","))
        rx, ry = 107 + x * (3980 - 107) // 854, 3895 - y * (3895 - 155) // 480
        for i in range(10): struct.pack_into("<HH", r, 36 + 4 * i, 0x8000 | rx, 0x8000 | ry)
    return bytes(r)
while time.perf_counter() < end:
    now = time.perf_counter()
    while True:
        try: b, a = s.recvfrom(2048)
        except BlockingIOError: break
        except ConnectionResetError: continue
        if V3 and b[:1] == b"H" and (len(b) < 32 or b[1] != 3): old += 1; continue   # (the Homebrew Menu's Stream answers protocol 3 only)
        if V3 and peer is None and b[:1] != b"H": continue
        last = now
        if peer != a:
            peer = a; t_on = now; got = {}; done = set(); frames = keys = stalls = queue = bytes_v = loud = 0; need = 1; kinds = {}
            print("conectado", "hola:", len(b), "bytes, version", b[1], b[8:32].rstrip(b"\0").decode() if len(b) >= 32 else "", flush=True)
        k = chr(b[0]); kinds[k] = kinds.get(k, 0) + 1
        if k == "Q": print(f"adios a los {now-t_on:.1f} s", flush=True)
        if k == "A" and any(b[8:]): loud += 1
        if k == "V" and len(b) >= 16:
            idr = b[1]; f, o, n = struct.unpack_from("<III", b, 4); bytes_v += len(b)
            if f in done: continue
            g = got.setdefault(f, {}); g[o] = len(b) - 16
            if sum(g.values()) >= n:
                done.add(f); del got[f]
                if need and not idr: continue
                if idr: need = queue = 0; keys += 1
                queue += 1; frames += 1
    if peer and now - last > 1.5:
        d = last - t_on; print(f"sesion {d:.1f} s: {frames} imagenes ({frames/max(d,.1):.1f}/s), {keys} completas, {stalls} paradas, video {bytes_v*8/max(d,.1)/1000:.0f} kbps, paquetes {kinds}, con sonido {loud}", flush=True); peer = None
    while now >= nextref:
        nextref += P
        if frames and not need:
            if queue: queue -= 1
            elif now - last < .1: need = 1; stalls += 1
    if len(sys.argv) < 4 and not peer and now >= nextb: s.sendto(b"B\x01\0\0", ("127.0.0.1", 50001)); nextb = now + 1
    if peer and now >= nextr:
        nextr = now + .005; seq += 1; cur = (0, "0", None)
        for st in steps:
            if now - t_on >= st[0]: cur = st
        if cur[1] != "mudo":
            if cur[1] == "congelado": seq -= 1; cur = (0, "0", None)     # answers, but its report does not change
            since = int(((now - t0) % P) * 997300) & 0xffff
            try: s.sendto(b"I" + bytes([need | min(queue + 1, 7) << 1]) + struct.pack("<H", since) + b"\3\0\0\0" + rep(int(cur[1], 16), cur[2]), peer)
            except OSError: pass
    time.sleep(.0003)
if peer: d = last - t_on; print(f"(final) sesion {d:.1f} s: {frames} imagenes ({frames/max(d,.1):.1f}/s), {keys} completas, {stalls} paradas, {kinds}, con sonido {loud}")

if V3: print("saludos de otra version:", old, flush=True)
