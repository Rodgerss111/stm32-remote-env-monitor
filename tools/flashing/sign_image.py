import hashlib
import struct
import sys
import binascii
from nacl.signing import SigningKey

IMG_MAGIC = b'IMG!'
HEADER_SIZE = 512

def sign_image(input_bin, version, rollback_cnt, priv_key_path):
    with open(input_bin, 'rb') as f:
        payload = f.read()

    # 1. 8-byte Alignment Padding (PRD/Internal Flash Requirement)
    padding_len = (8 - (len(payload) % 8)) % 8
    payload += b'\xFF' * padding_len
    image_size = len(payload)

    # 2. Payload Hash
    sha256 = hashlib.sha256(payload).digest()

    # 3. Construct Header (Fields to be authenticated)
    # Magic(4), HdrVer(4), ImgSize(4), ImgVer(4), AntiRollback(4), Hash(32) = 52 bytes
    header_base = struct.pack('<4sIIII32s', 
        IMG_MAGIC, 1, image_size, version, rollback_cnt, sha256
    )

    # 4. Sign HeaderBase + PayloadHash (Ensures header fields are immutable)
    with open(priv_key_path, 'rb') as f:
        key_hex = f.read()
        signing_key = SigningKey(key_hex, encoder=binascii.HexEncoder)
    
    signature = signing_key.sign(header_base).signature # 64 bytes

    # 5. Assemble Final 512-byte Header
    full_header = (header_base + signature).ljust(HEADER_SIZE, b'\x00')

    output_name = f"firmware_v{version}_signed.bin"
    with open(output_name, 'wb') as f:
        f.write(full_header)
        f.write(payload)
    
    print(f"Signed {output_name} | Size: {len(full_header)+len(payload)} | Aligned: Yes")

if __name__ == "__main__":
    if len(sys.argv) < 5:
        print("Usage: python sign_image.py <bin> <version> <rollback> <priv_key>")
    else:
        sign_image(sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4])