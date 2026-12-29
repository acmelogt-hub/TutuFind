// Property fuzz of the whole pipeline (tokens -> tree -> text and layout) as plain Rust, on random and adversarial
// inputs. Checks: no panic (overflow checks on), the token contract, the tree invariant (plus one parent
// per node), no leading/double/edge white space in the output, and that no visible non-white byte is lost.
//
//   mkdir -p /tmp/fz && cp herramientas/fuzz.rs /tmp/fz/
//   for m in address chars css layout style text tokens tree value; do python3 -I herramientas/a_rust.py src/$m.rt -o /tmp/fz/$m.rs; done
//   rustc --edition 2021 -O -C overflow-checks=on -A warnings -o /tmp/fz/fuzz /tmp/fz/fuzz.rs && /tmp/fz/fuzz 200000
#![allow(dead_code)]
mod address;
mod chars;
mod css;
mod layout;
mod style;
mod tokens;
mod tree;
mod text;
mod value;
use std::panic;

struct Rng(u64);
impl Rng {
    fn next(&mut self) -> u64 { self.0 ^= self.0 << 13; self.0 ^= self.0 >> 7; self.0 ^= self.0 << 17; self.0 }
    fn below(&mut self, n: usize) -> usize { (self.next() % n as u64) as usize }
}

const PIECES: &[&[u8]] = &[
    b"<p>", b"</p>", b"<div>", b"</div>", b"<b>", b"</b>", b"<br>", b"<br/>", b"</br>", b"<li>", b"<ul>", b"</ul>",
    b"<td>", b"<th>", b"<tr>", b"<table>", b"<script>", b"</script>", b"</script >", b"</scr", b"</SCRIPT>",
    b"<style>", b"</style>", b"<head>", b"</head>", b"<title>", b"</title>", b"<body>", b"<!--", b"-->", b"<!-- -- -->",
    b"<!-->", b"<![CDATA[x]]>", b"<!DOCTYPE html>", b"<?xml?>", b"&amp;", b"&amp", b"&lt;", b"&gt;", b"&quot;",
    b"&#39;", b"&#65;", b"&#27;", b"&#155;", b"&#x9b;", b"&#x85", b"&#0;", b"&aacute;", b"&#99999999999;", b"&nbsp;", b"&", b"<", b">", b"/", b"\"", b"'", b"=", b" ", b"  ", b"\t", b"\r\n", b"\n",
    b"\x00", b"\x1b[2J", b"\x7f", b"\xc2", b"\xc2\x9b", b"\x85", b"\xff\xfe", b"\xc2\xa0", b"a", b"hello", b"x y", b"<a href=x>", b"<a href=\"q>\">", b"<a b='c'>",
    b"</a>", b"<a href='//x.org/\n\"&quot;'>", b"<a href=../y?z>", b"<a href=javascript:x>", b"<ol>", b"</ol>", b"</li>", b"<hr>", b"<meta content='0;url=y'>", b"<dd>", b"<dt>", b"<code>",
    b"<img alt='una foto'>", b"<img alt=it's>", b"<p class=x/>", b"<script/>", b"<title/>", b"<h1>", b"</h1>", b"<pre>", b"< p>",
    b"<img src=a>", b"<img src=b width=9 height=99999999999999999999>", b"<img src=c width=50%>", b"<td colspan=99999999999999999999 rowspan=3>", b"<td rowspan=0>",
    b"<link rel=stylesheet href=x>", b"<link rel=stylesheet href='//\"x\n'>", b"<td bgcolor=red width=50% align=center>", b"<font color=#123 size=7>", b"<center>", b"<svg>", b"<details>",
    b"<th>", b"</table>", b"<tbody>", b"<caption>", b"<form action=/x>", b"<form method=post>", b"</form>", b"<input name='a\nb' value=\x01>", b"<input type=checkbox>",
    b"<select>", b"</select>", b"<option selected>", b"<option value='\t'>", b"<textarea rows=99999999999999999999>", b"</textarea>", b"<button>", b"</button>", b"<p hidden>",
    b"<i style='display : none'>", b"<b tutu-id=99999999999999999999>", b"\xc3\xb1", b"12,5",
    b"</ p>", b"</>", b"<a-b>", b"<x1>", b"</x1>", b"<P>", b"</P>",
];

// What goes in a style sheet. The names are the ones of the pieces above.
const STYLES: &[&[u8]] = &[
    b"p", b"div", b"b", b"a", b"li", b"td", b"table", b"img", b"input", b"button", b"*", b"body", b"html", b".x", b"#x", b":root", b":first-child", b":nth-child(-n+3)", b":not(", b":is(",
    b"[src]", b"[a^='b']", b"[", b"]", b"(", b")", b">", b"+", b"~", b" ", b",", b"{", b"{", b"{", b"}", b"}", b"}", b";", b";", b";", b":", b"/*", b"*/", b"\"", b"'", b"\\", b"!important", b"\n", b"\xff", b"\0",
    b"@media (max-width: 900px) {", b"@media print {", b"@supports (x) {", b"@import 'x';", b"@layer x;", b"--a:", b"var(--a)", b"var(--a, var(--b))", b"--a: var(--a) var(--a);",
    b"display: none;", b"display: flex;", b"display: grid;", b"display: inline-block;", b"display: block;", b"display: table;", b"display: contents;", b"flex-direction: column;", b"flex-wrap: wrap;", b"flex: 1;",
    b"grid-template-columns: repeat(auto-fill, minmax(1px, 1fr));", b"grid-template-columns: repeat(999999999, 1fr) 1px 99999999999999999999fr;", b"grid-column: span 3;", b"gap: 9px;", b"float: left;", b"float: right;",
    b"justify-content: space-between;", b"align-items: center;", b"text-align: center;", b"text-align: right;", b"margin: 0 auto;", b"margin: -99999999999999999999px;", b"margin: 1e30em;", b"padding: 99999999999999999999px;",
    b"padding: 5% 1em;", b"width: 50%;", b"width: 0;", b"width: 99999999999999999999px;", b"width: calc(100% - 3 * (2px + 1em) / 0);", b"max-width: 9ch;", b"min-width: 200%;", b"height: 99999999999999999999vh;", b"height: 1px;",
    b"border: 1px solid;", b"border: 99999999999999999999px solid red;", b"border-radius: 50%;", b"border-collapse: collapse;", b"background: #fff;", b"background: #123456 url(x);", b"background: rgba(1, 2, 3, .5);", b"color: #000;",
    b"color: hsl(1e99deg 50% 50%);", b"color: oklch(50% 9999 1e9);", b"color: color-mix(in srgb, red 200%, blue);", b"color: light-dark(red, blue);", b"font-size: 99999999999999999999px;", b"font-size: 0;", b"font-size: 1e-9em;",
    b"font: bold 9px/0 monospace;", b"line-height: 0;", b"line-height: 99999999999999999999;", b"white-space: pre;", b"white-space: nowrap;", b"text-transform: uppercase;", b"text-decoration: none;", b"list-style: none;",
    b"position: absolute;", b"opacity: 0;", b"visibility: hidden;", b"box-sizing: border-box;", b"1", b"-", b".", b"%", b"e9", b"99999999999999999999",
];

fn style(r: &mut Rng, most: usize) -> Vec<u8> {
    let mut v = Vec::new();
    for _ in 0..r.below(most) { v.extend_from_slice(STYLES[r.below(STYLES.len())]); }
    v
}

fn gen(r: &mut Rng) -> Vec<u8> {
    let mut v = Vec::new();
    if r.below(2) == 0 { v.extend_from_slice(b"<style>"); v.extend(style(r, 60)); v.extend_from_slice(b"</style>"); }
    let n = r.below(40);
    for _ in 0..n {
        if r.below(5) == 0 {
            for _ in 0..r.below(4) + 1 { v.push(r.next() as u8); }
        } else if r.below(8) == 0 {
            v.extend_from_slice([b"<p style=\"" as &[u8], b"<div class=x style=\"", b"<b id=x style=\"", b"<td style=\"", b"<img src=a style=\""][r.below(5)]);
            v.extend(style(r, 6).into_iter().filter(|b| *b != b'"'));
            v.extend_from_slice(b"\">");
        } else {
            v.extend_from_slice(PIECES[r.below(PIECES.len())]);
        }
    }
    v
}

fn is_ws(b: u8) -> bool { b <= b' ' || b == 127 }
// Must match is_hidden in src/text.rt.
fn hidden_name(n: &[u8]) -> bool { matches!(n, b"script" | b"style" | b"title") }

fn check(page: &[u8]) -> Result<(), String> {
    let decoded = chars::decode(page);
    if std::str::from_utf8(page).map_or(false, |p| p != decoded) { return Err("changed a UTF-8 page".into()); }
    let input = decoded.as_bytes();
    let toks = tokens::tokenize(input);
    for t in &toks {
        match t {
            tokens::Token::Start { name, .. } | tokens::Token::End { name } => {
                if name.is_empty() || !name.iter().all(|b| b.is_ascii_lowercase() || b.is_ascii_digit() || *b == b'-') {
                    return Err(format!("bad name {:?}", name));
                }
            }
            tokens::Token::Text { bytes } => if bytes.is_empty() { return Err("empty text".into()) },
        }
    }
    let doc = tree::build(&toks);
    let n = doc.len();
    if n == 0 { return Err("no root".into()); }
    if !doc.node(0).name.is_empty() || !doc.node(0).text.is_empty() { return Err("bad root".into()); }
    let mut parent = vec![usize::MAX; n];
    for i in 0..n {
        let nd = doc.node(i);
        if nd.name.is_empty() && i != 0 && !nd.children.is_empty() { return Err("text node with kids".into()); }
        for &c in &nd.children {
            if !(i < c && c < n) { return Err(format!("child {} of {} out of order", c, i)); }
            if parent[c] != usize::MAX { return Err("two parents".into()); }
            parent[c] = i;
        }
    }
    for i in 1..n { if parent[i] == usize::MAX { return Err(format!("orphan {}", i)); } }
    // non-space bytes of text not under a hidden element (parents come first, so one pass)
    let mut hid = vec![false; n];
    let mut want = 0usize;
    for i in 1..n {
        let nd = doc.node(i);
        hid[i] = hid[parent[i]] || hidden_name(&nd.name);
        if !hid[i] { want += nd.text.iter().filter(|b| !is_ws(**b)).count(); }
    }
    let out = text::visible_text(&doc);
    if out.first() == Some(&b' ') { return Err("leading space".into()); }
    if out.windows(2).any(|w| w == b"  ") { return Err("double space".into()); }
    // stronger: every white byte is a single gap (space or LF) between non-white bytes
    if out.first().map_or(false, |b| is_ws(*b)) || out.last().map_or(false, |b| is_ws(*b)) { return Err("edge white".into()); }
    if out.windows(2).any(|w| is_ws(w[0]) && is_ws(w[1])) { return Err("white run".into()); }
    if out.iter().any(|b| is_ws(*b) && *b != b' ' && *b != b'\n') { return Err("control byte in output".into()); }
    if out.windows(2).any(|w| w[0] == 0xc2 && (0x80..0xa0).contains(&w[1])) { return Err("late control in output".into()); }
    if std::str::from_utf8(&out).is_err() { return Err("output isn't UTF-8".into()); }
    let got = out.iter().filter(|b| !is_ws(**b)).count();
    if got != want { return Err(format!("lost text: want {} got {}", want, got)); }
    check_layout(&doc, page.len(), false)?;
    check_layout(&doc, page.len(), true)
}

fn check_layout(doc: &tree::Document, some: usize, styled: bool) -> Result<(), String> {
    let widths: Vec<u8> = (0..layout::GLYPHS * 4).flat_map(|g| (300 + (g * 7 % 500) as u16).to_le_bytes()).collect();
    let column = [40, 200, 600, 1300][some % 4];
    let sizes: Vec<u8> = (0..layout::IMAGES * 4).map(|i| if i % 3 == 0 { some as u8 } else { 0 }).collect();
    let table = styled || (0..doc.len()).any(|i| doc.node(i).name == b"table");
    let mut links = 0;
    let mut forms = 0;
    let mut last = 0;
    let shown = |b: &[u8]| !b.iter().any(|b| *b < 32 || *b == 127) && std::str::from_utf8(b).is_ok();
    let safe = |u: &[u8]| (u.starts_with(b"https://") || u.starts_with(b"http://")) && !u.iter().any(|b| *b <= 32 || *b >= 127 || *b == b'"' || *b == b'\\');
    let width = column + 16 + some % 300;
    let side = (width - column) / 2;
    let view = css::View { column, width, height: 900, styled, dark: some % 2 == 0 };
    let sheet = b"p { color: red; padding: 1em } .x > * { display: flex }".to_vec();
    let drawing = layout::lay_out(doc, &widths, &sizes, view, &[sheet], b"https://a.com/b/c?d");
    if drawing.moves.len() != drawing.items.len() { return Err("a move is missing".into()); }
    let most = 0x100_0001;
    for block in &drawing.blocks {
        if block.back > most || block.border.iter().any(|(_, c)| *c > most) { return Err("odd color".into()); }
    }
    for item in drawing.items {
        match item {
            layout::Item::Sheet { url } => if !styled || !safe(&url) { return Err("odd sheet".into()); },
            layout::Item::Title { bytes } => if bytes.iter().any(|b| *b < 32 || *b == 127) { return Err("control in title".into()); },
            layout::Item::Link { url } => {
                links += 1;
                if !(url.starts_with(b"https://") || url.starts_with(b"http://")) { return Err("odd link".into()); }
                if url.iter().any(|b| *b <= 32 || *b >= 127 || *b == b'"' || *b == b'\\') { return Err("link breaks out".into()); }
            }
            layout::Item::Text { link, x, y, bytes, size, color, .. } => {
                if color > most || size > 200 { return Err("odd color or size".into()); }
                if bytes.is_empty() || bytes.iter().any(|b| *b < 32 || *b == 127) { return Err("bad text".into()); }
                if std::str::from_utf8(&bytes).is_err() { return Err("text isn't UTF-8".into()); }
                if link > links { return Err("link from nowhere".into()); }
                if size == 0 || (y < last && !table) { return Err("text goes up".into()); }
                if !table && column >= 600 && x > side + column + 40 && doc.len() < 60 { return Err(format!("text at {} of {}", x, column)); }
                last = y;
            }
            layout::Item::Image { url, .. } => if !safe(&url) { return Err("odd image".into()); },
            layout::Item::Form { url, .. } => { forms += 1; if !safe(&url) { return Err("odd form".into()); } }
            layout::Item::Field { form, name, value, label, .. } => {
                if form > forms || !shown(&name) || !shown(&value) || !shown(&label) { return Err("bad field".into()); }
            }
            layout::Item::Choice { value, label, .. } => if !shown(&value) || !shown(&label) { return Err("bad choice".into()); },
            _ => {}
        }
    }
    Ok(())
}

fn main() {
    panic::set_hook(Box::new(|_| {}));
    let seeds: u64 = std::env::args().nth(1).map(|s| s.parse().unwrap()).unwrap_or(200000);
    let mut r = Rng(0x9e3779b97f4a7c15);
    let mut bad = 0;
    for k in 0..seeds {
        let input = gen(&mut r);
        let res = panic::catch_unwind(|| check(&input));
        let msg = match res { Ok(Ok(())) => continue, Ok(Err(m)) => m, Err(_) => "PANIC".to_string() };
        bad += 1;
        if bad <= 8 { eprintln!("case {}: {} input={:?}", k, msg, String::from_utf8_lossy(&input)); }
    }
    // fixed adversarial cases
    let mut fixed: Vec<Vec<u8>> = vec![
        b"".to_vec(), b"<".to_vec(), b"&".to_vec(), b"<!--".to_vec(), b"<!".to_vec(), b"</".to_vec(), b"<a".to_vec(),
        b"<script>".to_vec(), b"<script></scr".to_vec(), b"<script>a</script".to_vec(), b"\0".to_vec(), b"\xff".to_vec(),
    ];
    fixed.push(b"<div>".repeat(200000));
    // Unmatched end tags under deep nesting: each scans up to REACH of the stack.
    let mut deep = b"<b>".repeat(1_000_000); deep.extend(b"</i>".repeat(1_000_000)); fixed.push(deep);
    fixed.push(b"a b ".repeat(2_000_000));
    fixed.push(b"<table><tr><td>".repeat(200_000));
    fixed.push(b"<table>".iter().copied().chain(b"<td colspan=200 rowspan=9>a".repeat(300_000)).collect());
    fixed.push(b"<table>".iter().copied().chain(b"<tr><td>a<td>1".repeat(300_000)).collect());
    fixed.push(b"<button><select><option>".repeat(200_000));
    fixed.push(b"<img src=a style='x' hidden=".repeat(200_000));
    // Style sheets that ask for a lot of work.
    let page = |css: Vec<u8>, body: Vec<u8>| [b"<style>".to_vec(), css, b"</style>".to_vec(), body].concat();
    fixed.push(page(b"* * * * * * * * b { color: red } ".repeat(5_000), b"<div>".repeat(5_000)));
    fixed.push(page(b"div ~ div ~ div ~ div ~ p { color: red } ".repeat(5_000), b"<div></div>".repeat(100_000)));
    fixed.push(page([b":not(".repeat(300_000), b"b".to_vec(), b")".repeat(300_000), b"{color:red}".to_vec()].concat(), b"<p>a".repeat(1000)));
    fixed.push(page(b"b{".repeat(1_000_000), b"<b>a".to_vec()));
    fixed.push(page(b"a,".repeat(2_000_000), b"<a>a".to_vec()));
    fixed.push(page(b"@media (".repeat(500_000), b"<a>a".to_vec()));
    fixed.push(page(b"b{color:red;margin:1px}".repeat(100_000), b"<b>a</b>".repeat(20_000)));
    let doubling: Vec<u8> = (0..60).flat_map(|i| format!("--v{}: var(--v{i}) var(--v{i});", i + 1).into_bytes()).collect();
    fixed.push(page([b"b { --v0: xxxxxxxxxxxxxxxx;".to_vec(), doubling, b"color: var(--v60); background: var(--v9) }".to_vec()].concat(), b"<b>a</b>".repeat(100_000)));
    fixed.push(page(b"div { display: flex } p { flex: 1; padding: 1px; border: 1px solid }".to_vec(), b"<div><p>a b c".repeat(50_000)));
    fixed.push(page(b"div { display: grid; grid-template-columns: repeat(200, 1fr) }".to_vec(), [b"<div>".to_vec(), b"<p>a</p>".repeat(300_000)].concat()));
    fixed.push(page(b"b { display: inline-block; padding: 1px }".to_vec(), b"<b>a ".repeat(200_000)));
    fixed.push(page(b"b { background: red; border: 1px solid blue }".to_vec(), b"<b>a</b> ".repeat(500_000)));
    fixed.push(b"<p style='color:red;margin:1px;padding:calc(1px + 1em)'>a".repeat(150_000));
    fixed.push(page([b"b{width:calc(".to_vec(), b"(1px+".repeat(300_000)].concat(), b"<b>a".repeat(1000)));
    for (k, input) in fixed.iter().enumerate() {
        let t = std::time::Instant::now();
        let res = panic::catch_unwind(|| check(input));
        let ms = t.elapsed().as_millis();
        match res { Ok(Ok(())) => {}, Ok(Err(m)) => { bad += 1; eprintln!("fixed {}: {}", k, m) }, Err(_) => { bad += 1; eprintln!("fixed {}: PANIC", k) } }
        if ms > 200 { eprintln!("fixed {} ({} bytes) took {} ms", k, input.len(), ms); }
    }
    println!("{} random + {} fixed inputs, {} failures", seeds, fixed.len(), bad);
    std::process::exit(if bad == 0 { 0 } else { 1 });
}
