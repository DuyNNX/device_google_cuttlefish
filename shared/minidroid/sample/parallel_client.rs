//! Test comms client, but in Rust

use binder::{StatusCode, Strong};
use com_android_minidroid_testservice::aidl::com::android::minidroid::testservice::ITestService::ITestService;
use com_android_minidroid_testservice::binder;
use rpcbinder::RpcSession;
// use std::sync::Arc;
use tokio::task::JoinSet;

fn get_service(cid: u32, port: u32) -> Result<Strong<dyn ITestService>, StatusCode> {
    RpcSession::new().setup_vsock_client(cid, port)
}

async fn add_number(
    service: Strong<dyn ITestService>,
    first_number: i32,
    second_number: i32,
) -> Result<i32, Box<dyn std::error::Error + Send + Sync>> {
    println!("Running {} + {}", first_number, second_number);
    Ok(service.addInteger(first_number, second_number)?)
}

#[tokio::main]
async fn main() -> Result<(), Box<dyn std::error::Error + Send + Sync>> {
    if std::env::args().len() != 3 {
        return Err(format!("usage: {} CID port", std::env::args().next().unwrap()).into());
    }
    let service_host_cid =
        std::env::args().nth(1).and_then(|arg| arg.parse::<u32>().ok()).expect("invalid CID");
    let service_port =
        std::env::args().nth(2).and_then(|arg| arg.parse::<u32>().ok()).expect("invalid port");

    //let service = Arc::new(get_service(service_host_cid, service_port).unwrap());
    let mut set = JoinSet::new();

    for i in 0..10 {
        // let service = service.clone();
        set.spawn(async move {
            add_number(
                get_service(service_host_cid, service_port).unwrap(),
                /* first_number = */ i,
                /* second_number= */ 10,
            )
            .await
            .unwrap()
        });
        println!("Spawned service call {}", i);
    }

    while let Some(res) = set.join_next().await {
        let result = res.unwrap();
        println!("res = {}", result);
    }

    Ok(())
}
