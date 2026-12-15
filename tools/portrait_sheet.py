"""Assemble raw portrait renders (tools/out/portraits/EXPR_NN.png, 512 px) into a HUD strip of 256x256 frames
with the chest cut and the cream + brown outline of sprout_portrait_idle_sheet.png.
Run: python3 tools/portrait_sheet.py EXPR OUT.png"""
import glob
import sys

from PIL import Image, ImageFilter

CREAM = (255, 252, 240)
BROWN = (58, 40, 30)
SIZE = 256
CUT_ROW = 241  # chest cut, in 256 px frame rows (same as the idle sheet)


def frame(path):
    im = Image.open(path).convert("RGBA").resize((SIZE, SIZE), Image.LANCZOS)
    a = im.getchannel("A")
    a = a.point(lambda v: v)  # copy
    cut = Image.new("L", (SIZE, SIZE), 0)
    cut.paste(255, (0, 0, SIZE, CUT_ROW))
    from PIL import ImageChops
    a = ImageChops.multiply(a, cut)
    im.putalpha(a)
    solid = a.point(lambda v: 255 if v > 90 else 0)
    cream = solid.filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.GaussianBlur(0.5))
    brown = solid.filter(ImageFilter.MaxFilter(17)).filter(ImageFilter.GaussianBlur(1.2))
    out = Image.new("RGBA", (SIZE, SIZE))
    for col, mask in ((BROWN, brown), (CREAM, cream)):
        out.alpha_composite(Image.merge("RGBA", (*[Image.new("L", (SIZE, SIZE), c) for c in col], mask)))
    out.alpha_composite(im)
    return out


def main():
    expr, dst = sys.argv[1:3]
    paths = sorted(glob.glob("tools/out/portraits/%s_[0-9][0-9].png" % expr))
    sheet = Image.new("RGBA", (SIZE * len(paths), SIZE))
    for i, p in enumerate(paths):
        sheet.alpha_composite(frame(p), (i * SIZE, 0))
    sheet.save(dst)
    print(dst, len(paths), "frames")


main()
