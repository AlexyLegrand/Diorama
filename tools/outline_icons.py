"""Turn raw icon renders into HUD icons with the cream + brown outline of crystal_lotus_icon.png.
Run: python3 tools/outline_icons.py RAW.png OUT.png OUT_EMPTY.png [SIZE]
The empty version is the translucent dark silhouette used by golden_seed_icon_empty.png."""
import sys

from PIL import Image, ImageChops, ImageFilter

CREAM = (255, 252, 240)
BROWN = (90, 55, 15)
EMPTY_FILL = (60, 35, 10, 110)


def dilate(mask, radius):
    return mask.filter(ImageFilter.MaxFilter(radius * 2 + 1))


def main():
    raw, out, out_empty = sys.argv[1:4]
    size = int(sys.argv[4]) if len(sys.argv) > 4 else 256
    im = Image.open(raw).convert("RGBA")
    im = im.crop(im.getchannel("A").getbbox())
    fit = int(size * 0.76)
    scale = fit / max(im.size)
    im = im.resize((max(1, round(im.width * scale)), max(1, round(im.height * scale))), Image.LANCZOS)
    body = Image.new("RGBA", (size, size))
    body.alpha_composite(im, ((size - im.width) // 2, (size - im.height) // 2))
    a = body.getchannel("A").point(lambda v: 255 if v > 100 else 0)
    cream_r, brown_r = size // 48, size // 26
    cream = dilate(a, cream_r).filter(ImageFilter.GaussianBlur(0.6))
    brown = dilate(a, brown_r).filter(ImageFilter.GaussianBlur(1.0))

    def layered(top):
        res = Image.new("RGBA", (size, size))
        res.alpha_composite(Image.merge("RGBA", (*[Image.new("L", (size, size), c) for c in BROWN], brown)))
        res.alpha_composite(Image.merge("RGBA", (*[Image.new("L", (size, size), c) for c in CREAM], cream)))
        # cut the inside of the cream ring so the empty version can be translucent
        hole = ImageChops.multiply(res.getchannel("A"), ImageChops.invert(a))
        res.putalpha(hole)
        res.alpha_composite(top)
        return res

    layered(body).save(out)
    fill = Image.merge("RGBA", (*[Image.new("L", (size, size), c) for c in EMPTY_FILL[:3]],
                                a.point(lambda v: EMPTY_FILL[3] if v else 0)))
    layered(fill).save(out_empty)


main()
