import os
import math
import random
from PIL import Image, ImageFont, ImageDraw

FONT_FILE = "RobotoMono-Regular.ttf"
OUTPUT_FILE = "src/kernel/font.h"

SIZE = 16

def generate_font_header():
    if not os.path.exists(FONT_FILE):
        print(f"Error: Place '{FONT_FILE}' in this directory first.")
        return

    font = ImageFont.truetype(FONT_FILE, SIZE)
    ascent, descent = font.getmetrics()
    HEIGHT = ascent + descent
    left, top, right, bottom = font.getbbox("M")
    WIDTH = right - left
    print(f"{WIDTH}x{HEIGHT}, SIZE: {SIZE}")

    with open(OUTPUT_FILE, "w") as f:
        f.write("#ifndef ROBOTO_MONO_H\n")
        f.write("#define ROBOTO_MONO_H\n")
        f.write("#include <stdint.h>\n")
        f.write("#include <stddef.h>\n")
        f.write(f"#define FONT_SIZE {SIZE}\n")
        f.write(f"#define FONT_WIDTH  {WIDTH}\n")
        f.write(f"#define FONT_HEIGHT {HEIGHT}\n")
        f.write(f"#define FONT_LENGTH 259\n")
        f.write(f"const uint8_t font_data[259][FONT_HEIGHT][FONT_WIDTH] = {{\n")

        for i in range(256):
            img = Image.new("L", (WIDTH, HEIGHT), 0)
            draw = ImageDraw.Draw(img)
            try:
                char = chr(i)
                if i < 32 or (127 <= i <= 159): 
                    char = " "
            except ValueError:
                char = " "
            draw.text((0, 0), char, font=font, fill=255)
            f.write(f"    [{i}] = {{\n")
            for y in range(HEIGHT):
                f.write("        {")
                row_pixels = []
                for x in range(WIDTH):
                    bit = img.getpixel((x, y))
                    row_pixels.append(f"{bit:>3}")
                f.write(", ".join(row_pixels))
                f.write("},\n")
            f.write("    },\n")

        ###### SPECIAL START ######
        SCALE = 8
        SW = WIDTH * SCALE
        SH = HEIGHT * SCALE
        MID_Y = SH // 2

        # POWERLINE BLOCK
        f.write(f"    [256] = {{\n")
        for y in range(HEIGHT):
            f.write("        {")
            row_pixels = [f"255" for _ in range(WIDTH)]
            f.write(", ".join(row_pixels))
            f.write("},\n")
        f.write("    },\n")

        # POWERLINE ARROW LEFT
        img_left = Image.new("L", (SW, SH), 0)
        draw_left = ImageDraw.Draw(img_left)
        draw_left.polygon([(SW, 0), (SW, SH), (0, MID_Y)], fill=255)
        img_left = img_left.resize((WIDTH, HEIGHT), Image.Resampling.LANCZOS)

        f.write(f"    [257] = {{\n")
        for y in range(HEIGHT):
            f.write("        {")
            row_pixels = []
            for x in range(WIDTH):
                bit = img_left.getpixel((x, y))
                row_pixels.append(f"{bit:>3}")
            f.write(", ".join(row_pixels))
            f.write("},\n")
        f.write("    },\n")

        # POWERLINE ARROW RIGHT
        img_right = Image.new("L", (SW, SH), 0)
        draw_right = ImageDraw.Draw(img_right)
        draw_right.polygon([(0, 0), (0, SH), (SW, MID_Y)], fill=255)
        img_right = img_right.resize((WIDTH, HEIGHT), Image.Resampling.LANCZOS)
        f.write(f"    [258] = {{\n")
        for y in range(HEIGHT):
            f.write("        {")
            row_pixels = []
            for x in range(WIDTH):
                bit = img_right.getpixel((x, y))
                row_pixels.append(f"{bit:>3}")
            f.write(", ".join(row_pixels))
            f.write("},\n")
        f.write("    },\n")
        ###### SPECIAL END ######

        f.write("};\n\n")
        f.write("#endif\n")

if __name__ == "__main__":
    generate_font_header()