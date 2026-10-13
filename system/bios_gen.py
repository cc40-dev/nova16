import math
import array
import os

script_dir = os.path.dirname(os.path.abspath(__file__))
immediate_bios_path = os.path.join(script_dir, "i_bios.bin")

lookup_table_list = []

for i in range(0, 91):
    lookup_table_list.append(int(math.sin(math.radians(i))*256))
for i in range(0, 90):
    lookup_table_list.append(int(math.tan(math.radians(i))*256))
for i in range(0, 256):
    lookup_table_list.append(int(math.sqrt(i)*256))
for i in range(1,257):
    lookup_table_list.append(int(256.0/i))

lookup_table = array.array('H', lookup_table_list)
with open(immediate_bios_path, "wb") as file:
    file.write(lookup_table)

