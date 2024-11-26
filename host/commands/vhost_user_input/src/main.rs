//! vhost-user input device

mod buf_reader;
mod vhu_input;
mod vio_input;

use log::{error, info, LevelFilter};
use std::fs;
use std::os::fd::{FromRawFd, IntoRawFd, OwnedFd};
use std::str::FromStr;
use std::sync::{Arc, Mutex};

use clap::Parser;
use vhost::vhost_user::Listener;
use vhost_user_backend::VhostUserDaemon;
use vm_memory::{GuestMemoryAtomic, GuestMemoryMmap};

use vhu_input::VhostUserInput;
use vio_input::VirtioInputConfig;

/// Vhost-user input server.
#[derive(Parser, Debug)]
#[command(about = None, long_about = None)]
struct Args {
    /// Log verbosity, one of Off, Error, Warning, Info, Debug, Trace.
    #[arg(short, long, default_value_t = String::from("Debug") )]
    verbosity: String,
    /// File descriptor for the vhost user backend unix socket.
    #[arg(short, long, default_value_t = -1)]
    socket_fd: i32,
    /// Path to a file specifying the device's config in JSON format.
    #[arg(short, long, required = true)]
    device_config: String,
}

fn init_logging(verbosity: &str) -> Result<(), String> {
    env_logger::builder()
        .format_timestamp_secs()
        .filter_level(
            LevelFilter::from_str(verbosity).map_err(|e| format!("Invalid log level: {:?}", e))?,
        )
        .init();
    Ok(())
}

fn main_inner() -> Result<(), String> {
    let args = Args::parse();
    init_logging(&args.verbosity)?;

    if args.socket_fd < 0 {
        return Err(format!("Invalid socket file descriptor: {}", args.socket_fd));
    }

    let device_config_str = fs::read_to_string(args.device_config)
        .map_err(|e| format!("Unable to read device config file: {:?}", e))?;

    let device_config = VirtioInputConfig::from_json(device_config_str.as_str())
        .map_err(|e| format!("Unable to parse config file: {:?}", e))?;

    // SAFETY: No choice but to trust the caller passed a valid fd representing a unix socket.
    let server_fd = unsafe { OwnedFd::from_raw_fd(args.socket_fd) };
    loop {
        let backend =
            Arc::new(Mutex::new(VhostUserInput::new(device_config.clone(), std::io::stdin())));
        let mut daemon = VhostUserDaemon::new(
            "vhost-user-input".to_string(),
            backend.clone(),
            GuestMemoryAtomic::new(GuestMemoryMmap::new()),
        )
        .map_err(|e| format!("Failed to create vhost user daemon: {:?}", e))?;

        VhostUserInput::<std::io::Stdin>::register_handlers(
            0i32, // stdin
            daemon
                .get_epoll_handlers()
                .first()
                .ok_or("Daemon created without epoll handler threads".to_string())?,
        )
        .map_err(|e| format!("Failed to register epoll handler: {:?}", e))?;

        let listener = {
            // vhost::vhost_user::Listener takes ownership of the underlying fd and closes it when
            // wait returns, so a dup of the original fd is passed to the constructor.
            let server_dup =
                server_fd.try_clone().map_err(|e| format!("Failed to clone socket fd: {:?}", e))?;
            // SAFETY: Safe because we just dupped this fd and don't use it anywhwere else.
            // Listener takes ownership and ensures it's properly closed when finished with it.
            unsafe { Listener::from_raw_fd(server_dup.into_raw_fd()) }
        };
        info!("Created vhost-user daemon");
        if let Err(e) = daemon.start(listener) {
            panic!("Failed to start vhost-user daemon: {:?}", e);
        }
        info!("Accepted connection in vhost-user daemon");
        if let Err(e) = daemon.wait() {
            // This will print an error even when the frontend disconnects to do a restart.
            error!("Error: {}", e);
        };
        info!("Daemon exited");
    }
}

fn main() {
    if let Err(s) = main_inner() {
        eprintln!("{}", s);
        std::process::exit(-1);
    }
}
