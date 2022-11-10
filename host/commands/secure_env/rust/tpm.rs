//! Key management interactions using the TPM.

use kmr_common::{crypto, crypto::Rng, km_err, vec_try, Error};
use kmr_crypto_boring::rng::BoringRng;
use kmr_ta::{device::DeviceHmac, device::HmacContext};

// TPM-backed implementation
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
        // TODO(b/242838132): add TPM-backed implementation
        Ok(crypto::RawKeyMaterial(b"0123456789012345".to_vec()))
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
    fn hmac(
        &self,
        _imp: &dyn crypto::Hmac,
        data: &[u8],
        context: HmacContext,
    ) -> Result<Vec<u8>, Error> {
        // Map the context to the unique ID value used in the secure_env C++ code.
        let unique_data: &'static [u8] = match context {
            // Exception: for the `NegotiationTest` case, the C++ code uses unique data derived from
            // the sharing parameters. However, nothing checks the calculated HMAC value so use an
            // arbitrary string here.
            HmacContext::NegotiationTest => b"ss_parameters",

            // See `ConfUiSignServer::MainLoop`.
            HmacContext::ProtectedConfirmation => b"confirmation_token",

            // See `TpmKeymasterEnforcement::GenerateTimestampToken`
            HmacContext::TimestampToken => b"timestamp_token",

            // See `GateKeeper::MintAuthToken`, which uses `TpmGatekeeper::GetAuthTokenKey` (which
            // includes the terminating NUL).
            HmacContext::AuthToken => b"TpmGatekeeper auth token key\0",

            // See `AndroidKeymaster::GetRootOfTrust`, which uses
            // `TpmKeymasterEnforcement::ComputeHmac`, which also uses
            // `TpmGatekeeper::GetAuthTokenKey`.
            HmacContext::RootOfTrustTransfer => b"TpmGatekeeper auth token key\0",
        };
        let mut tag = vec_try![0; 32]?;

        // Safety: all slices are valid with correct lengths.
        let rc = unsafe {
            secure_env_tpm::tpm_hmac(
                self.trm,
                unique_data.as_ptr(),
                unique_data.len() as u32,
                data.as_ptr(),
                data.len() as u32,
                tag.as_mut_ptr(),
                tag.len() as u32,
            )
        };
        if rc == 0 {
            Ok(tag)
        } else {
            Err(km_err!(UnknownError, "HMAC calculation for {:?} failed", context))
        }
    }
}
