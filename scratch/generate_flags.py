#!/usr/bin/env python3
from PIL import Image, ImageDraw
import math
import os

def create_gb_flag():
    img = Image.new('RGBA', (24, 16), (1, 33, 105, 255)) # Royal Blue
    draw = ImageDraw.Draw(img)
    draw.line([(0,0), (24,16)], fill=(255,255,255,255), width=3)
    draw.line([(0,16), (24,0)], fill=(255,255,255,255), width=3)
    draw.line([(0,0), (24,16)], fill=(200,16,46,255), width=1)
    draw.line([(0,16), (24,0)], fill=(200,16,46,255), width=1)
    draw.rectangle([9, 0, 14, 16], fill=(255,255,255,255))
    draw.rectangle([0, 5, 24, 10], fill=(255,255,255,255))
    draw.rectangle([10, 0, 13, 16], fill=(200,16,46,255))
    draw.rectangle([0, 6, 24, 9], fill=(200,16,46,255))
    return img

def create_it_flag():
    img = Image.new('RGBA', (24, 16), (255, 255, 255, 255))
    draw = ImageDraw.Draw(img)
    draw.rectangle([0, 0, 7, 15], fill=(0, 146, 70, 255))    # Green
    draw.rectangle([8, 0, 15, 15], fill=(255, 255, 255, 255))# White
    draw.rectangle([16, 0, 23, 15], fill=(206, 43, 55, 255)) # Red
    return img

def create_es_flag():
    img = Image.new('RGBA', (24, 16), (255, 255, 255, 255))
    draw = ImageDraw.Draw(img)
    draw.rectangle([0, 0, 23, 3], fill=(170, 21, 27, 255))   # Red top
    draw.rectangle([0, 4, 23, 11], fill=(241, 191, 0, 255))  # Yellow center
    draw.rectangle([0, 12, 23, 15], fill=(170, 21, 27, 255)) # Red bottom
    return img

def create_fr_flag():
    img = Image.new('RGBA', (24, 16), (255, 255, 255, 255))
    draw = ImageDraw.Draw(img)
    draw.rectangle([0, 0, 7, 15], fill=(0, 38, 84, 255))     # Blue
    draw.rectangle([8, 0, 15, 15], fill=(255, 255, 255, 255))# White
    draw.rectangle([16, 0, 23, 15], fill=(237, 41, 57, 255)) # Red
    return img

def create_de_flag():
    img = Image.new('RGBA', (24, 16), (255, 255, 255, 255))
    draw = ImageDraw.Draw(img)
    draw.rectangle([0, 0, 23, 4], fill=(0, 0, 0, 255))       # Black
    draw.rectangle([0, 5, 23, 10], fill=(221, 0, 0, 255))    # Red
    draw.rectangle([0, 11, 23, 15], fill=(255, 206, 0, 255)) # Gold
    return img

def create_ru_flag():
    img = Image.new('RGBA', (24, 16), (255, 255, 255, 255))
    draw = ImageDraw.Draw(img)
    draw.rectangle([0, 0, 23, 4], fill=(255, 255, 255, 255)) # White
    draw.rectangle([0, 5, 23, 10], fill=(0, 57, 166, 255))   # Blue
    draw.rectangle([0, 11, 23, 15], fill=(213, 43, 30, 255)) # Red
    return img

def create_cn_flag():
    img = Image.new('RGBA', (24, 16), (222, 41, 16, 255))
    draw = ImageDraw.Draw(img)
    draw.ellipse([2, 2, 7, 7], fill=(255, 222, 0, 255))
    return img

def create_jp_flag():
    img = Image.new('RGBA', (24, 16), (255, 255, 255, 255))
    draw = ImageDraw.Draw(img)
    draw.ellipse([7, 3, 16, 12], fill=(188, 0, 45, 255))
    return img

def create_south_korea_flag():
    img = Image.new('RGBA', (24, 16), (255, 255, 255, 255))
    draw = ImageDraw.Draw(img)
    draw.pieslice([7, 3, 16, 12], 180, 360, fill=(205, 46, 58, 255))
    draw.pieslice([7, 3, 16, 12], 0, 180, fill=(0, 71, 160, 255))
    draw.line([2, 2, 5, 5], fill=(0,0,0,255), width=1)
    draw.line([19, 2, 22, 5], fill=(0,0,0,255), width=1)
    draw.line([2, 11, 5, 14], fill=(0,0,0,255), width=1)
    draw.line([19, 11, 22, 14], fill=(0,0,0,255), width=1)
    return img

def create_north_korea_flag():
    img = Image.new('RGBA', (24, 16), (0, 75, 141, 255))
    draw = ImageDraw.Draw(img)
    draw.rectangle([0, 2, 23, 13], fill=(255, 255, 255, 255))
    draw.rectangle([0, 3, 23, 12], fill=(237, 28, 36, 255))
    draw.ellipse([5, 4, 12, 11], fill=(255, 255, 255, 255))
    draw.ellipse([6, 5, 11, 10], fill=(237, 28, 36, 255))
    return img

def create_combined_korea_flag():
    sk = create_south_korea_flag()
    nk = create_north_korea_flag()
    mask = Image.new('L', (24, 16), 0)
    draw_mask = ImageDraw.Draw(mask)
    draw_mask.polygon([(0, 0), (24, 0), (0, 16)], fill=255)
    combined = Image.composite(sk, nk, mask)
    draw_comb = ImageDraw.Draw(combined)
    draw_comb.line([(0, 16), (24, 0)], fill=(80, 80, 80, 255), width=1)
    return combined

def create_sa_flag():
    img = Image.new('RGBA', (24, 16), (0, 108, 53, 255))
    draw = ImageDraw.Draw(img)
    draw.rectangle([6, 7, 17, 9], fill=(255, 255, 255, 255))
    return img

def create_ro_flag():
    """Romanian flag: Blue, Yellow, Red tricolor"""
    img = Image.new('RGBA', (24, 16), (255, 255, 255, 255))
    draw = ImageDraw.Draw(img)
    draw.rectangle([0, 0, 7, 15], fill=(0, 43, 127, 255))   # Blue
    draw.rectangle([8, 0, 15, 15], fill=(252, 209, 22, 255))# Yellow
    draw.rectangle([16, 0, 23, 15], fill=(206, 17, 38, 255))# Red
    return img

def create_pt_flag():
    """Portuguese flag: Green 2/5, Red 3/5 with sphere emblem"""
    img = Image.new('RGBA', (24, 16), (255, 255, 255, 255))
    draw = ImageDraw.Draw(img)
    draw.rectangle([0, 0, 9, 15], fill=(4, 96, 7, 255))     # Green (2/5)
    draw.rectangle([10, 0, 23, 15], fill=(218, 41, 28, 255)) # Red (3/5)
    # Sphere emblem on boundary line (x=9, y=8)
    draw.ellipse([7, 5, 12, 10], fill=(255, 204, 0, 255))   # Yellow armillary sphere
    draw.rectangle([8, 6, 11, 9], fill=(218, 41, 28, 255))  # Red shield inside
    return img

def main():
    flags = {
        'gb': create_gb_flag(),
        'it': create_it_flag(),
        'es': create_es_flag(),
        'fr': create_fr_flag(),
        'de': create_de_flag(),
        'ru': create_ru_flag(),
        'cn': create_cn_flag(),
        'jp': create_jp_flag(),
        'kr': create_combined_korea_flag(),
        'sa': create_sa_flag(),
        'ro': create_ro_flag(),
        'pt': create_pt_flag(),
    }

    out_dir = "/home/leo/src/c/janus/src/flags"
    os.makedirs(out_dir, exist_ok=True)

    cpp_code = "/* Auto-generated HD PNG flag byte arrays (12 Languages v0.5.5) */\n#include <map>\n#include <vector>\n#include <QString>\n#include <QIcon>\n#include <QPixmap>\n\n"

    for name, img in flags.items():
        png_path = os.path.join(out_dir, f"{name}.png")
        img.save(png_path, format='PNG')
        
        with open(png_path, 'rb') as f:
            data = f.read()

        bytes_str = ", ".join([f"0x{b:02x}" for b in data])
        cpp_code += f"static const unsigned char flag_{name}_png[] = {{ {bytes_str} }};\n"
        cpp_code += f"static const unsigned int flag_{name}_png_len = {len(data)};\n\n"

    cpp_code += """
inline QIcon get_flag_icon(const QString &lang_code) {
    static const std::map<QString, std::pair<const unsigned char*, unsigned int>> flag_map = {
        {"gb", {flag_gb_png, flag_gb_png_len}},
        {"it", {flag_it_png, flag_it_png_len}},
        {"es", {flag_es_png, flag_es_png_len}},
        {"fr", {flag_fr_png, flag_fr_png_len}},
        {"de", {flag_de_png, flag_de_png_len}},
        {"ru", {flag_ru_png, flag_ru_png_len}},
        {"cn", {flag_cn_png, flag_cn_png_len}},
        {"jp", {flag_jp_png, flag_jp_png_len}},
        {"kr", {flag_kr_png, flag_kr_png_len}},
        {"sa", {flag_sa_png, flag_sa_png_len}},
        {"ro", {flag_ro_png, flag_ro_png_len}},
        {"pt", {flag_pt_png, flag_pt_png_len}},
    };

    auto it = flag_map.find(lang_code.toLower());
    if (it != flag_map.end()) {
        QPixmap pix;
        if (pix.loadFromData(it->second.first, it->second.second, "PNG")) {
            return QIcon(pix);
        }
    }
    return QIcon();
}
"""

    header_path = "/home/leo/src/c/janus/include/janus_flags.h"
    with open(header_path, 'w') as f:
        f.write(cpp_code)

    print(f"[OK] Generated {len(flags)} PNG flags (12 Languages including Romanian and Portuguese) into {header_path}")

if __name__ == "__main__":
    main()
