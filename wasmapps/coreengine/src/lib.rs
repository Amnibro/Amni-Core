mod engine;
mod net;
mod storage;
use engine::dom::AmniDom;
use engine::style::{StyleSheet, ComputedStyle, Color, Display, Dimension, DimUnit};
use engine::layout::{LayoutEngine, LayoutRect, TextInfo};
use engine::paint::{RenderTree, DisplayList, PaintCommand, build_display_list};
use engine::image_decode::ImageCache;
use markup5ever_rcdom::{Handle, NodeData};
use std::collections::HashMap;
#[link(wasm_import_module = "amni")]
extern "C" {
    fn host_fill_rect(x: i32, y: i32, w: i32, h: i32, rgba: u32);
    fn host_text(x: i32, y: i32, ptr: *const u8, len: usize, size: i32, rgba: u32);
    fn host_image(x: i32, y: i32, w: i32, h: i32, ptr: *const u8, len: usize, iw: i32, ih: i32);
    fn host_link(x: i32, y: i32, w: i32, h: i32, ptr: *const u8, len: usize);
    fn host_fetch(url_ptr: *const u8, url_len: usize, out_ptr: *mut u8, out_cap: usize) -> i32;
}
fn pack(c: [u8; 4]) -> u32 {
    ((c[0] as u32) << 24) | ((c[1] as u32) << 16) | ((c[2] as u32) << 8) | (c[3] as u32)
}
fn selector_matches(selectors: &[String], tag: &str, id: &str, classes: &[&str]) -> bool {
    selectors.iter().any(|sel| {
        let sel = sel.trim();
        (sel == tag || sel == "*")
            || (sel.starts_with('#') && &sel[1..] == id)
            || (sel.starts_with('.') && classes.contains(&&sel[1..]))
            || (sel.contains('.') && {
                let p: Vec<&str> = sel.splitn(2, '.').collect();
                p.len() == 2 && (p[0].is_empty() || p[0] == tag) && classes.contains(&p[1])
            })
    })
}
fn tag_font_defaults(tag: &str, cs: &mut ComputedStyle) {
    match tag {
        "h1" => { cs.font_size = 32.0; cs.font_weight = 700; }
        "h2" => { cs.font_size = 24.0; cs.font_weight = 700; }
        "h3" => { cs.font_size = 20.0; cs.font_weight = 700; }
        "h4" => { cs.font_size = 16.0; cs.font_weight = 700; }
        "h5" => { cs.font_size = 14.0; cs.font_weight = 700; }
        "h6" => { cs.font_size = 12.0; cs.font_weight = 700; }
        "strong" | "b" => { cs.font_weight = 700; }
        _ => {}
    }
}
fn build_tree(handle: &Handle, sheets: &[StyleSheet], engine: &mut LayoutEngine, counter: &mut usize, parent_cs: Option<&ComputedStyle>, links: &mut Vec<(usize, String)>, parents: &mut HashMap<usize, usize>, images: &mut ImageCache) {
    let my_id = *counter;
    *counter += 1;
    let mut cs = ComputedStyle::default();
    cs.font_size = parent_cs.map(|p| p.font_size).unwrap_or(16.0);
    cs.line_height = parent_cs.map(|p| p.line_height).unwrap_or(1.2);
    cs.color = parent_cs.map(|p| p.color.clone()).unwrap_or(Color { r: 0, g: 0, b: 0, a: 1.0 });
    cs.opacity = 1.0;
    cs.flex_shrink = 1.0;
    let mut leaf_text = String::new();
    if let NodeData::Element { name, attrs, .. } = &handle.data {
        let tag = name.local.to_string();
        if matches!(tag.as_str(), "head" | "style" | "script" | "meta" | "link" | "title" | "noscript" | "template" | "base") {
            cs.display = Display::None;
        }
        let attrs_map: HashMap<String, String> = attrs.borrow().iter()
            .map(|a| (a.name.local.to_string(), a.value.to_string())).collect();
        let id_attr = attrs_map.get("id").cloned().unwrap_or_default();
        let class_attr = attrs_map.get("class").cloned().unwrap_or_default();
        let classes: Vec<&str> = class_attr.split_whitespace().collect();
        if tag == "a" { if let Some(h) = attrs_map.get("href") { if !h.is_empty() { links.push((my_id, h.clone())); } } }
        for sheet in sheets {
            for rule in &sheet.rules {
                if selector_matches(&rule.selectors, &tag, &id_attr, &classes) {
                    cs.apply_declarations(&rule.declarations);
                }
            }
        }
        if let Some(style_attr) = attrs_map.get("style") {
            let inline = StyleSheet::parse(&format!("_inline {{ {} }}", style_attr));
            for rule in &inline.rules { cs.apply_declarations(&rule.declarations); }
        }
        tag_font_defaults(&tag, &mut cs);
        if tag == "img" { if let Some(src) = attrs_map.get("src") { if !src.is_empty() { if !images.contains(src) { let mut buf = vec![0u8; 262144]; let n = unsafe { host_fetch(src.as_ptr(), src.len(), buf.as_mut_ptr(), buf.len()) }; if n > 0 { let _ = images.decode_and_resize(src, &buf[..n as usize], 320); } } if let Some(im) = images.get(src) { let (iw, ih) = (im.width as f32, im.height as f32); if matches!(cs.width.unit, DimUnit::Auto) { cs.width = Dimension { value: iw, unit: DimUnit::Px }; } if matches!(cs.height.unit, DimUnit::Auto) { cs.height = Dimension { value: ih, unit: DimUnit::Px }; } } } } }
    } else if let NodeData::Text { contents } = &handle.data {
        leaf_text = contents.borrow().trim().to_string();
    }
    let mut child_ids = Vec::new();
    for child in handle.children.borrow().iter() {
        let child_id = *counter;
        parents.insert(child_id, my_id);
        build_tree(child, sheets, engine, counter, Some(&cs), links, parents, images);
        child_ids.push(child_id);
    }
    if child_ids.is_empty() {
        if !leaf_text.is_empty() {
            engine.add_leaf_with_text(my_id, &cs, TextInfo { text: leaf_text, font_size: cs.font_size, line_height: cs.line_height });
        } else {
            engine.add_leaf(my_id, &cs);
        }
    } else {
        engine.add_node(my_id, &cs, &child_ids);
    }
}
fn build(html: &str, css_sources: &[&str], vw: f32, vh: f32) -> DisplayList {
    let dom = AmniDom::parse(html);
    let mut sheets = Vec::new();
    for src in css_sources { sheets.push(StyleSheet::parse(src)); }
    let mut engine = LayoutEngine::new();
    let mut counter = 0usize;
    let mut links: Vec<(usize, String)> = Vec::new();
    let mut parents: HashMap<usize, usize> = HashMap::new();
    let mut images = ImageCache::new(24);
    build_tree(&dom.dom.document, &sheets, &mut engine, &mut counter, None, &mut links, &mut parents, &mut images);
    if counter > 0 { engine.compute(0, vw, vh); }
    let ids: Vec<usize> = (0..counter).collect();
    engine.collect_all(&ids);
    let mut rects: HashMap<usize, LayoutRect> = HashMap::new();
    for id in 0..counter {
        if let Some(r) = engine.get_layout(id) { rects.insert(id, r.clone()); }
    }
    for (id, href) in &links { if let Some(r) = rects.get(id) { let mut ax = r.x; let mut ay = r.y; let mut cur = *id; while let Some(p) = parents.get(&cur) { if let Some(pr) = rects.get(p) { ax += pr.x; ay += pr.y; } cur = *p; } unsafe { host_link(ax as i32, ay as i32, r.w as i32, r.h as i32, href.as_ptr(), href.len()); } } }
    let mut rt_counter = 0usize;
    let render_tree = RenderTree::build_from_dom(&dom.dom.document, &sheets, &mut rt_counter);
    let content_h = rects.values().map(|r| r.y + r.h).fold(vh, f32::max).min(16384.0).max(vh);
    let mut dl = DisplayList::new(vw as u32, content_h as u32);
    build_display_list(&render_tree, &rects, &images, render_tree.root_id, 0.0, 0.0, &mut dl);
    dl
}
fn emit(dl: &DisplayList) {
    for cmd in &dl.commands {
        match cmd {
            PaintCommand::FillRect { rect, color } => unsafe {
                host_fill_rect(rect.x as i32, rect.y as i32, rect.w as i32, rect.h as i32, pack(*color));
            },
            PaintCommand::DrawText { x, y, text, font_size, color, .. } => {
                let bytes = text.as_bytes();
                unsafe { host_text(*x as i32, *y as i32, bytes.as_ptr(), bytes.len(), *font_size as i32, pack(*color)); }
            }
            PaintCommand::DrawImage { rect, image_data, img_w, img_h } => {
                let (ptr, len) = image_data.as_ref().map(|d| (d.as_ptr(), d.len())).unwrap_or((std::ptr::null(), 0));
                unsafe { host_image(rect.x as i32, rect.y as i32, rect.w as i32, rect.h as i32, ptr, len, *img_w as i32, *img_h as i32); }
            }
            _ => {}
        }
    }
}
#[no_mangle]
pub extern "C" fn render(html_ptr: *const u8, html_len: usize, vw: i32, vh: i32) {
    if html_ptr.is_null() || html_len == 0 { return; }
    let html = unsafe {
        let slice = std::slice::from_raw_parts(html_ptr, html_len);
        match std::str::from_utf8(slice) { Ok(s) => s, Err(_) => return }
    };
    let dl = build(html, &[], vw.max(1) as f32, vh.max(1) as f32);
    emit(&dl);
}
