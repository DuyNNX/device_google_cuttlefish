//
// Copyright (C) 2022 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

//! Emulated implementation of device traits for `IRemotelyProvisionedComponent`.

use core::cell::RefCell;
use kmr_common::crypto::{ec, ec::CoseKeyPurpose, Ec, KeyMaterial, OpaqueOr};
use kmr_common::{crypto, rpc_err, vec_try, Error};
use kmr_crypto_boring::{ec::BoringEc, hmac::BoringHmac, rng::BoringRng};
use kmr_ta::device::{CsrSigningAlgorithm, DiceInfo, PubDiceArtifacts, RetrieveRpcArtifacts};
use kmr_wire::coset::{iana, CoseSign1Builder, HeaderBuilder};
use kmr_wire::keymint::Digest;
use kmr_wire::{cbor::value::Value, coset::AsCborValue, rpc, CborError};

/// Trait to encapsulate deterministic derivation of secret data.
pub trait DeriveBytes {
    /// Derive `output_len` bytes of data from `context`, deterministically.
    fn derive_bytes(&self, context: &[u8], output_len: usize) -> Result<Vec<u8>, Error>;
}

/// Common emulated implementation of RPC artifact retrieval.
pub struct Artifacts<T: DeriveBytes> {
    derive: T,
    dice_info: RefCell<Option<DiceInfo>>,
    bcc_signing_key: RefCell<Option<OpaqueOr<ec::Key>>>,
}

impl<T: DeriveBytes> RetrieveRpcArtifacts for Artifacts<T> {
    fn derive_bytes_from_hbk(
        &self,
        _hkdf: &dyn crypto::Hkdf,
        context: &[u8],
        output_len: usize,
    ) -> Result<Vec<u8>, Error> {
        self.derive.derive_bytes(context, output_len)
    }

    fn get_dice_info<'a>(&self, test_mode: rpc::TestMode) -> Result<DiceInfo, Error> {
        if test_mode == rpc::TestMode(false) {
            // In production mode, generate DICE information once and cache it.
            if self.dice_info.borrow().is_none() {
                let mut dice_info = self.generate_dice_info(rpc::TestMode(false))?;
                // Store the signing key separately, as it will not be passed back to us for prod
                // mode requests.
                *self.bcc_signing_key.borrow_mut() = dice_info.cdi_priv_key.take();
                *self.dice_info.borrow_mut() = Some(dice_info);
            }

            Ok(self
                .dice_info
                .borrow()
                .as_ref()
                .ok_or_else(|| rpc_err!(Failed, "DICE artifacts are not initialized."))?
                .clone())
        } else {
            // In test mode, need to generate fresh DICE info per call.
            self.generate_dice_info(rpc::TestMode(true))
        }
    }

    fn sign_data<'a>(
        &self,
        ec: &dyn crypto::Ec,
        data: &[u8],
        cdi_priv_key: Option<&OpaqueOr<ec::Key>>,
    ) -> Result<Vec<u8>, Error> {
        let mut op = match self.signing_algorithm()? {
            CsrSigningAlgorithm::ES256 => {
                ec.begin_sign(self.bcc_signing_key(cdi_priv_key)?, Digest::Sha256)?
            }
            CsrSigningAlgorithm::EdDSA => {
                ec.begin_sign(self.bcc_signing_key(cdi_priv_key)?, Digest::None)?
            }
        };
        op.update(data)?;
        op.finish()
    }
}

impl<T: DeriveBytes> Artifacts<T> {
    /// Constructor.
    pub fn new(derive: T) -> Self {
        Self { derive, dice_info: RefCell::new(None), bcc_signing_key: RefCell::new(None) }
    }

    /// Indicate the signing algorithm to use.  Fails if called before DICE info has been populated.
    fn signing_algorithm(&self) -> Result<CsrSigningAlgorithm, Error> {
        Ok(self
            .dice_info
            .borrow()
            .as_ref()
            .ok_or_else(|| rpc_err!(Failed, "DICE artifacts are not initialized."))?
            .signing_algorithm)
    }

    /// Retrieve the private key to use for this BCC.
    fn bcc_signing_key(
        &self,
        cdi_priv_key: Option<&OpaqueOr<ec::Key>>,
    ) -> Result<OpaqueOr<ec::Key>, Error> {
        match cdi_priv_key {
            Some(key) => Ok(key.clone()),
            None => self
                .bcc_signing_key
                .borrow()
                .as_ref()
                .ok_or_else(|| rpc_err!(Failed, "no prod signing key available!"))
                .cloned(),
        }
    }

    /// Generate DICE information.
    fn generate_dice_info(&self, test_mode: rpc::TestMode) -> Result<DiceInfo, Error> {
        let ec = BoringEc::default();

        let (pub_cose_key, private_key) = if test_mode == rpc::TestMode(false) {
            // Generate persistent DICE info in a reproduceable manner.
            let secret = self.derive_bytes_from_hbk(&BoringHmac, b"Device Key Seed", 32)?;
            match ec::import_raw_ed25519_key(&secret)? {
                KeyMaterial::Ec(curve, curve_type, key) => (
                    key.public_cose_key(
                        &ec,
                        curve,
                        curve_type,
                        CoseKeyPurpose::Sign,
                        None, /* no key ID */
                        rpc::TestMode(false),
                    )?,
                    key,
                ),
                _ => {
                    return Err(rpc_err!(
                        Failed,
                        "expected the Ec variant of KeyMaterial for the cdi leaf key."
                    ))
                }
            }
        } else {
            // Generate ephemeral DICE info in test mode.
            match ec.generate_ed25519_key(&mut BoringRng::default(), &[])? {
                KeyMaterial::Ec(curve, curve_type, key) => (
                    key.public_cose_key(
                        &ec,
                        curve,
                        curve_type,
                        CoseKeyPurpose::Sign,
                        None, /* no key ID */
                        rpc::TestMode(false),
                    )?,
                    key,
                ),
                _ => {
                    return Err(rpc_err!(
                        Failed,
                        "expected the Ec variant of KeyMaterial for the cdi leaf key."
                    ))
                }
            }
        };

        let cose_key_cbor = pub_cose_key.to_cbor_value().map_err(CborError::from)?;
        let cose_key_cbor_data = kmr_ta::rkp::serialize_cbor(&cose_key_cbor)?;

        // Construct `DiceChainEntryPayload`
        let dice_chain_entry_payload = Value::Map(vec_try![
            // Issuer
            (Value::Integer(1.into()), Value::Text(String::from("Issuer"))),
            // Subject
            (Value::Integer(2.into()), Value::Text(String::from("Subject"))),
            // Subject public key
            (Value::Integer((-4670552).into()), Value::Bytes(cose_key_cbor_data)),
            // Key Usage field contains a CBOR byte string of the bits which correspond
            // to `keyCertSign` as per RFC 5280 Section 4.2.1.3 (in little-endian byte order)
            (Value::Integer((-4670553).into()), Value::Bytes(vec_try![0x20]?)),
        ]?);
        let dice_chain_entry_payload_data = kmr_ta::rkp::serialize_cbor(&dice_chain_entry_payload)?;

        // Construct `DiceChainEntry`
        let protected = HeaderBuilder::new().algorithm(iana::Algorithm::EdDSA).build();
        let dice_chain_entry = CoseSign1Builder::new()
            .protected(protected)
            .payload(dice_chain_entry_payload_data)
            .try_create_signature(&[], |input| {
                let mut op = ec.begin_sign(private_key.clone(), Digest::None)?;
                op.update(input)?;
                op.finish()
            })?
            .build();
        let dice_chain_entry_cbor = dice_chain_entry.to_cbor_value().map_err(CborError::from)?;

        // Construct `DiceCertChain`
        let dice_cert_chain = Value::Array(vec_try![cose_key_cbor, dice_chain_entry_cbor]?);
        let dice_cert_chain_data = kmr_ta::rkp::serialize_cbor(&dice_cert_chain)?;

        // Construct `UdsCerts` as an empty CBOR map
        let uds_certs_data = kmr_ta::rkp::serialize_cbor(&Value::Map(Vec::new()))?;

        let pub_dice_artifacts =
            PubDiceArtifacts { dice_cert_chain: dice_cert_chain_data, uds_certs: uds_certs_data };

        Ok(DiceInfo {
            pub_dice_artifacts,
            signing_algorithm: CsrSigningAlgorithm::EdDSA,
            cdi_priv_key: Some(private_key),
        })
    }
}
