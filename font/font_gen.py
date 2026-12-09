import array
import sys
from pathlib import Path


def file_to_bytearray(file):
    bits_str = ""

    with open(file, "r", encoding="utf-8") as f:
        for line in f:
            for ch in line:
                if ch == "#" or ch == ".":
                    bits_str += ch

    # pad partial byte
    if len(bits_str) % 8 != 0:
        bits_str += "." * (8 - len(bits_str) % 8)

    bytearr = bytearray()
    byte_count = len(bits_str) // 8

    for i in range(byte_count):
        byte_str = bits_str[i * 8 : i * 8 + 8]
        byte = 0
        for j in range(8):
            if byte_str[j] == "#":
                byte = (byte << 1) | 1
            else:
                byte = byte << 1
        bytearr.append(byte)
    return bytearr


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


bank1_nums = file_to_bytearray(bank1_nums_file)
bank1_alphabet = file_to_bytearray(bank1_alphabet_file)
bank1_symbols = file_to_bytearray(bank1_symbols_file)

bank2_numsymbols = file_to_bytearray(bank2_numsymbols_file)
bank2_alphabet = file_to_bytearray(bank2_alphabet_file)
bank2_othersymbols = file_to_bytearray(bank2_othersymbols_file)

empty_char = file_to_bytearray(empty_char_file)

output_bytearr = bytearray()

# bank 1
output_bytearr.extend(empty_char)
output_bytearr.extend(bank1_nums)
output_bytearr.extend(bank1_alphabet)
output_bytearr.extend(bank1_symbols)

padding = 64 - (len(output_bytearr) // 4)

output_bytearr.extend(empty_char * padding)

# bank 2
output_bytearr.extend(empty_char)
output_bytearr.extend(bank2_numsymbols)
output_bytearr.extend(bank2_alphabet)
output_bytearr.extend(bank2_othersymbols)

# same amount of padding
output_bytearr.extend(empty_char * padding)

print(len(output_bytearr))
assert len(output_bytearr) == 512

output = array.array("H", output_bytearr)
output.byteswap()

with open(output_file_path, "wb") as f:
    output.tofile(f)
