#![no_std]
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! { loop {} }
#[link(wasm_import_module = "amni")]
extern "C" { fn host_log(ptr: *const u8, len: usize); }
static MSG: &[u8] = b"amni-wasm:17 hello from rust->wasm";
#[no_mangle]
pub extern "C" fn amni_main() -> i32 {
    unsafe { host_log(MSG.as_ptr(), MSG.len()); }
    1 + 16
}
