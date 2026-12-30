#pragma once

#include <wolfssl/wolfcrypt/settings.h>
#include <wolfssl/wolfcrypt/sha256.h>

#include <cstddef>
#include <cstdint>

// Checks a firmware version and its downloaded image against an ECDSA P-256 signature.
// The matching private key exists only as a secret of the release workflow.
class UpdateSignature {
 public:
  static constexpr size_t MAX_SIGNATURE_BYTES = 80;

  UpdateSignature();
  ~UpdateSignature();
  UpdateSignature(const UpdateSignature&) = delete;
  UpdateSignature& operator=(const UpdateSignature&) = delete;

  bool update(const uint8_t* data, size_t len);
  // Finishes the hash; call once. `signature` is DER encoded.
  bool verify(const uint8_t* signature, size_t signatureLen);

 private:
  wc_Sha256 sha{};
  bool ready = false;
};
