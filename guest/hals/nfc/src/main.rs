//! Implementation of the INfc service.

use android_hardware_nfc::aidl::android::hardware::nfc::INfc::{self, INfc as _};
use android_hardware_nfc::binder;

mod nfc;

fn main() -> anyhow::Result<()> {
    logger::init(
        logger::Config::default()
            .with_min_level(log::Level::Debug)
            .with_tag_on_device("android.hardware.nfc"),
    );

    std::panic::set_hook(Box::new(|panic_info| {
        log::error!("{}", panic_info);
    }));

    let dev_name = std::env::args().nth(1).expect("No serial configured for the Nfc HAL");
    log::info!("Nfc HAL starting up with device {}", dev_name);

    binder::add_service(
        &format!("{}/default", INfc::BpNfc::get_descriptor()),
        INfc::BnNfc::new_async_binder(
            nfc::Nfc::with_serial(dev_name),
            binder_tokio::TokioRuntime(tokio::runtime::Runtime::new()?),
            binder::BinderFeatures::default(),
        )
        .as_binder(),
    )?;

    binder::ProcessState::join_thread_pool();
    Ok(())
}
