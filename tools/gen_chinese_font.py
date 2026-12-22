import sys
import os

try:
    from PIL import Image, ImageDraw, ImageFont
except ImportError:
    sys.exit("需要 Pillow：请改用带 PIL 的 python 运行")

# 按优先级探测中文字体
FONT_CANDIDATES = [
    "/System/Library/Fonts/Supplemental/Songti.ttc",
    "/System/Library/Fonts/STHeiti Medium.ttc",
    "/System/Library/Fonts/STHeiti Light.ttc",
    "/System/Library/Fonts/PingFang.ttc",
    "/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc",
    "C:/Windows/Fonts/simsun.ttc",
]

SIZE = 16  # 点阵边长


def pick_font(explicit=None):
    if explicit:
        if not os.path.isfile(explicit):
            sys.exit(f"字体文件不存在: {explicit}")
        return explicit
    for f in FONT_CANDIDATES:
        if os.path.isfile(f):
            return f
    sys.exit("没找到中文字体，请用 --font 指定字体文件路径")


def render(ch, font):
    """把单个汉字渲染成 16x16 单色点阵，返回像素访问函数"""
    img = Image.new("1", (SIZE, SIZE), 0)
    draw = ImageDraw.Draw(img)
    # y=-1 让字形上移 1px，避免顶部留白导致裁切
    draw.text((0, -1), ch, font=font, fill=1)
    return img.load()


def to_bytes(px):
    """页寻址取模：2 页 x 16 列，每列 1 字节，bit0 = 顶行"""
    out = []
    for page in range(2):
        for x in range(SIZE):
            byte = 0
            for bit in range(8):
                y = page * 8 + bit
                if px[x, y]:
                    byte |= 1 << bit
            out.append(byte)
    return out


def preview(px):
    """终端里打印字形，## 表示亮点"""
    lines = []
    for y in range(SIZE):
        lines.append("    " + "".join("##" if px[x, y] else "  " for x in range(SIZE)))
    return "\n".join(lines)


def main():
    args = sys.argv[1:]
    if not args:
        sys.exit(__doc__)

    explicit_font = None
    if "--font" in args:
        i = args.index("--font")
        if i + 1 >= len(args):
            sys.exit("--font 后面需要跟字体路径")
        explicit_font = args[i + 1]
        del args[i : i + 2]

    text = "".join(args)
    font_path = pick_font(explicit_font)
    font = ImageFont.truetype(font_path, SIZE)

    print(f"/* 字体: {font_path} */")
    print(f"/* 取模: {SIZE}x{SIZE} 页寻址, bit0=顶行, 每字 32 字节 */\n")

    seen = set()
    for ch in text:
        if ch in seen:
            continue
        seen.add(ch)
        px = render(ch, font)
        data = to_bytes(px)

        print(f"    // {ch}  U+{ord(ch):04X}")
        print(preview(px))
        hexs = ", ".join(f"0x{b:02X}" for b in data)
        print(f"    {{ 0x{ord(ch):04X}, {{ {hexs} }} }}, // {ch}\n")


if __name__ == "__main__":
    main()
