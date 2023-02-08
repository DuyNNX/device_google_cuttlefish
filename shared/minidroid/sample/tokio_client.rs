//! Test comms client, but in Rust

use binder::{StatusCode, Strong};
use binder_tokio::Tokio;
use com_android_minidroid_testservice::aidl::com::android::minidroid::testservice::ITestService::ITestService;
use com_android_minidroid_testservice::aidl::com::android::minidroid::testservice::ITestService::ITestServiceAsync;
use com_android_minidroid_testservice::binder;
use log::{error, info};
use rpcbinder::RpcSession;
use tokio::runtime::Builder;
use tokio::task::JoinSet;

fn get_service_async(
    cid: u32,
    port: u32,
) -> Result<Strong<dyn ITestServiceAsync<Tokio>>, StatusCode> {
    RpcSession::new().setup_vsock_client(cid, port)
}

fn get_service(cid: u32, port: u32) -> Result<Strong<dyn ITestService>, StatusCode> {
    RpcSession::new().setup_vsock_client(cid, port)
}

async fn add_number(
    service: Strong<dyn ITestService>,
    first_number: i32,
    second_number: i32,
) -> Result<i32, Box<dyn std::error::Error + Send + Sync>> {
    info!("Running {} + {}.", first_number, second_number);
    let result = service.addInteger(first_number, second_number)?;
    info!("Got result {} + {} = {}.", first_number, second_number, result);
    Ok(result)
}

async fn add_number_async(
    async_service: Strong<dyn ITestServiceAsync<Tokio>>,
    first_number: i32,
    second_number: i32,
) -> Result<i32, Box<dyn std::error::Error + Send + Sync>> {
    info!("Running {} + {}.", first_number, second_number);
    let result = async_service.addInteger(first_number, second_number).await?;
    info!("Got result {} + {} = {}.", first_number, second_number, result);
    Ok(result)
}

fn main() -> Result<(), Box<dyn std::error::Error + Send + Sync>> {
    let _ = logger::init(
        logger::Config::default()
            .with_tag_on_device("client_minidroid_rust_tokio")
            .with_min_level(log::Level::Debug),
    );
    // Redirect panic messages to logcat.
    std::panic::set_hook(Box::new(|panic_info| {
        error!("{}", panic_info);
    }));

    if std::env::args().len() != 4 {
        return Err(format!(
            "usage: {} CID port multithreading_enabled",
            std::env::args().next().unwrap()
        )
        .into());
    }
    let service_host_cid =
        std::env::args().nth(1).and_then(|arg| arg.parse::<u32>().ok()).expect("invalid CID");
    let service_port =
        std::env::args().nth(2).and_then(|arg| arg.parse::<u32>().ok()).expect("invalid port");
    let multithreading_enabled =
        std::env::args().nth(3).and_then(|arg| arg.parse::<bool>().ok()).unwrap_or_default();

    info!(
        "Hello Rust Minidroid client! Connecting to CID {} and port {} using multithreading_enabled={:?}.",
        service_host_cid, service_port, multithreading_enabled
    );

    run_service_with_tokio(service_host_cid, service_port, multithreading_enabled);
    Ok(())
}

fn run_service_with_tokio(service_host_cid: u32, service_port: u32, multithreading_enabled: bool) {
    // Can be replaced with macro #[tokio::main], if the thread strategy is decided at compile-time.
    let runtime = if multithreading_enabled {
        Builder::new_multi_thread().build().unwrap()
    } else {
        Builder::new_current_thread().build().unwrap()
    };

    runtime.block_on(async {
        info!("Spawning additions with async AIDL interface.");
        tokio_spawn_additions_async(service_host_cid, service_port).await;

        info!("____________________________________________");
        info!("Spawning additions with sync AIDL interface.");
        tokio_spawn_additions(service_host_cid, service_port).await;
    });
}

/// Tokio can spawn all tasks at the same time since the service call is not blocking.
/// It will use threads provided by tokio to execute the tasks in parallel.
/// https://docs.rs/tokio/1.25.0/tokio/runtime/index.html#multi-thread-scheduler
/// Tasks do not have to finish at the same order they started since this will depend on when
/// the server will respond with an answer for each task.
async fn tokio_spawn_additions_async(service_host_cid: u32, service_port: u32) {
    let mut set = JoinSet::new();
    for i in 0..10 {
        set.spawn(async move {
            info!("Spawning {}", i);
            add_number_async(
                /* service = */
                get_service_async(service_host_cid, service_port).unwrap(),
                /* first_number = */ i,
                /* second_number= */ 10,
            )
            .await
            .unwrap()
        });
    }

    while let Some(res) = set.join_next().await {
        info!("Spawned task returned {}", res.unwrap());
    }
    info!("All spawned tasks were run.");
}

/// Tokio will spawn a number of tasks equal to the number of threads since the service call is blocking.
/// When a task finishes in a particular thread another task will be spawned.
/// Using a single thread, this would execute sequentially.
async fn tokio_spawn_additions(service_host_cid: u32, service_port: u32) {
    let mut set = JoinSet::new();
    for i in 0..10 {
        set.spawn(async move {
            info!("Spawning {}", i);
            add_number(
                /* sync_service = */
                get_service(service_host_cid, service_port).unwrap(),
                /* first_number = */ i,
                /* second_number= */ 10,
            )
            .await
            .unwrap()
        });
    }

    while let Some(res) = set.join_next().await {
        info!("Spawned task returned {}", res.unwrap());
    }
    info!("All spawned tasks were run.");
}
