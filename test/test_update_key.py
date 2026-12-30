"""The key in the firmware must match the key that the release workflow checks."""
import base64
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[1]


class UpdateKeyTest(unittest.TestCase):
    def test_firmware_key_matches_pem(self):
        pem = (ROOT / "scripts/update_public_key.pem").read_text(encoding="utf-8")
        der = base64.b64decode("".join(pem.split("-----")[2].split()))
        source = (ROOT / "src/network/UpdateSignature.cpp").read_text(encoding="utf-8")
        array = re.search(r"PUBLIC_KEY\[65\] = \{(.*?)\};", source, re.DOTALL).group(1)
        key = bytes(int(value, 16) for value in re.findall(r"0x([0-9a-fA-F]{2})", array))
        self.assertEqual(len(key), 65)
        self.assertEqual(der[-65:], key)


if __name__ == "__main__":
    unittest.main()
