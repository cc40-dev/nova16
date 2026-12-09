import array
import sys
from pathlib import Path

# Each glyph is 6 rows of 5 pixels, written with a 1-column left margin.
GLYPH_ROWS = 6
GLYPH_COLS = 5
GLYPH_BITS = GLYPH_ROWS * GLYPH_COLS

# The display font table wants 2 words per character:
#   word 1: 1 flag bit (MSB) + 15 pixel bits (rows 1-3)
#   word 2: 1 flag bit (MSB) + 15 pixel bits (rows 4-6)
# The word 1 flag is the tail flag: a '#' in the glyph's left margin column
# sets it (used by descenders like g, j, p, q, y). The word 2 flag is unused
# for now and stays 0.
WORDS_PER_GLYPH = 2
GLYPHS_PER_BANK = 64
WORDS_PER_BANK = GLYPHS_PER_BANK * WORDS_PER_GLYPH


def file_to_glyphs(file):
    glyphs = []
    rows = []
    has_tail = False

    with open(file, "r", encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if not line:
                continue

            # has_tail flag
            if line[0] == "#":
                has_tail = True

            # pixels
            row = "".join(ch for ch in line[1:] if ch == "#" or ch == ".")
            rows.append(row)

            if len(rows) == GLYPH_ROWS:
                glyphs.append((has_tail, rows))
                rows = []
                has_tail = False

    return glyphs


def glyph_to_words(has_tail, rows):
    bits = "".join(rows)
    if len(bits) != GLYPH_BITS:
        raise ValueError(f"glyph has {len(bits)} bits, expected {GLYPH_BITS}")

    bits = bits.replace("#", "1").replace(".", "0")

    # print_char reads bit 0 as the top-left pixel, so each 15-bit half is
    # packed least significant bit first.
    word1 = int(bits[:15][::-1], 2)
    word2 = int(bits[15:][::-1], 2)

    # word 1 MSB is the tail flag; word 2 MSB is unused and stays 0.
    if has_tail:
        word1 |= 1 << 15

    return [word1, word2]


def file_to_words(file):
    words = []
    for has_tail, glyph in file_to_glyphs(file):
        words.extend(glyph_to_words(has_tail, glyph))
    return words


# output file
if len(sys.argv) > 1:
    output_file_path = sys.argv[1]
else:
    output_file_path = Path(__file__).resolve().parent / "fonts.bin"

# sibling files
bank1_nums_file = Path(__file__).resolve().parent / "nums.txt"
bank1_alphabet_file = Path(__file__).resolve().parent / "lower_letters.txt"
bank1_symbols_file = Path(__file__).resolve().parent / "bank1_symbols.txt"

bank2_numsymbols_file = Path(__file__).resolve().parent / "bank2_numsymbols.txt"
bank2_alphabet_file = Path(__file__).resolve().parent / "upper_letters.txt"
bank2_othersymbols_file = Path(__file__).resolve().parent / "bank2_othersymbols.txt"

empty_char_file = Path(__file__).resolve().parent / "empty_char.txt"


def build_bank(files):
    # every bank starts with the empty character at slot 0
    words = file_to_words(empty_char_file)
    for file in files:
        words.extend(file_to_words(file))

    # pad the rest of the bank with empty characters
    while len(words) < WORDS_PER_BANK:
        words.extend(file_to_words(empty_char_file))

    return words[:WORDS_PER_BANK]


bank1 = build_bank([bank1_nums_file, bank1_alphabet_file, bank1_symbols_file])
bank2 = build_bank(
    [bank2_numsymbols_file, bank2_alphabet_file, bank2_othersymbols_file]
)

output_words = bank1 + bank2
assert len(output_words) == 256

output = array.array("H", output_words)

with open(output_file_path, "wb") as f:
    output.tofile(f)
