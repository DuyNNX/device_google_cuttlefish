//! Implementation code derived from third-party source code.

/// Third_party code copied from upstream Rust.
#[cfg(any(target_os = "linux", target_os = "android"))]
pub mod linux {
    //! Implementation of the `std::time::Instant` API for Linux that uses
    //! `clock_gettime(CLOCK_BOOTTIME)` rather than `clock_gettime(CLOCK_MONOTONIC)`, so that time
    //! in suspend is included.  See https://github.com/rust-lang/rust/issues/87906

    use core::hash::{Hash, Hasher};
    use std::{cmp::Ordering, time::Duration};

    const NSEC_PER_SEC: u64 = 1_000_000_000;

    #[derive(Copy, Clone, PartialEq, Eq, PartialOrd, Ord, Hash)]
    pub struct Instant {
        t: Timespec,
    }

    impl Instant {
        pub fn now() -> Self {
            Instant { t: now(libc::CLOCK_BOOTTIME) }
        }
        pub fn elapsed(&self) -> Duration {
            let now = Self::now();
            now.checked_sub_instant(self).expect("supplied instant is later than self")
        }
        fn checked_sub_instant(&self, other: &Instant) -> Option<Duration> {
            self.t.sub_timespec(&other.t).ok()
        }
    }

    #[derive(Copy, Clone)]
    struct Timespec {
        t: libc::timespec,
    }

    impl Timespec {
        fn sub_timespec(&self, other: &Timespec) -> Result<Duration, Duration> {
            if self >= other {
                // NOTE(eddyb) two aspects of this `if`-`else` are required for LLVM
                // to optimize it into a branchless form (see also #75545):
                //
                // 1. `self.t.tv_sec - other.t.tv_sec` shows up as a common expression
                //    in both branches, i.e. the `else` must have its `- 1`
                //    subtraction after the common one, not interleaved with it
                //    (it used to be `self.t.tv_sec - 1 - other.t.tv_sec`)
                //
                // 2. the `Duration::new` call (or any other additional complexity)
                //    is outside of the `if`-`else`, not duplicated in both branches
                //
                // Ideally this code could be rearranged such that it more
                // directly expresses the lower-cost behavior we want from it.
                let (secs, nsec) = if self.t.tv_nsec >= other.t.tv_nsec {
                    (
                        (self.t.tv_sec - other.t.tv_sec) as u64,
                        (self.t.tv_nsec - other.t.tv_nsec) as u32,
                    )
                } else {
                    (
                        (self.t.tv_sec - other.t.tv_sec - 1) as u64,
                        self.t.tv_nsec as u32 + (NSEC_PER_SEC as u32) - other.t.tv_nsec as u32,
                    )
                };

                Ok(Duration::new(secs, nsec))
            } else {
                match other.sub_timespec(self) {
                    Ok(d) => Err(d),
                    Err(d) => Ok(d),
                }
            }
        }
    }

    impl PartialEq for Timespec {
        fn eq(&self, other: &Timespec) -> bool {
            self.t.tv_sec == other.t.tv_sec && self.t.tv_nsec == other.t.tv_nsec
        }
    }

    impl Eq for Timespec {}

    impl PartialOrd for Timespec {
        fn partial_cmp(&self, other: &Timespec) -> Option<Ordering> {
            Some(self.cmp(other))
        }
    }

    impl Ord for Timespec {
        fn cmp(&self, other: &Timespec) -> Ordering {
            let me = (self.t.tv_sec, self.t.tv_nsec);
            let other = (other.t.tv_sec, other.t.tv_nsec);
            me.cmp(&other)
        }
    }

    impl Hash for Timespec {
        fn hash<H: Hasher>(&self, state: &mut H) {
            self.t.tv_sec.hash(state);
            self.t.tv_nsec.hash(state);
        }
    }

    fn now(clock: libc::c_int) -> Timespec {
        let mut t = Timespec { t: libc::timespec { tv_sec: 0, tv_nsec: 0 } };
        unsafe {
            libc::clock_gettime(clock, &mut t.t);
        }
        t
    }
}
