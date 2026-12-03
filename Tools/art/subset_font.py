"""中国語（簡体字）の画面のフォントを、使う字だけに減らして同梱する。

    python Tools/art/subset_font.py

元の Noto Sans CJK SC（約16MB、約65000字）はそのままでは重く、リポジトリに入れにくい。
次の字だけを残して ChronoSort/Assets/Fonts/NotoSansCJKsc-Subset.otf に書き出す。
    - GB2312 の全字（常用の簡体字 6763 字と記号。あとから訳を足しても、たいていはこの中に入る）
    - ASCII と Latin-1、よく使う記号
    - 中国語の文字列の表・カードの訳（Data/Text/zh.json、Data/Text/Cards/zh.json）に出てくる字
    - 中国語の画面にも出る、ほかの言語の字（設定の言語の札「日本語」、絵の出典の作者名など）

訳を書き足したら、このスクリプトを流し直す（足りない字があれば、書き出す前に一覧を出す）。
元のフォントは Tools/art/fonts/NotoSansCJKsc-Regular.otf に置く（gitignore。notofonts/noto-cjk の
Sans/OTF/SimplifiedChinese/ から取ってくる。OFL）。
"""

import json
import sys
from pathlib import Path

from fontTools import subset
from fontTools.ttLib import TTFont

ROOT = Path(__file__).resolve().parents[2]
SOURCE = Path(__file__).resolve().parent / "fonts" / "NotoSansCJKsc-Regular.otf"
OUTPUT = ROOT / "ChronoSort" / "Assets" / "Fonts" / "NotoSansCJKsc-Subset.otf"
DATA = ROOT / "ChronoSort" / "Assets" / "Data"

# 中国語の画面にも出る、ほかの言語の字（OptionsSheet.cpp の言語の札）
EXTRA_TEXT = "日本語 English 简体中文 ????"


def gb2312_chars():
    """GB2312 に入っている字をすべて返す。"""
    chars = set()
    for high in range(0xA1, 0xF8):
        for low in range(0xA1, 0xFF):
            try:
                chars.add(bytes((high, low)).decode("gb2312"))
            except UnicodeDecodeError:
                pass
    return chars


def strings_in(value):
    """JSON の値に含まれる文字列をすべて返す。"""
    if isinstance(value, str):
        yield value
    elif isinstance(value, dict):
        for item in value.values():
            yield from strings_in(item)
    elif isinstance(value, list):
        for item in value:
            yield from strings_in(item)


def wanted_chars():
    chars = gb2312_chars()
    chars.update(chr(c) for c in range(0x20, 0x7F))
    chars.update(chr(c) for c in range(0xA0, 0x100))
    chars.update("‐–—―‘’“”…‰′″※←→↑↓○●◎△▲□■☆★、。，．・：；？！（）《》〈〉「」『』【】〔〕～·")
    chars.update(EXTRA_TEXT)
    for path in (DATA / "Text" / "zh.json", DATA / "Text" / "Cards" / "zh.json", DATA / "Credits.json"):
        for text in strings_in(json.loads(path.read_text(encoding="utf-8"))):
            chars.update(text)
    return {c for c in chars if not c.isspace() or c == " "}


def main():
    if not SOURCE.exists():
        raise SystemExit(f"font not found: {SOURCE}（notofonts/noto-cjk から取ってくる）")
    chars = wanted_chars()
    cmap = TTFont(SOURCE).getBestCmap()
    # 元のフォントにも無い字（キリル文字や絵文字など）は、画面では豆腐になる。中国語の文字列にあれば止める
    missing = sorted(c for c in chars if ord(c) not in cmap)
    used = set()
    for path in (DATA / "Text" / "zh.json", DATA / "Text" / "Cards" / "zh.json"):
        for text in strings_in(json.loads(path.read_text(encoding="utf-8"))):
            used.update(text)
    broken = [c for c in missing if c in used]
    if broken:
        raise SystemExit("the Chinese text uses characters the font lacks: " + "".join(broken))

    options = subset.Options()
    options.layout_features = ["*"]
    options.name_IDs = ["*"]
    options.notdef_outline = True
    options.desubroutinize = False
    font = TTFont(SOURCE)
    subsetter = subset.Subsetter(options)
    subsetter.populate(unicodes=[ord(c) for c in chars if ord(c) in cmap])
    subsetter.subset(font)
    font.save(OUTPUT)
    print(f"kept {len(chars) - len(missing)} characters, {OUTPUT.stat().st_size / 1e6:.1f} MB -> {OUTPUT}")
    if missing:
        print(f"{len(missing)} characters are not in the source font (credits only): {''.join(missing[:40])}")


if __name__ == "__main__":
    sys.exit(main())
