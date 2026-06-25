#![no_std]
#[panic_handler]
fn panic(_: &core::panic::PanicInfo) -> ! { loop {} }
#[link(wasm_import_module = "amni")]
extern "C" {
    fn host_draw_rect(x: i32, y: i32, w: i32, h: i32, rgba: u32);
    fn host_draw_text(x: i32, y: i32, ptr: *const u8, len: usize, rgba: u32);
    fn host_text_sz(x: i32, y: i32, ptr: *const u8, len: usize, rgba: u32, sz: i32);
    fn host_measure(ptr: *const u8, len: usize, sz: i32) -> i32;
    fn host_fetch(url: *const u8, url_len: usize, out: *mut u8, out_max: usize) -> i32;
}
static URL: &[u8] = b"example.com";
static BRAND: &[u8] = b"CoreExplore";
static URLBAR: &[u8] = b"https://example.com";
static mut BUF: [u8; 8192] = [0; 8192];
unsafe fn has_http(bc: *const u8, s: usize, e: usize) -> bool {
    let mut i = s;
    while i + 4 <= e {
        if *bc.add(i)==104 && *bc.add(i+1)==116 && *bc.add(i+2)==116 && *bc.add(i+3)==112 { return true; }
        i += 1;
    }
    false
}
#[no_mangle]
pub extern "C" fn render(ow: i32, oh: i32) {
    unsafe {
        host_draw_rect(0, 0, ow, oh, 0xf4f6f9ffu32);
        host_draw_rect(0, 0, ow, 30, 0x2b2f3affu32);
        host_text_sz(10, 7, BRAND.as_ptr(), BRAND.len(), 0x6db0ffffu32, 2);
        host_draw_rect(122, 6, ow - 132, 18, 0x3a4050ffu32);
        host_draw_text(130, 9, URLBAR.as_ptr(), URLBAR.len(), 0xd0d8e4ffu32);
        let buf = core::ptr::addr_of_mut!(BUF) as *mut u8;
        let n = host_fetch(URL.as_ptr(), URL.len(), buf, 8192) as usize;
        let bc = buf as *const u8;
        let lm = 18i32;
        let maxw = ow - 2 * lm;
        let mut y = 44i32;
        let mut first = true;
        let mut ls = 0usize;
        let mut i = 0usize;
        while i <= n {
            if i == n || *bc.add(i) == 10 {
                let mut s = ls;
                let mut e = i;
                while s < e && *bc.add(s) == 32 { s += 1; }
                while e > s && *bc.add(e - 1) == 32 { e -= 1; }
                if e > s {
                    if first {
                        host_text_sz(lm, y, bc.add(s), e - s, 0x101820ffu32, 2);
                        y += 24;
                        first = false;
                    } else {
                        let col = if has_http(bc, s, e) { 0x1a66ccffu32 } else { 0x202830ffu32 };
                        let mut ws = s;
                        let mut lastsp = s;
                        let mut j = s;
                        while j <= e {
                            if j == e || *bc.add(j) == 32 {
                                if host_measure(bc.add(ws), j - ws, 1) > maxw && lastsp > ws {
                                    host_draw_text(lm, y, bc.add(ws), lastsp - ws, col);
                                    y += 14;
                                    ws = lastsp + 1;
                                }
                                lastsp = j;
                            }
                            j += 1;
                        }
                        if ws < e {
                            host_draw_text(lm, y, bc.add(ws), e - ws, col);
                            y += 14;
                        }
                    }
                    y += 5;
                }
                if y > oh - 14 { break; }
                ls = i + 1;
            }
            i += 1;
        }
    }
}
