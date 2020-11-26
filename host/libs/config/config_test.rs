//! test for accessing the config

use cuttlefish_host_config::CuttlefishConfigFfiGet;

fn main() {
    let config_ptr = CuttlefishConfigFfiGet();
    if let Some(config) = config_ptr.as_ref() {
        let vm_manager = config.vm_manager_ptr();
        println!(
            "Configured for vm_manager={}, cpus={}",
            vm_manager.as_ref().unwrap(),
            config.cpus()
        );
    } else {
        println!("Could not find the config");
    }
}
