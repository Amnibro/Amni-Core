#![no_std]
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! { loop {} }
#[link(wasm_import_module = "amni")]
extern "C" {
    fn host_draw_rect(x: i32, y: i32, w: i32, h: i32, rgba: u32);
    fn host_draw_text(x: i32, y: i32, ptr: *const u8, len: usize, rgba: u32);
    fn host_fetch(url: *const u8, url_len: usize, out: *mut u8, out_max: usize) -> i32;
}
static URL: &[u8] = b"example.com";
static TITLE: &[u8] = b"Amni-WASM Browser  -  https://example.com";
static mut BUF: [u8; 8192] = [0; 8192];
#[no_mangle]
pub extern "C" fn render(ow: i32, oh: i32) {
    unsafe {
        host_draw_rect(0, 0, ow, oh, 0x0e1622ffu32);
        host_draw_rect(0, 0, ow, 26, 0x2a4a90ffu32);
        host_draw_text(8, 6, TITLE.as_ptr(), TITLE.len(), 0xffffffffu32);
        let buf = core::ptr::addr_of_mut!(BUF) as *mut u8;
        let n = host_fetch(URL.as_ptr(), URL.len(), buf, 8192) as usize;
        let bc = buf as *const u8;
        let mut y: i32 = 34;
        let mut start: usize = 0;
        let mut i: usize = 0;
        while i < n {
            if *bc.add(i) == 10 {
                if i > start { host_draw_text(10, y, bc.add(start), i - start, 0xd2dce8ffu32); }
                y += 13;
                start = i + 1;
                if y > oh - 13 { break; }
            }
            i += 1;
        }
        if start < n && y <= oh - 13 { host_draw_text(10, y, bc.add(start), n - start, 0xd2dce8ffu32); }
    }
}
