#include "UpdateSignature.h"

#include <Logging.h>
#include <Memory.h>
#include <wolfssl/wolfcrypt/ecc.h>

namespace {
// Uncompressed P-256 point of scripts/update_public_key.pem.
constexpr uint8_t PUBLIC_KEY[65] = {
    0x04, 0xf1, 0x6a, 0x56, 0xab, 0x98, 0x3c, 0xd2, 0x84, 0xe0, 0xeb, 0x15, 0x2e, 0x14, 0xa4, 0x20, 0x75,
    0xf0, 0x3c, 0x88, 0x45, 0x54, 0x9b, 0x03, 0xb8, 0x87, 0x1b, 0xde, 0xc9, 0x61, 0x4a, 0xb2, 0x8b, 0x96,
    0x6e, 0x35, 0x06, 0xc9, 0x16, 0xc9, 0x3f, 0xc2, 0x73, 0xb5, 0x65, 0x44, 0x89, 0xa4, 0x35, 0x07, 0x92,
    0x7e, 0x74, 0x27, 0x2d, 0x0a, 0xe1, 0x58, 0xc9, 0xf7, 0xff, 0x74, 0x99, 0xce, 0x0c,
};
}  // namespace

UpdateSignature::UpdateSignature() { ready = wc_InitSha256(&sha) == 0; }

UpdateSignature::~UpdateSignature() { wc_Sha256Free(&sha); }

bool UpdateSignature::update(const uint8_t* data, const size_t len) {
  ready = ready && wc_Sha256Update(&sha, data, static_cast<word32>(len)) == 0;
  return ready;
}

bool UpdateSignature::verify(const uint8_t* signature, const size_t signatureLen) {
  uint8_t digest[WC_SHA256_DIGEST_SIZE];
  if (!ready || wc_Sha256Final(&sha, digest) != 0) {
    LOG_ERR("OTA", "Cannot finish image hash");
    return false;
  }
  ready = false;

  // ecc_key is too large for the task stack.
  auto key = makeUniqueNoThrow<ecc_key>();
  if (!key || wc_ecc_init(key.get()) != 0) {
    LOG_ERR("OTA", "Cannot set up signature check");
    return false;
  }
  int valid = 0;
  int err = wc_ecc_import_x963_ex(PUBLIC_KEY, sizeof(PUBLIC_KEY), key.get(), ECC_SECP256R1);
  if (err == 0) {
    err = wc_ecc_verify_hash(signature, static_cast<word32>(signatureLen), digest, sizeof(digest), &valid, key.get());
  }
  wc_ecc_free(key.get());
  if (err != 0) LOG_ERR("OTA", "Signature check failed: %d", err);
  return err == 0 && valid == 1;
}
