#![no_std]
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! { loop {} }
#[link(wasm_import_module = "amni")]
extern "C" {
    fn host_draw_rect(x: i32, y: i32, w: i32, h: i32, rgba: u32);
    fn host_draw_text(x: i32, y: i32, ptr: *const u8, len: usize, rgba: u32);
}
static TITLE: &[u8] = b"WASM List (drawn in a loop)";
static ROW: &[u8] = b"item row #";
#[no_mangle]
pub extern "C" fn render(ow: i32, oh: i32) {
    unsafe {
        host_draw_rect(0, 0, ow, oh, 0x1e2836ffu32);
        host_draw_rect(0, 0, ow, 24, 0x3a6c60ffu32);
        host_draw_text(8, 5, TITLE.as_ptr(), TITLE.len(), 0xffffffffu32);
        let mut i: i32 = 0;
        while i < 7 {
            let y = 30 + i * 20;
            let bg: u32 = if i & 1 == 0 { 0x243246ffu32 } else { 0x1b2736ffu32 };
            host_draw_rect(6, y, ow - 12, 18, bg);
            host_draw_text(12, y + 3, ROW.as_ptr(), ROW.len(), 0xc8d2e0ffu32);
            i += 1;
        }
    }
}
