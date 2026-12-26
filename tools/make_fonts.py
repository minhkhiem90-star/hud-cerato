"""Tao src/hud_fonts.h (font VLW khu rang cua) tu Barlow Condensed SemiBold (giay phep OFL)."""
import os, struct, unicodedata
from PIL import Image, ImageDraw, ImageFont
here = os.path.dirname(os.path.abspath(__file__))
ttf = os.path.join(here, "BarlowCondensed-SemiBold.ttf")
DIG = "0123456789-"
VN = "aăâeêioôơuưy"
TXT = "".join(chr(c) for c in range(33, 127)) + "°đĐ" + VN + VN.upper()
TXT += "".join(unicodedata.normalize("NFC", v + t) for v in VN + VN.upper() for t in "\u0300\u0301\u0303\u0309\u0323")
out = ["// Tu sinh boi tools/make_fonts.py - khong sua tay\n#pragma once\n#include <stdint.h>\n"]
for name, size, chars in (("font_huge", 215, DIG), ("font_big", 150, DIG + ":"), ("font_sport", 125, DIG),
                          ("font_limit2", 68, DIG + ":"), ("font_limit3", 54, DIG),
                          ("font_mid", 46, DIG + "."),
                          ("font_date", 34, DIG + "/,Thứ Hai Ba Tư Năm Sáu Bảy Chủ Nhật".replace(" ", "")), ("font_text", 24, TXT)):
    f = ImageFont.truetype(ttf, size)
    asc = -f.getbbox("0", anchor="ls")[1]
    heads, bits = b"", b""
    cs = sorted(set(chars))
    for c in cs:
        x0, y0, x1, y1 = f.getbbox(c, anchor="ls")
        w, h = x1 - x0, y1 - y0
        im = Image.new("L", (w, h))
        ImageDraw.Draw(im).text((-x0, -y0), c, font=f, fill=255, anchor="ls")
        heads += struct.pack(">7i", ord(c), h, w, round(f.getlength(c)), -y0, x0, 0)
        bits += im.tobytes()
    data = struct.pack(">6i", len(cs), 11, size, 0, asc, 0) + heads + bits
    out.append(f"static const uint8_t {name}[{len(data)}] = {{\n")
    out += [",".join(map(str, data[i:i+40])) + ",\n" for i in range(0, len(data), 40)]
    out.append("};\n")
open(os.path.join(here, "..", "src", "hud_fonts.h"), "w").write("".join(out))
