"""Tach rieng tu danh thuc tu goi model ESP-SR: make_wakeword.py <srmodels.bin> <ten, vd wn9_hiesp>
Goi goc nam trong framework-arduinoespressif32-libs/esp32s3/esp_sr/srmodels.bin."""
import os, struct, sys
b = open(sys.argv[1], "rb").read()
want = sys.argv[2].encode()
o, files = 4, None
for _ in range(struct.unpack_from("<i", b)[0]):
    name, k = b[o:o + 32].rstrip(b"\0"), struct.unpack_from("<i", b, o + 32)[0]
    o += 36
    items = [(b[o + 40 * i:o + 40 * i + 32], *struct.unpack_from("<ii", b, o + 40 * i + 32)) for i in range(k)]
    o += 40 * k
    if name == want:
        files = items
assert files, "khong co model nay"
pos = 4 + 36 + 40 * len(files)
head, data = struct.pack("<i32si", 1, want, len(files)), b""
for name, start, size in files:
    head += struct.pack("<32sii", name, pos + len(data), size)
    data += b[start:start + size]
open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "models", "wakeword.bin"), "wb").write(head + data)
