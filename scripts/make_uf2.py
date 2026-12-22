import struct
from pathlib import Path

UF2_MAGIC_START = (0x0A324655, 0x9E5D5157)
UF2_MAGIC_END = 0x0AB16F30
UF2_FLAG_FAMILY_ID = 0x2000
SAMD21_FAMILY_ID = 0x68ED2B88
PAYLOAD_SIZE = 256


def bin_to_uf2(data, start_address):
    chunks = [data[i:i + PAYLOAD_SIZE] for i in range(0, len(data), PAYLOAD_SIZE)]
    blocks = []
    for i, chunk in enumerate(chunks):
        header = struct.pack("<8I", *UF2_MAGIC_START, UF2_FLAG_FAMILY_ID,
                             start_address + i * PAYLOAD_SIZE, PAYLOAD_SIZE,
                             i, len(chunks), SAMD21_FAMILY_ID)
        blocks.append(header + chunk.ljust(476, b"\0") + struct.pack("<I", UF2_MAGIC_END))
    return b"".join(blocks)


def make_uf2(target, source, env):
    bin_path = Path(target[0].get_abspath())
    start_address = int(env.BoardConfig().get("upload.offset_address"), 16)
    uf2_path = bin_path.with_suffix(".uf2")
    uf2_path.write_bytes(bin_to_uf2(bin_path.read_bytes(), start_address))
    print(f"Created {uf2_path}")


try:
    Import("env")
except NameError:
    pass
else:
    env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", make_uf2)
