from nacl.signing import SigningKey
import binascii

def generate_keys():
    signing_key = SigningKey.generate()
    verify_key = signing_key.verify_key
    
    print("/* Ed25519 Public Key for Bootloader (firmware/bootloader/inc/keys.h) */")
    key_bytes = [f"0x{b:02x}" for b in verify_key.encode()]
    print(f"const uint8_t PK_BOOT_AUTH[32] = {{{', '.join(key_bytes)}}};")
    
    with open("private_key.pem", "wb") as f:
        f.write(signing_key.encode(encoder=binascii.HexEncoder))
    print("\nPrivate key saved to private_key.pem (KEEP SECURE)")

if __name__ == "__main__":
    generate_keys()