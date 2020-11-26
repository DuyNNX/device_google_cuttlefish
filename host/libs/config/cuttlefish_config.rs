#[cxx::bridge(namespace = "cuttlefish")]
pub mod ffi {
    extern "C++" {
        include!("cuttlefish_config.h");

        type CuttlefishConfig;

        pub fn CuttlefishConfigFfiGet() -> UniquePtr<CuttlefishConfig>;

        pub fn cpus(self: &CuttlefishConfig) -> i32;
        pub fn vm_manager_ptr(self: &CuttlefishConfig) -> UniquePtr<CxxString>;
    }
}
