import array
import math
import os
import sys

script_dir = os.path.dirname(os.path.abspath(__file__))
if len(sys.argv) > 1:
    immediate_bios_path = sys.argv[1]
else:
    immediate_bios_path = os.path.join(script_dir, "bios.bin")

lookup_table_list = []

# reciprocal table 1 to 256
for i in range(1, 257):
    lookup_table_list.append(int(256.0 / i))

# sqrt table 0 to 255
for i in range(256):
    lookup_table_list.append(int(math.sqrt(i) * 256))

# sin 0 to 90 deg
for i in range(91):
    lookup_table_list.append(int(math.sin(math.radians(i)) * 256))

# tan 0 to 45 deg
for i in range(46):
    lookup_table_list.append(int(math.tan(math.radians(i)) * 256))

# jump table 0 to 28
firmware_jump_table = 0x4800
jump_table_words = 0x0380 - 0x0309 + 1
for i in range(29):
    lookup_table_list.append(firmware_jump_table + i * 3)

# fill rest with empty
lookup_table_list.extend([0] * (jump_table_words - 29))

# write
lookup_table = array.array("H", lookup_table_list)
with open(immediate_bios_path, "wb") as file:
    file.write(lookup_table)
