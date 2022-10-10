//! Monotonic clock implementation.

use core::convert::TryInto;
use kmr_common::crypto;

#[cfg(any(target_os = "linux", target_os = "android"))]
type Instant = crate::third_party::linux::Instant;

/// Monotonic clock.
pub struct StdClock(Instant);

impl StdClock {
    pub fn new() -> Self {
        Self(Instant::now())
    }
}

impl Default for StdClock {
    fn default() -> Self {
        Self::new()
    }
}

impl crypto::MonotonicClock for StdClock {
    fn now(&self) -> crypto::MillisecondsSinceEpoch {
        let millis: i64 =
            self.0.elapsed().as_millis().try_into().expect("failed to fit timestamp in i64");
        crypto::MillisecondsSinceEpoch(millis)
    }
}
