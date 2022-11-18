//! Key management interactions using the TPM.

use kmr_common::{
    crypto,
    crypto::{NoOpHmac, Rng, SHA256_DIGEST_LEN},
    km_err, vec_try, vec_try_with_capacity, Error, FallibleAllocExt,
};
use kmr_crypto_boring::rng::BoringRng;
use kmr_ta::device::DeviceHmac;

pub const ROOT_KEK_MARKER: &[u8] = b"CF Root KEK";

// TPM-backed implementation of key retrieval/management functionality.
pub struct Keys {
    /// Opaque pointer to a `TpmResourceManager`.
    trm: *mut libc::c_void,
    unique_id_hbk: crypto::hmac::Key,
}

impl Keys {
    pub fn new(trm: *mut libc::c_void) -> Self {
        // Generate a random HBK for unique ID generation.  This changes on each boot (as there is
        // no secure storage).
        let mut rng = BoringRng::default();
        let mut key = vec_try![0; 16].expect("failed to allocate at start of day!");
        rng.fill_bytes(&mut key);

        Self { trm, unique_id_hbk: crypto::hmac::Key(key) }
    }
}

impl kmr_ta::device::RetrieveKeyMaterial for Keys {
    fn root_kek(&self, _context: &[u8]) -> Result<crypto::RawKeyMaterial, Error> {
        Ok(crypto::RawKeyMaterial(ROOT_KEK_MARKER.to_vec()))
    }

    fn kak(&self) -> Result<crypto::aes::Key, Error> {
        // Return a fake key to use (just) for shared secret negotiation.
        Ok(crypto::aes::Key::Aes256([0; 32]))
    }

    fn hmac_key_agreed(&self, _key: &crypto::hmac::Key) -> Option<Box<dyn DeviceHmac>> {
        // Ignore the calculated key and just use the TPM for HMAC operations.
        Some(Box::new(TpmHmac { trm: self.trm }))
    }

    fn unique_id_hbk(&self, _ckdf: &dyn crypto::Ckdf) -> Result<crypto::hmac::Key, Error> {
        Ok(self.unique_id_hbk.clone())
    }
}

pub struct TpmHmac {
    /// Opaque pointer to a `TpmResourceManager`.
    trm: *mut libc::c_void,
}

impl kmr_ta::device::DeviceHmac for TpmHmac {
    fn hmac(&self, _imp: &dyn crypto::Hmac, data: &[u8]) -> Result<Vec<u8>, Error> {
        let mut tag = vec_try![0; 32]?;

        // Safety: all slices are valid with correct lengths.
        let rc = unsafe {
            secure_env_tpm::tpm_hmac(
                self.trm,
                data.as_ptr(),
                data.len() as u32,
                tag.as_mut_ptr(),
                tag.len() as u32,
            )
        };
        if rc == 0 {
            Ok(tag)
        } else {
            Err(km_err!(UnknownError, "HMAC calculation failed"))
        }
    }
}

pub struct KeyDerivation {
    tpm_hmac: TpmHmac,
}

impl KeyDerivation {
    pub fn new(trm: *mut libc::c_void) -> Self {
        Self { tpm_hmac: TpmHmac { trm } }
    }
}

impl kmr_common::crypto::Hkdf for KeyDerivation {
    fn hkdf(&self, salt: &[u8], ikm: &[u8], info: &[u8], out_len: usize) -> Result<Vec<u8>, Error> {
        if ikm != ROOT_KEK_MARKER {
            // This code expects that the value from `Keys::root_kek()` above will be passed
            // unmodified to this function in its (only) use as key derivation.  If this is not the
            // case, then the assumptions below around TPM use may no longer be correct.
            return Err(km_err!(UnknownError, "unexpected root kek in key derivation"));
        }
        if !salt.is_empty() {
            // Similarly, we ignore the salt on the assumption that it is empty. If this changes,
            // then assumptions about use of this trait implementation may be wrong.
            return Err(km_err!(UnknownError, "unexpected non-empty salt in key derivation"));
        }

        // HKDF normally performs an initial extract step to create a pseudo-random key (PRK) for
        // use in the HKDF expand processing.  This implementation uses a TPM HMAC key for HKDF
        // expand processing instead, and so the HKDF extract step is skipped.

        // HKDF expand: feed the derivation info into HMAC (using the TPM key) repeatedly.
        let n = (out_len + SHA256_DIGEST_LEN - 1) / SHA256_DIGEST_LEN;
        if n > 256 {
            return Err(km_err!(UnknownError, "overflow in hkdf"));
        }
        let mut t = vec_try_with_capacity!(SHA256_DIGEST_LEN)?;
        let mut okm = vec_try_with_capacity!(n * SHA256_DIGEST_LEN)?;
        let n = n as u8;
        for idx in 0..n {
            let mut input = vec_try_with_capacity!(t.len() + info.len() + 1)?;
            input.extend_from_slice(&t);
            input.extend_from_slice(info);
            input.push(idx + 1);

            t = self.tpm_hmac.hmac(&NoOpHmac, &input)?;
            okm.try_extend_from_slice(&t)?;
        }
        okm.truncate(out_len);
        Ok(okm)
    }
}
