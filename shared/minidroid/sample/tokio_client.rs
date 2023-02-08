//! Test comms client, but in Rust

use binder::{StatusCode, Strong};
use binder_tokio::Tokio;
use com_android_minidroid_testservice::aidl::com::android::minidroid::testservice::ITestService::ITestServiceAsync;
use com_android_minidroid_testservice::binder;
use log::{error, info};
use rpcbinder::RpcSession;
use tokio::task::JoinSet;

fn get_service(cid: u32, port: u32) -> Result<Strong<dyn ITestServiceAsync<Tokio>>, StatusCode> {
    RpcSession::new().setup_vsock_client(cid, port)
}

async fn add_number(
    service: Strong<dyn ITestServiceAsync<Tokio>>,
    first_number: i32,
    second_number: i32,
) -> Result<i32, Box<dyn std::error::Error + Send + Sync>> {
    info!("Running {} + {}.", first_number, second_number);
    let result = service.addInteger(first_number, second_number).await?;
    info!("Got result {} + {} = {}.", first_number, second_number, result);
    Ok(result)
}

#[tokio::main]
async fn main() -> Result<(), Box<dyn std::error::Error + Send + Sync>> {
    let _ = logger::init(
        logger::Config::default()
            .with_tag_on_device("tokio_client_minidroid_rust")
            .with_min_level(log::Level::Debug),
    );
    // Redirect panic messages to logcat.
    std::panic::set_hook(Box::new(|panic_info| {
        error!("{}", panic_info);
    }));

    if std::env::args().len() != 3 {
        return Err(format!("usage: {} CID port", std::env::args().next().unwrap()).into());
    }
    let service_host_cid =
        std::env::args().nth(1).and_then(|arg| arg.parse::<u32>().ok()).expect("invalid CID");
    let service_port =
        std::env::args().nth(2).and_then(|arg| arg.parse::<u32>().ok()).expect("invalid port");

    info!(
        "Hello Rust Minidroid client! Connecting to CID {} and port {}",
        service_host_cid, service_port
    );

    info!("Spawning additions.",);
    tokio_spawn_additions(service_host_cid, service_port).await;

    info!("joining additions.",);
    tokio_join_additions(service_host_cid, service_port).await;

    Ok(())
}

/// Running spawn by default will use multithreaded scheduler.
/// one thread for each cpu core. Default is 2 for minidroid and can be increased by using
/// launch_cvd --cpus=x.
/// Every spawn we create a new service, if we used the same service the client calls will be run
/// in parallel but executed sequentially by the server.
/// https://docs.rs/tokio/1.25.0/tokio/runtime/index.html#multi-thread-scheduler
async fn tokio_spawn_additions(service_host_cid: u32, service_port: u32) {
    let mut set = JoinSet::new();
    for i in 0..10 {
        set.spawn(async move {
            add_number(
                get_service(service_host_cid, service_port).unwrap(),
                /* first_number = */ i,
                /* second_number= */ 10,
            )
            .await
            .unwrap()
        });
    }
    info!("All tasks were spawned, nothing run yet.");
    while let Some(res) = set.join_next().await {
        info!("Spawned task returned {}", res.unwrap());
    }
    info!("All spawned tasks were run.");
}

/// Running join will run concurrently on a single thread. If the thread is blocked all other tasks
/// will not be able to continue.
/// https://docs.rs/tokio/latest/tokio/macro.join.html#runtime-characteristics.
async fn tokio_join_additions(service_host_cid: u32, service_port: u32) {
    let (r1, r2) = tokio::join!(
        add_number(
            get_service(service_host_cid, service_port).unwrap(),
            /* first_number = */ 10,
            /* second_number= */ 10,
        ),
        add_number(
            get_service(service_host_cid, service_port).unwrap(),
            /* first_number = */ 100,
            /* second_number= */ 100,
        )
    );

    info!("Tokio join done got results, r1={} and r2={}.", r1.unwrap(), r2.unwrap());
}
