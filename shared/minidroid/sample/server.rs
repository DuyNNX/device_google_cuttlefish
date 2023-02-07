//! Test comms server, but in Rust

// We are implementing generated AIDL trait
#![allow(non_snake_case)]

use com_android_minidroid_testservice::aidl::com::android::minidroid::testservice::ITestService::BnTestService;
use com_android_minidroid_testservice::aidl::com::android::minidroid::testservice::ITestService::ITestService;
use com_android_minidroid_testservice::aidl::com::android::minidroid::testservice::ITestService::SERVICE_PORT;
use com_android_minidroid_testservice::binder;
use log::info;
use rpcbinder::RpcServer;
use std::error::Error;
use std::{thread, time};

/// ITestService implementation.
pub struct TestService;

impl binder::Interface for TestService {}

impl ITestService for TestService {
    fn sayHello(
        &self,
    ) -> std::result::Result<(), com_android_minidroid_testservice::binder::Status> {
        info!("Hello World!");
        Ok(())
    }
    fn printText(
        &self,
        text: &str,
    ) -> std::result::Result<(), com_android_minidroid_testservice::binder::Status> {
        info!("{text}");
        Ok(())
    }

    fn addInteger(
        &self,
        a: i32,
        b: i32,
    ) -> std::result::Result<i32, com_android_minidroid_testservice::binder::Status> {
        random_sleep();
        info!("Adding {a} + {b}");
        let c = a + b;
        Ok(c)
    }
}

/// Sleeps for a random number of seconds.
///
/// Used to emulate a long-running task to make a difference between different concurrent/parallel
/// execution approaches on the client more visible during manual testing.
fn random_sleep() {
    if let Some(flag) = std::env::args().nth(1) {
        if flag == "-s" {
            let duration = time::Duration::from_secs(rand::random::<u64>() % 5);
            thread::sleep(duration);
        }
    }
}

fn start_test_service() -> Result<(), Box<dyn Error>> {
    let test_service = TestService;
    let test_service_binder =
        BnTestService::new_binder(test_service, binder::BinderFeatures::default()).as_binder();

    let server = RpcServer::new_vsock(
        test_service_binder,
        libc::VMADDR_CID_ANY,
        u32::try_from(SERVICE_PORT).unwrap(),
    )?;
    info!("Calling join on server!");
    server.join();
    Ok(())
}

fn main() -> Result<(), Box<dyn Error>> {
    let _ = logger::init(
        logger::Config::default()
            .with_tag_on_device("service_minidroid_rust")
            .with_min_level(log::Level::Debug),
    );

    info!("Hello Minidroid server!");
    start_test_service()?;
    Ok(())
}
