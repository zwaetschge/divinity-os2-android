#!/usr/bin/env python3
"""Original procedural launcher icon (midnight obsidian + golden Source flame diamond)
for Divinity: Original Sin 2 Android across all mipmap densities. Pure Python (zero external assets).
usage: make_icon.py <res dir>"""
import math, os, struct, sys, zlib

def write_png(path, w, h, rgba):
    def chunk(tag, data):
        return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag + data) & 0xFFFFFFFF)
    raw = bytearray()
    row = w * 4
    for y in range(h):
        raw.append(0)
        raw.extend(rgba[y * row:(y + 1) * row])
    png = b'\x89PNG\r\n\x1a\n'
    png += chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0))
    png += chunk(b'IDAT', zlib.compress(bytes(raw), 9))
    png += chunk(b'IEND', b'')
    os.makedirs(os.path.dirname(path) or '.', exist_ok=True)
    with open(path, 'wb') as f:
        f.write(png)

def render(size):
    out = bytearray(size * size * 4)
    s = size / 512.0
    for y in range(size):
        for x in range(size):
            px, py = (x + 0.5) / s, (y + 0.5) / s
            bx = max(16 + 108 - px, px - (496 - 108), 0.0)
            by = max(16 + 108 - py, py - (496 - 108), 0.0)
            if bx * bx + by * by > 108 * 108:
                continue

            dx, dy = px - 256.0, py - 256.0
            dist = math.hypot(dx, dy)
            t = max(0.0, min(1.0, py / 512.0))
            glow = max(0.0, 1.0 - dist / 260.0) ** 1.7

            # Deep obsidian / royal violet-slate background with warm golden-teal Source aura
            r = int(16 + 10 * t + 72 * glow)
            g = int(18 + 12 * t + 54 * glow)
            b = int(28 + 14 * t + 36 * glow)
            a = 255

            # Outer antique gold ornamental ring
            if 186.0 <= dist <= 202.0:
                sh = 0.72 + 0.28 * math.cos((px - py) * 0.015)
                r, g, b = int(218 * sh), int(172 * sh), int(78 * sh)
            elif 176.0 <= dist < 186.0:
                r, g, b = 34, 30, 38

            # Inner faceted Source diamond + flame-spire geometry (100% original procedural)
            ax, ay = abs(dx), abs(dy)
            diam = ax / 128.0 + ay / 168.0
            inner_diam = ax / 68.0 + ay / 96.0
            if diam <= 1.0:
                if diam >= 0.87:
                    # Gold bevel border
                    sh = 0.78 + 0.22 * (1.0 - (dy + 168.0) / 336.0)
                    r, g, b = int(238 * sh), int(192 * sh), int(92 * sh)
                elif inner_diam <= 1.0:
                    # Luminous ethereal Source core (gold-to-cyan energy)
                    core = max(0.0, 1.0 - inner_diam)
                    r = int(85 + 165 * core)
                    g = int(205 + 48 * core)
                    b = int(195 + 35 * core)
                else:
                    # Faceted royal blue-gold crystal planes
                    facet = 0.82 if (dx * dy >= 0) else 0.64
                    r = int((46 + 120 * (1.0 - diam)) * facet)
                    g = int((96 + 110 * (1.0 - diam)) * facet)
                    b = int((128 + 85 * (1.0 - diam)) * facet)

            # Subtle twin golden crown sparks at top & bottom tips
            for ty in (74.0, 438.0):
                td = math.hypot(dx, py - ty)
                if td < 14.0:
                    sp = 1.0 - td / 14.0
                    r = min(255, int(r + 220 * sp))
                    g = min(255, int(g + 185 * sp))
                    b = min(255, int(b + 90 * sp))

            idx = (y * size + x) * 4
            out[idx:idx + 4] = bytes((min(255, r), min(255, g), min(255, b), a))
    return out

def main():
    res = sys.argv[1]
    sizes = {'mdpi': 48, 'hdpi': 72, 'xhdpi': 96, 'xxhdpi': 144, 'xxxhdpi': 192}
    for k, sz in sizes.items():
        write_png(f'{res}/mipmap-{k}/ic_launcher.png', sz, sz, render(sz))
    write_png('docs/icon_512.png', 512, 512, render(512))

if __name__ == '__main__':
    main()
