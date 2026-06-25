use super::layout::LayoutRect;
use super::style::{ComputedStyle, Color};
use std::collections::HashMap;
use markup5ever_rcdom::{Handle, NodeData};

#[derive(Debug, Clone)]
pub enum PaintCommand {
    FillRect { rect: PaintRect, color: [u8; 4] },
    DrawText { x: f32, y: f32, text: String, font_size: f32, color: [u8; 4], max_width: f32 },
    DrawImage { rect: PaintRect, image_data: Option<Vec<u8>>, img_w: u32, img_h: u32 },
    PushClip { rect: PaintRect },
    PopClip,
    DrawCanvas { rect: PaintRect, canvas_id: usize },
    DrawSvg { rect: PaintRect, svg_content: String },
    DrawVideo { rect: PaintRect, video_id: usize },
    DrawAudio { rect: PaintRect, audio_id: usize },
    DrawIframe { rect: PaintRect, src: String },
}

#[derive(Debug, Clone, Default)]
pub struct PaintRect {
    pub x: f32,
    pub y: f32,
    pub w: f32,
    pub h: f32,
}

impl From<&LayoutRect> for PaintRect {
    fn from(lr: &LayoutRect) -> Self {
        PaintRect { x: lr.x, y: lr.y, w: lr.w, h: lr.h }
    }
}

#[derive(Debug, Clone)]
pub struct DisplayList {
    pub commands: Vec<PaintCommand>,
    pub width: u32,
    pub height: u32,
}

impl DisplayList {
    pub fn new(w: u32, h: u32) -> Self { Self { commands: Vec::new(), width: w, height: h } }
    pub fn push(&mut self, cmd: PaintCommand) { self.commands.push(cmd); }
}

pub struct RenderNode {
    pub id: usize,
    pub tag: String,
    pub text: String,
    pub image_src: String,
    pub iframe_src: String,
    pub style: ComputedStyle,
    pub children: Vec<usize>,
}

pub struct RenderTree {
    pub nodes: HashMap<usize, RenderNode>,
    pub root_id: usize,
}

impl RenderTree {
    pub fn new() -> Self { Self { nodes: HashMap::new(), root_id: 0 } }

    pub fn build_from_dom(handle: &Handle, sheets: &[super::style::StyleSheet], counter: &mut usize) -> Self {
        let mut tree = Self::new();
        tree.root_id = *counter;
        Self::walk(handle, sheets, counter, &mut tree, false, None);
        tree
    }

    fn walk(handle: &Handle, sheets: &[super::style::StyleSheet], counter: &mut usize, tree: &mut RenderTree, hidden: bool, parent_cs: Option<&ComputedStyle>) {
        let my_id = *counter;
        *counter += 1;
        let mut cs = ComputedStyle::default();
        cs.font_size = parent_cs.map(|p| p.font_size).unwrap_or(16.0);
        cs.line_height = parent_cs.map(|p| p.line_height).unwrap_or(1.2);
        cs.color = parent_cs.map(|p| p.color.clone()).unwrap_or(super::style::Color { r: 0, g: 0, b: 0, a: 1.0 });
        cs.opacity = 1.0;
        cs.flex_shrink = 1.0;
        let mut tag = String::new();
        let mut text = String::new();
        let mut image_src = String::new();
        let mut iframe_src = String::new();
        let mut child_hidden = hidden;
        match &handle.data {
            NodeData::Element { name, attrs, .. } => {
                tag = name.local.to_string();
                if is_non_renderable_tag(&tag) {
                    child_hidden = true;
                    cs.display = super::style::Display::None;
                }
                let attrs_map: HashMap<String, String> = attrs.borrow().iter()
                    .map(|a| (a.name.local.to_string(), a.value.to_string())).collect();
                let id_attr = attrs_map.get("id").cloned().unwrap_or_default();
                let class_attr = attrs_map.get("class").cloned().unwrap_or_default();
                let classes: Vec<&str> = class_attr.split_whitespace().collect();
                for sheet in sheets {
                    for rule in &sheet.rules {
                        if selector_matches(&rule.selectors, &tag, &id_attr, &classes) {
                            cs.apply_declarations(&rule.declarations);
                        }
                    }
                }
                if let Some(style_attr) = attrs_map.get("style") {
                    let inline = super::style::StyleSheet::parse(&format!("_i {{ {} }}", style_attr));
                    for rule in &inline.rules { cs.apply_declarations(&rule.declarations); }
                }
                if tag == "img" { image_src = attrs_map.get("src").cloned().unwrap_or_default(); }
                if tag == "iframe" { iframe_src = attrs_map.get("src").cloned().unwrap_or_default(); }
                apply_tag_defaults(&tag, &mut cs);
            }
            NodeData::Text { contents } => {
                if !hidden { text = contents.borrow().trim().to_string(); }
            }
            _ => {}
        }
        let mut child_ids = Vec::new();
        for child in handle.children.borrow().iter() {
            let child_id = *counter;
            Self::walk(child, sheets, counter, tree, child_hidden, Some(&cs));
            child_ids.push(child_id);
        }
        tree.nodes.insert(my_id, RenderNode { id: my_id, tag, text, image_src, iframe_src, style: cs, children: child_ids });
    }
}

fn is_non_renderable_tag(tag: &str) -> bool {
    matches!(tag, "head" | "style" | "script" | "meta" | "link" | "title" | "noscript" | "template" | "base")
}

fn apply_tag_defaults(tag: &str, cs: &mut ComputedStyle) {
    match tag {
        "h1" => { cs.font_size = 32.0; cs.font_weight = 700; }
        "h2" => { cs.font_size = 24.0; cs.font_weight = 700; }
        "h3" => { cs.font_size = 20.0; cs.font_weight = 700; }
        "h4" => { cs.font_size = 16.0; cs.font_weight = 700; }
        "h5" => { cs.font_size = 14.0; cs.font_weight = 700; }
        "h6" => { cs.font_size = 12.0; cs.font_weight = 700; }
        "strong" | "b" => { cs.font_weight = 700; }
        "em" | "i" => {}
        "code" | "pre" => { cs.font_family = "monospace".into(); }
        _ => {}
    }
}

fn selector_matches(selectors: &[String], tag: &str, id: &str, classes: &[&str]) -> bool {
    selectors.iter().any(|sel| {
        let sel = sel.trim();
        if sel == tag || sel == "*" { return true; }
        if sel.starts_with('#') && &sel[1..] == id { return true; }
        if sel.starts_with('.') && classes.contains(&&sel[1..]) { return true; }
        false
    })
}

pub fn build_display_list(
    tree: &RenderTree,
    layouts: &HashMap<usize, LayoutRect>,
    images: &super::image_decode::ImageCache,
    node_id: usize,
    parent_x: f32,
    parent_y: f32,
    dl: &mut DisplayList,
) {
    let node = match tree.nodes.get(&node_id) { Some(n) => n, None => return };
    let lr = layouts.get(&node_id);
    let (abs_x, abs_y, w, h) = if let Some(r) = lr {
        (parent_x + r.x, parent_y + r.y, r.w, r.h)
    } else {
        (parent_x, parent_y, 0.0, 0.0)
    };
    if node.style.background_color.a > 0.0 && w > 0.0 && h > 0.0 {
        dl.push(PaintCommand::FillRect {
            rect: PaintRect { x: abs_x, y: abs_y, w, h },
            color: color_to_rgba(&node.style.background_color),
        });
    }
    let bw = &node.style.border_width;
    if bw.top > 0.0 {
        let bc = color_to_rgba(&node.style.color);
        dl.push(PaintCommand::FillRect { rect: PaintRect { x: abs_x, y: abs_y, w, h: bw.top }, color: bc });
        dl.push(PaintCommand::FillRect { rect: PaintRect { x: abs_x, y: abs_y + h - bw.bottom, w, h: bw.bottom }, color: bc });
        dl.push(PaintCommand::FillRect { rect: PaintRect { x: abs_x, y: abs_y, w: bw.left, h }, color: bc });
        dl.push(PaintCommand::FillRect { rect: PaintRect { x: abs_x + w - bw.right, y: abs_y, w: bw.right, h }, color: bc });
    }
    if !node.text.is_empty() {
        dl.push(PaintCommand::DrawText {
            x: abs_x + node.style.padding.left,
            y: abs_y + node.style.padding.top,
            text: node.text.clone(),
            font_size: node.style.font_size,
            color: color_to_rgba(&node.style.color),
            max_width: w - node.style.padding.left - node.style.padding.right,
        });
    }
    if !node.image_src.is_empty() {
        let img = images.get(&node.image_src);
        dl.push(PaintCommand::DrawImage {
            rect: PaintRect { x: abs_x, y: abs_y, w, h },
            image_data: img.map(|i| i.rgba_data.clone()),
            img_w: img.map(|i| i.width).unwrap_or(0),
            img_h: img.map(|i| i.height).unwrap_or(0),
        });
    }
    match node.tag.as_str() {
        "video" => { dl.push(PaintCommand::DrawVideo { rect: PaintRect { x: abs_x, y: abs_y, w: w.max(320.0), h: h.max(180.0) }, video_id: node.id }); }
        "audio" => { dl.push(PaintCommand::DrawAudio { rect: PaintRect { x: abs_x, y: abs_y, w: w.max(300.0), h: h.max(40.0) }, audio_id: node.id }); }
        "canvas" => { dl.push(PaintCommand::DrawCanvas { rect: PaintRect { x: abs_x, y: abs_y, w: w.max(150.0), h: h.max(150.0) }, canvas_id: node.id }); }
        "svg" => { dl.push(PaintCommand::DrawSvg { rect: PaintRect { x: abs_x, y: abs_y, w, h }, svg_content: node.text.clone() }); }
        "iframe" => { dl.push(PaintCommand::DrawIframe { rect: PaintRect { x: abs_x, y: abs_y, w: w.max(300.0), h: h.max(150.0) }, src: node.iframe_src.clone() }); }
        _ => {}
    }
    for &child_id in &node.children {
        build_display_list(tree, layouts, images, child_id, abs_x, abs_y, dl);
    }
}

pub fn color_to_rgba(c: &Color) -> [u8; 4] {
    [c.r, c.g, c.b, (c.a * 255.0) as u8]
}

