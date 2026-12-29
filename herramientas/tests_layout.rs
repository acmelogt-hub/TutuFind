// Tests of src/address.rt, src/layout.rt and the style of pages (src/css.rt, src/style.rt and src/value.rt), run as plain Rust:
//
//   mkdir -p /tmp/tl && cp herramientas/tests_layout.rs /tmp/tl/
//   for m in address chars css layout style tokens tree value; do python3 -I herramientas/a_rust.py src/$m.rt -o /tmp/tl/$m.rs; done
//   rustc --edition 2021 -A unused --test /tmp/tl/tests_layout.rs -o /tmp/tl/tests_layout && /tmp/tl/tests_layout

mod address;
mod chars;
mod css;
mod layout;
mod style;
mod tokens;
mod tree;
mod value;

use css::View;
use layout::Item;

fn url(found: Option<Vec<u8>>) -> String {
    found.map_or("-".into(), |u| String::from_utf8(u).unwrap())
}

#[test]
fn links() {
    let go = |link: &str| url(address::resolve(b"https://a.com/b/c.html?q=/1#f", link.as_bytes()));
    assert_eq!(go("http://x.org"), "http://x.org");
    assert_eq!(go("//x.org/y"), "https://x.org/y");
    assert_eq!(go("/y"), "https://a.com/y");
    assert_eq!(go("y z"), "https://a.com/b/y%20z");
    assert_eq!(go(" ../y\n"), "https://a.com/b/../y");
    assert_eq!(go("?z"), "https://a.com/b/c.html?z");
    assert_eq!(go("y:z/w"), "-");
    assert_eq!(go("./y:z"), "https://a.com/b/./y:z");
    for no in ["", "#f", "mailto:a@b.c", "javascript:x", "file:///etc/passwd", "tutu://ajustes", "data:text/html,x"] {
        assert_eq!(go(no), "-");
    }
    assert_eq!(url(address::resolve(b"https://a.com", b"y")), "https://a.com/y");
    assert_eq!(url(address::resolve(b"", b"y")), "-");
    assert_eq!(url(address::resolve(b"file:///x/y", b"z")), "-");
    assert_eq!(url(address::resolve(b"", b"http://a.com/\"\nurl")), "http://a.com/%22%0Aurl");
    assert_eq!(url(address::search(b"https://b.com/?q=", "ñu & a\"".as_bytes())), "https://b.com/?q=%C3%B1u%20%26%20a%22");
}

/// The first image is 100 by 50, the second never comes, and the others are still to come.
fn sizes() -> Vec<u8> {
    let mut sizes = vec![0; layout::IMAGES * 4];
    sizes[0] = 100;
    sizes[2] = 50;
    sizes[6] = 1;
    sizes
}

/// Each letter is half its size wide.
fn draw(page: &str, view: View, sheets: &[&str]) -> layout::Drawing {
    let widths: Vec<u8> = (0..layout::GLYPHS * 4).flat_map(|_| 500u16.to_le_bytes()).collect();
    let doc = tree::build(&tokens::tokenize(page.as_bytes()));
    let sheets: Vec<Vec<u8>> = sheets.iter().map(|s| s.as_bytes().to_vec()).collect();
    layout::lay_out(&doc, &widths, &sizes(), view, &sheets, b"https://a.com/")
}

/// Without the page's style, and with the places counted from where the text starts, 8 pixels to the right.
fn lines(page: &str, column: usize) -> Vec<String> {
    let mut shown = Vec::new();
    let drawing = draw(page, View { column, width: column + 16, height: 900, styled: false, dark: false }, &[]);
    for block in drawing.blocks {
        shown.push(format!("box {},{} {}x{}", block.x - 8, block.y, block.width, block.height));
    }
    for (item, (right, down)) in drawing.items.into_iter().zip(drawing.moves) {
        let place = |x: usize, y: usize| format!("{},{}", (x + right).saturating_sub(8), layout::height(y, down));
        shown.push(match item {
            Item::Sheet { url } => format!("sheet {}", String::from_utf8(url).unwrap()),
            Item::Title { bytes } => format!("title {}", String::from_utf8(bytes).unwrap()),
            Item::Link { url } => format!("link {}", String::from_utf8(url).unwrap()),
            Item::Text { font, size, look, link, x, y, bytes, .. } => {
                let marks = format!("{}{}", if look.bold { "b" } else { "" }, if look.italic { "i" } else { "" });
                format!("{font}/{size}/{link}{marks} {} {}", place(x, y), String::from_utf8(bytes).unwrap())
            }
            Item::Bullet { x, y, .. } => format!("bullet {}", place(x, y)),
            Item::Rule { x, y, width, strong } => format!("rule {} {width}{}", place(x, y), if strong { " strong" } else { "" }),
            Item::Image { order, link, x, y, width, height, url, .. } => {
                format!("image {order}/{link} {} {width}x{height} {}", place(x, y), String::from_utf8(url).unwrap())
            }
            Item::Form { post, url } => format!("form {post} {}", String::from_utf8(url).unwrap()),
            Item::Field { field, form, x, y, name, value, label, .. } => {
                let text = |b| String::from_utf8(b).unwrap();
                let marks = format!("{}{}", if field.checked { "+" } else { "" }, if field.disabled { "-" } else { "" });
                let size = format!("{}x{}", field.width, field.height);
                format!("field {}{marks} {form} {} {size} {}|{}|{}", field.kind as char, place(x, y), text(name), text(value), text(label))
            }
            Item::Choice { chosen, value, label } => {
                format!("choice {chosen} {}|{}", String::from_utf8(value).unwrap(), String::from_utf8(label).unwrap())
            }
        });
    }
    shown
}

#[test]
fn a_page_like_the_design() {
    let page = "<title>T</title><h1>Uno</h1><p>dos</p><h2>Tres</h2><ul><li>a<li>b</ul><h2>c</h2><p>d<p>e";
    assert_eq!(lines(page, 600), [
        "title T", "2/32/0b 0,79 Uno", "0/17/0 0,128 dos", "2/22/0b 0,192 Tres", "bullet 0,228", "0/17/0 24,228 a",
        "bullet 0,260", "0/17/0 24,260 b", "2/22/0b 0,324 c", "0/17/0 0,360 d", "0/17/0 0,404 e",
    ]);
}

#[test]
fn words_wrap_and_links_keep_their_place() {
    assert_eq!(lines("aaaa <a href=x>bbbb</a>, cccc dddd", 100), [
        "0/17/0 0,28 aaaa", "link https://a.com/x", "0/17/1 42,28 bbbb", "0/17/0 76,28 ,", "0/17/0 0,56 cccc dddd",
    ]);
    assert_eq!(lines("aaaaaaaaaaaaaaa", 100), ["0/17/0 0,28 aaaaaaaaaaa", "0/17/0 0,56 aaaa"]);
}

#[test]
fn a_page_that_forwards() {
    assert_eq!(lines("<meta name=d content='3 url'><noscript><META http-equiv=refresh content=\"0; URL='/x'\"></noscript>", 600), [
        "link https://a.com/x", "0/17/1 0,28 Esta página lleva a otra: seguir",
    ]);
}

#[test]
fn code_keeps_its_spaces() {
    assert_eq!(lines("<pre>\na\n  b\n\nc\n</pre>d", 600), [
        "box 0,24 600x120", "1/14/0 16,56 a", "1/14/0 16,78   b", "1/14/0 16,122 c", "0/17/0 0,180 d",
    ]);
}

#[test]
fn bold_and_italic() {
    assert_eq!(lines("a<b>b<i>c</i></b><em>d</em><b><code>e</code></b><h2><b>f</b></h2>", 600), [
        "0/17/0 0,28 a", "3/17/0b 8,28 b", "3/17/0bi 17,28 c", "0/17/0i 25,28 d", "1/15/0b 34,28 e", "2/22/0b 0,92 f",
    ]);
}

#[test]
fn a_table_with_headings_and_numbers() {
    let page = "<table><tr><th>ñu<th>n<tr><td>aaaa<td>5<tr><td>b<td>1234</table>c";
    assert_eq!(lines(page, 600), [
        "1/13/0 0,48 ÑU", "1/13/0 74,48 N", "rule 0,64 81 strong", "0/15/0 0,88 aaaa", "0/15/0 73,88 5",
        "rule 0,104 81", "0/15/0 0,128 b", "0/15/0 50,128 1234", "rule 0,144 81", "0/17/0 0,180 c",
    ]);
}

#[test]
fn cells_that_span_wrap_and_nest() {
    // Two rows for `a`, so `c` goes in the second column.
    assert_eq!(lines("<table><tr><td rowspan=2>a<td>b<tr><td>c</table>", 600), [
        "0/15/0 0,46 a", "0/15/0 27,46 b", "0/15/0 27,80 c",
    ]);
    // 130 pixels for 2 columns with 20 between: the text goes on inside its own.
    let page = format!("<table><tr><td>{0}<td>{0}</table>", "aa ".repeat(8));
    let lines_ = lines(&page, 130);
    assert!(lines_.len() > 2 && lines_.iter().all(|l| l.contains(" 0,") || l.contains(" 75,")), "{lines_:?}");
    assert_eq!(lines("<table><tr><td><table><tr><td>a<td>b</table><td>c</table>d", 600), [
        "0/15/0 0,51 a", "0/15/0 27,51 b", "0/15/0 75,46 c", "0/17/0 0,120 d",
    ]);
    // An end tag inside a cell ends nothing outside it.
    assert_eq!(lines("<div><table><tr><td>a</div><td>b</table>", 600), ["0/15/0 0,46 a", "0/15/0 27,46 b"]);
}

#[test]
fn images() {
    assert_eq!(lines("<a href=/l><img src=a.png alt=no></a> b<p>c", 600), [
        "link https://a.com/l", "image 0/1 0,8 100x50 https://a.com/a.png", "0/17/0 116,28 b", "0/17/0 0,94 c",
    ]);
    // Narrower than the column, lost, still to come, with its size known, of one pixel, and hidden.
    assert_eq!(lines("<img src=a>", 50), ["image 0/0 0,8 50x25 https://a.com/a"]);
    assert_eq!(lines("<img src=file:///x alt=x><img src=b alt=y><img src=c alt=z><img src=d width=30 height=30><img src=e width=1 height=1><p hidden><img src=f>", 600), [
        "0/17/0 0,28 x", "image 1/0 0,28 0x0 https://a.com/b", "0/17/0 8,28 y", "image 2/0 0,28 0x0 https://a.com/c", "0/17/0 17,28 z", "image 3/0 25,8 30x30 https://a.com/d",
    ]);
}

#[test]
fn forms() {
    let page = "<form action=/s method=POST><input name=a value='\"x\n' placeholder=p><input type=password name=b><input type=CheckBox name=c checked>\
        <textarea name=t>\nu\n<b></textarea><select name=o><option value=1>u <option selected>d</select><input type=hidden name=h value=z><button disabled>ir</button></form><input type=file>";
    assert_eq!(lines(page, 600), [
        "form true https://a.com/s", "field t 1 0,6 286x32 a|\"x |p", "field p 1 294,6 286x32 b||", "field c+ 1 0,54 18x18 c|on|",
        "field a 1 26,46 480x78 t|u\u{2028}<b>|", "field o 1 514,46 65x32 o||", "choice false 1|u", "choice true d|d", "field h 1 0,0 0x0 h|z|",
        "field s- 1 0,132 43x32 ||ir", "field f- 0 0,172 220x32 ||",
    ]);
}

#[test]
fn what_a_form_sends() {
    let sent = |url: &str, fields: &str, post| {
        let (url, body) = address::fill(url.as_bytes(), fields.as_bytes(), post).unwrap();
        format!("{} {}", String::from_utf8(url).unwrap(), String::from_utf8(body).unwrap())
    };
    assert_eq!(sent("https://a.com/s?x=1#f", "a\0ñ \"&=+\0b c\0\n\0", false), "https://a.com/s?a=%C3%B1+%22%26%3D%2B&b+c=%0D%0A& ");
    assert_eq!(sent("https://a.com/s?x=1", "@a\0b\0", true), "https://a.com/s?x=1 %40a=b&");
    assert!(address::fill(b"file:///x", b"", true).is_none());
}

/// With the page's style, in a window of 1000 by 900: the boxes (place, size, color, roundness and borders), the canvas
/// if the page chooses it, and the texts with their colors.
fn styled(page: &str, view: View, sheets: &[&str]) -> Vec<String> {
    let color = |c: usize| if c < 2 { c.to_string() } else { format!("#{:06x}", c - 2) };
    let drawing = draw(page, view, sheets);
    let mut shown = Vec::new();
    if drawing.canvas > 0 {
        shown.push(format!("canvas {}", color(drawing.canvas)));
    }
    for b in &drawing.blocks {
        let borders: String = b.border.iter().map(|(w, c)| if *w > 0 { format!(" {w}{}", color(*c)) } else { " -".into() }).collect();
        let borders = if borders == " - - - -" { String::new() } else { borders };
        shown.push(format!("box {},{} {}x{} {} r{}{borders}", b.x, b.y, b.width, b.height, color(b.back), b.radius));
    }
    for (item, (right, down)) in drawing.items.iter().zip(&drawing.moves) {
        match item {
            Item::Text { font, size, look, color: c, x, y, bytes, .. } => {
                let marks = [(look.bold, "b"), (look.italic, "i"), (look.under, "u"), (look.struck, "s"), (look.bare, "-")];
                let marks: String = marks.iter().filter(|m| m.0).map(|m| m.1).collect();
                let bytes = std::str::from_utf8(bytes).unwrap();
                shown.push(format!("{font}/{size}{marks} {},{} {} {bytes}", x + right, layout::height(*y, *down), color(*c)));
            }
            Item::Sheet { url } => shown.push(format!("sheet {}", std::str::from_utf8(url).unwrap())),
            _ => {}
        }
    }
    shown
}

const VIEW: View = View { column: 600, width: 1000, height: 900, styled: true, dark: false };

/// The color that `css` gives to the text of `page`, which has only one.
fn color_with(css: &str, page: &str) -> String {
    let shown = styled(&format!("<style>{css}</style>{page}"), VIEW, &[]);
    shown.last().unwrap().split(' ').nth(2).unwrap().to_string()
}

const RED: &str = "#ff0000";

#[test]
fn selectors() {
    let page = "<div id=d class='a  b' data-x='one two' lang=es-AR><p>.</p><p><i></i><b class=c>x</b></p><p>.</p></div>";
    // The text that counts goes last.
    let page = page.replace("<p>.</p>", "<p></p>");
    for yes in [
        "b", "*", "B", ".c", "b.c", "#d b", ".a.b .c", "div > p > b", "i + b", "p ~ p b", "p:nth-child(2) b", "p:nth-child(even) b", "p:nth-child(3n+2) b",
        "p:nth-last-child(2) b", "p:not(:first-child):not(:last-child) b", ":is(h1, div) b", ":where(div) b", "[data-x] b", "[data-x~=two] b", "[data-x^='one'] b",
        "[data-x$=two] b", "[data-x*='e t'] b", "[lang|=es] b", "div[class] b", "h1, b", "b:last-child", ":root b", "body > div b", "div\n>\np\t>b", "/**/b/**/",
    ] {
        assert_eq!(color_with(&format!("{yes} {{ color: red }}"), &page), RED, "{yes}");
    }
    for no in [
        "a", ".C2", "b.d", "div > b", "b + i", "p + b", "p:first-child b", "p:nth-child(odd) b", "b:first-child", "[data-y] b", "[data-x=one] b", "b:hover",
        "b::before", "b:focus", "h1, b:unknown", "#D2 b", "b[", ":not(div) > p > b.c.d", "@x b", "",
    ] {
        assert_eq!(color_with(&format!("{no} {{ color: red }}"), &page), "0", "{no}");
    }
}

#[test]
fn the_cascade() {
    let page = "<div id=d><b class=c>x</b></div>";
    for css in [
        "b { color: blue } b { color: red }", ".c { color: red } b { color: blue }", "#d b { color: red } .c.c.c { color: blue }",
        "b { color: red !important } #d .c { color: blue }", "b { color: red; color: what }", "div { color: red }", "div { color: red } b { color: inherit }",
        ":where(#d) b { color: blue } b { color: red }", "@layer { b { color: red } }", "b { color: red } @media print { b { color: blue } }",
        "@media (min-width: 900px) and (max-width: 63em) { b { color: red } }", "@media screen and (width >= 1000px) { b { color: red } }",
        "@media (max-width: 800px), (prefers-color-scheme: light) { b { color: red } }", "@media not print { b { color: red } }",
        "@supports (display: grid) { b { color: red } }", "@import url(x); @charset 'y'; b { color: red }", "@font-face { a: b } b { color: red }",
        "@keyframes k { from { color: blue } to { color: blue } } b { color: red }", "b { color: red } b { color: blue", "b } b { } b { color: red }",
    ] {
        let wanted = if css.ends_with("blue") { "#0000ff" } else { RED };
        assert_eq!(color_with(css, page), wanted, "{css}");
    }
    assert_eq!(color_with("b { color: blue }", "<b style='color: red'>x</b>"), RED);
    assert_eq!(color_with("b { color: red !important }", "<b style='color: blue'>x</b>"), RED);
    // Variables, with what to use without one, and one that names itself.
    assert_eq!(color_with(":root { --a: red } b { color: var(--a) }", page), RED);
    assert_eq!(color_with(":root { --a: blue } div { --a: red } b { color: var(--a) }", page), RED);
    assert_eq!(color_with("b { color: var(--no, var(--nor, red)) }", page), RED);
    assert_eq!(color_with("b { --a: var(--b); --b: var(--a); color: var(--a) }", page), "0");
    // A dark window.
    let dark = View { dark: true, ..VIEW };
    let css = "<style>b { color: blue } @media (prefers-color-scheme: dark) { b { color: red } }</style><b>x";
    assert!(styled(css, dark, &[]).last().unwrap().contains(RED));
    assert!(styled("<style>b { color: light-dark(blue, red) }</style><b>x", dark, &[]).last().unwrap().contains(RED));
}

#[test]
fn colors() {
    for (css, wanted) in [
        ("#f00", RED), ("#ff0000", RED), ("#F00F", RED), ("rgb(255, 0, 0)", RED), ("rgb(100% 0% 0%)", RED), ("rgba(255,0,0,1)", RED), ("hsl(0, 100%, 50%)", RED),
        ("hsl(120deg 100% 50%)", "#00ff00"), ("hsl(240 100% 50% / 1)", "#0000ff"), ("RebeccaPurple", "#663399"), ("rgb(300, -5, 0)", RED),
        ("rgb(255 0 0 / 50%)", "#ff8080"), ("#12", "0"), ("#ggg", "0"), ("rgb(", "0"), ("currentcolor", "0"),
    ] {
        let got = color_with(&format!("b {{ color: {css} }}"), "<b>x");
        let near = |a: &str, b: &str| (1..6).step_by(2).all(|i| {
            let n = |s: &str| i64::from_str_radix(&s[i..i + 2], 16).unwrap();
            (n(a) - n(b)).abs() <= 2
        });
        assert!(got == wanted || got.len() == 7 && wanted.len() == 7 && near(&got, wanted), "{css}: {got}");
    }
}

#[test]
fn boxes() {
    let with = |css: &str, page: &str| styled(&format!("<style>body {{ margin: 0; width: 100% }} p {{ margin: 0 }} {css}</style>{page}"), VIEW, &[]);
    assert_eq!(with("p { width: 400px; margin: 10px auto; padding: 5px 10px 15px; border: 2px solid red; background: #eee; border-radius: 6px; font-size: 20px; line-height: 30px }", "<p>x"), [
        "box 288,10 424x54 #eeeeee r6 2#ff0000 2#ff0000 2#ff0000 2#ff0000", "0/20 300,39 0 x",
    ]);
    // What the sizes are of.
    for (size, wide) in [
        ("50%", 500), ("20em", 400), ("20rem", 320), ("50vw", 500), ("50vh", 450), ("calc(100% - 2 * 50px)", 900), ("min(300px, 50%)", 300), ("max(300px, 50%)", 500),
        ("clamp(100px, 90%, 250px)", 250), ("1in", 96), ("auto", 1000), ("what", 1000), ("1e999px", 1000),
    ] {
        let shown = with(&format!("p {{ background: red; font-size: 20px; width: {size} }}"), "<p>x");
        assert!(shown[0].contains(&format!(" {wide}x")), "{size}: {shown:?}");
    }
    assert!(with("p { background: red; width: 100px; padding: 0 20px; box-sizing: border-box }", "<p>x")[0].contains(" 100x"));
    assert!(with("p { background: red; max-width: 300px; min-height: 80px }", "<p>x")[0].contains(" 300x80 "));
    // The color of the body is the page's.
    assert_eq!(with("body { background: #111; color: #eee }", "x")[0], "canvas #111111");
    // Two margins that meet are one.
    let y = |css| with(css, "<p>x<p>y")[1].split([' ', ',']).nth(2).unwrap().parse::<usize>().unwrap();
    assert_eq!(y("p { margin: 10px 0 30px }") - y("p { margin: 0 }"), 40);
}

#[test]
fn texts() {
    let with = |css: &str, page: &str| styled(&format!("<style>body {{ margin: 0; width: 100%; font-size: 20px }} {css}</style>{page}"), VIEW, &[]).pop().unwrap();
    assert!(with("", "<p align=right>xx").contains(" 980,"));
    assert!(with("p { text-align: center }", "<p>xx").contains(" 490,"));
    assert!(with("p { font: italic bold 30px/40px monospace }", "<p>x").starts_with("1/30bi "));
    assert!(with("p { font-size: 1.5em } b { font-weight: 400; font-size: 50% }", "<p><b>x").starts_with("0/15 "));
    assert!(with("p { text-transform: uppercase; text-decoration: underline line-through }", "<p>ñu").ends_with(" ÑU"));
    assert!(with("a { text-decoration: none }", "<a href=x>x").starts_with("0/20- "));
    assert!(with("p { padding-left: 1em }", "<p>x").contains(" 20,"));
    for css in ["display: none", "visibility: hidden", "opacity: 0", "position: absolute; left: -9999px", "position: absolute; clip: rect(0,0,0,0)"] {
        assert!(with(&format!("b {{ {css} }}"), "x<b>y</b>").ends_with(" x"), "{css}");
    }
}

#[test]
fn rows_and_grids() {
    let xs = |css: &str, page: &str| -> Vec<(usize, String)> {
        styled(&format!("<style>body {{ margin: 0; width: 100%; font-size: 20px; line-height: 30px }} {css}</style>{page}"), VIEW, &[]).iter().filter(|l| l.contains('/')).map(|l| {
            let place = l.split(' ').nth(1).unwrap().split_once(',').unwrap();
            (place.0.parse().unwrap(), place.1.into())
        }).collect()
    };
    let page = "<div><p>a</p><p>b</p><p>c</p></div>";
    let x = |css: &str| xs(&format!("p {{ margin: 0 }} {css}"), page).iter().map(|p| p.0).collect::<Vec<_>>();
    assert_eq!(x("p { flex: 1 } div { display: flex; gap: 20px }"), [0, 340, 680]);
    assert_eq!(x("p { width: 100px } div { display: flex }"), [0, 100, 200]);
    assert_eq!(x("p { width: 100px } div { display: flex; justify-content: flex-end }"), [700, 800, 900]);
    assert_eq!(x("p { width: 100px } div { display: flex; justify-content: space-between }"), [0, 450, 900]);
    assert_eq!(x("div { display: grid; grid-template-columns: 200px 1fr 3fr }"), [0, 200, 400]);
    assert_eq!(x("div { display: grid; grid-template-columns: repeat(2, 1fr) }"), [0, 500, 0]);
    assert_eq!(x("div { display: grid; grid-template-columns: repeat(auto-fill, minmax(300px, 1fr)) }"), [0, 333, 666]);
    assert_eq!(x("p { float: left; width: 50% }"), [0, 500, 0]);
    // The margins around a row, a grid, a column and a table are the ones around any block.
    for css in ["", "display: flex", "display: grid", "display: flex; flex-direction: column", "display: table"] {
        let css = format!("<style>body {{ margin: 0; width: 100% }} p {{ margin: 30px 0; background: red }} div {{ {css}; margin: MARGIN }} b {{ display: block; height: 20px; background: blue }}</style>");
        for (margin, above, below) in [("0", 30, 30), ("50px 0 40px", 50, 40)] {
            let shown = styled(&format!("{}<p>a</p><div><b></b></div><p>c</p>", css.replace("MARGIN", margin)), VIEW, &[]);
            let place = |l: &str| -> (usize, usize) {
                let mut words = l.split(' ');
                let y = words.nth(1).unwrap().split_once(',').unwrap().1.parse().unwrap();
                (y, words.next().unwrap().split_once('x').unwrap().1.parse().unwrap())
            };
            let boxes: Vec<_> = shown.iter().filter(|l| l.starts_with("box")).map(|l| place(l)).collect();
            assert_eq!(boxes.len(), 3, "{css} {shown:?}");
            assert_eq!(boxes[1].0 - boxes[0].0 - boxes[0].1, above, "{css} {margin}");
            assert_eq!(boxes[1].1, 20, "{css}");
            assert_eq!(boxes[2].0 - boxes[1].0 - 20, below, "{css} {margin}");
        }
    }
    // A margin inside a row isn't part of the box that fills it.
    let shown = styled("<style>div { display: flex } p { margin: 10px; height: 20px; background: red } b { height: 50px; background: blue }</style><div><p>a</p><b>b</b></div>", VIEW, &[]);
    assert!(shown.iter().any(|l| l.starts_with("box ") && l.contains("x30 #ff0000")), "{shown:?}");
    let ys = xs("p { margin: 0; width: 100px } div { display: flex }", page);
    assert!(ys.iter().all(|p| p.1 == ys[0].1));
}

#[test]
fn sheets_and_the_switch() {
    let page = "<link rel=stylesheet href=/a.css><link rel=stylesheet href=b.css media=print><link rel=icon href=c><link rel='alternate stylesheet' href=d>\
        <link rel=stylesheet href='file:///etc/passwd'><link rel=stylesheet href=//b.org/e.css media=screen><b>x</b>";
    let asked = ["sheet https://a.com/a.css", "sheet https://b.org/e.css"];
    let shown = styled(page, VIEW, &["b { color: blue }", "b { color: red }"]);
    assert_eq!(shown[..2], asked);
    assert!(shown[2].contains(RED));
    assert!(styled(page, VIEW, &["b { color: red }", ""])[2].contains(RED));
    // Without the page's style, no sheet is asked for and nothing of it is used, not even what it hides.
    let off = View { styled: false, ..VIEW };
    let shown = styled(&format!("<style>b {{ display: none }} body {{ background: red }}</style>{page}"), off, &["b { color: red }"]);
    assert_eq!(shown, ["3/17b 200,28 0 x"]);
}
