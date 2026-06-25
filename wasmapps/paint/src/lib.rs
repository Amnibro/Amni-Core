#![no_std]
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! { loop {} }
#[link(wasm_import_module = "amni")]
extern "C" {
    fn host_draw_rect(x: i32, y: i32, w: i32, h: i32, rgba: u32);
    fn host_draw_text(x: i32, y: i32, ptr: *const u8, len: usize, rgba: u32);
}
static TITLE: &[u8] = b"Amni-WASM";
static BODY: &[u8] = b"first frame: rust -> wasm -> gfx";
static BTN: &[u8] = b"Click";
#[no_mangle]
pub extern "C" fn render(ow: i32, oh: i32) {
    unsafe {
        host_draw_rect(0, 0, ow, oh, 0x1e2836ffu32);
        host_draw_rect(0, 0, ow, 26, 0x3a6c60ffu32);
        host_draw_text(10, 7, TITLE.as_ptr(), TITLE.len(), 0xffffffffu32);
        host_draw_text(14, 42, BODY.as_ptr(), BODY.len(), 0xc8d2e0ffu32);
        host_draw_rect(14, 70, 110, 24, 0x38785fffu32);
        host_draw_text(34, 76, BTN.as_ptr(), BTN.len(), 0xffffffffu32);
    }
}
