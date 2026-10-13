"""Kör från projektmappen: py tools/convert_clock_png.py. Kräver Pillow."""
from pathlib import Path
from datetime import datetime
import shutil
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
INPUT = ROOT / 'clock-images' / 'png'
OUTPUT = ROOT / 'src' / 'clock_assets.h'


def encode_runs(raw):
    encoded = bytearray()
    start = 0
    while start < len(raw):
        end = start + 1
        while end < len(raw) and raw[end] == raw[start] and end - start < 255:
            end += 1
        encoded.extend((end - start, raw[start]))
        start = end
    return bytes(encoded)


def convert():
    names = [(f'top_{m:02}', 200) for m in range(0, 60, 5)]
    names += [(f'hour_{h:02}', 280) for h in range(1, 13)]
    pieces = ['#pragma once\n#include <Arduino.h>\n']
    total = 0

    # Kontrollera och konvertera alla bilder innan befintlig fil ändras.
    for name, height in names:
        path = INPUT / (name + '.png')
        with Image.open(path) as image:
            if image.size != (800, height):
                raise ValueError(f'{path.name}: ska vara 800 × {height} pixlar')
            rgba = image.convert('RGBA')
            white = Image.new('RGBA', rgba.size, (255, 255, 255, 255))
            gray = Image.alpha_composite(white, rgba).convert('L')
            levels = bytes((p * 3 + 127) // 255 for p in gray.tobytes())
            raw = bytes(
                (levels[i] << 6) | (levels[i+1] << 4)
                | (levels[i+2] << 2) | levels[i+3]
                for i in range(0, len(levels), 4)
            )
        encoded = encode_runs(raw)
        decoded = b''.join(bytes([encoded[i+1]]) * encoded[i]
                           for i in range(0, len(encoded), 2))
        if decoded != raw or len(raw) != 200 * height:
            raise ValueError('Intern avkodningskontroll misslyckades')
        total += len(encoded)
        body = '\n'.join(
            '    ' + ','.join(f'0x{x:02x}' for x in encoded[i:i+24]) + ','
            for i in range(0, len(encoded), 24)
        )
        pieces.append(f'static const uint8_t {name}[] PROGMEM = {{\n{body}\n}};\n')

    pieces.append('struct ClockImage { const uint8_t* data; uint32_t size; };\n')
    for table, group in [('clockTops', names[:12]), ('clockHours', names[12:])]:
        pieces.append(f'static const ClockImage {table}[12] = {{\n'
                      + ''.join(f'    {{{n}, sizeof({n})}},\n' for n, _ in group)
                      + '};\n')

    OUTPUT.parent.mkdir(exist_ok=True)
    if OUTPUT.exists():
        stamp = datetime.now().strftime('%Y%m%d-%H%M%S-%f')
        backup = OUTPUT.with_name(f'clock_assets.backup-{stamp}.txt')
        shutil.copy2(OUTPUT, backup)
        print('Säkerhetskopia:', backup.name)

    temporary = OUTPUT.with_suffix('.tmp')
    temporary.write_text('\n'.join(pieces), encoding='utf-8')
    temporary.replace(OUTPUT)
    print('Klart: skapade src/clock_assets.h från 24 PNG-bilder.')
    print('Komprimerade bilddata:', total, 'byte. Kontrollera flashminnet vid bygget.')


if __name__ == '__main__':
    try:
        convert()
    except (OSError, ValueError) as error:
        print('Konverteringen avbröts:', error)
        raise SystemExit(1)
