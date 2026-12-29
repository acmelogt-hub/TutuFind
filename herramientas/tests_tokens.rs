// Tests for src/tokens.rt, run with plain rustc on the output of a_rust.py:
//
//   mkdir -p /tmp/tt && cp herramientas/tests_tokens.rs /tmp/tt/
//   for m in chars tokens; do python3 -I herramientas/a_rust.py src/$m.rt -o /tmp/tt/$m.rs; done
//   rustc --edition 2021 --test /tmp/tt/tests_tokens.rs -o /tmp/tt/tests_tokens && /tmp/tt/tests_tokens

#[allow(dead_code)]
mod chars;
#[allow(dead_code)]
mod tokens;

use tokens::{attribute, tokenize, Token};

fn show(input: &str) -> Vec<String> {
    let mut shown = Vec::new();
    for token in tokenize(input.as_bytes()) {
        shown.push(match token {
            Token::Start { name, .. } => format!("<{}>", String::from_utf8(name).unwrap()),
            Token::End { name } => format!("</{}>", String::from_utf8(name).unwrap()),
            Token::Text { bytes } => String::from_utf8(bytes).unwrap(),
        });
    }
    shown
}

fn holds_contract(input: &[u8]) {
    for token in tokenize(input) {
        match token {
            Token::Start { name, .. } | Token::End { name } => {
                assert!(!name.is_empty());
                assert!(name.iter().all(|b| b.is_ascii_lowercase() || b.is_ascii_digit() || *b == b'-'));
            }
            Token::Text { bytes } => assert!(!bytes.is_empty()),
        }
    }
}

#[test]
fn empty_input() {
    assert!(show("").is_empty());
}

#[test]
fn plain_text() {
    assert_eq!(show("hola mundo"), ["hola mundo"]);
}

#[test]
fn tags_and_text() {
    assert_eq!(show("<p>Hola <b>mundo</b></p>"), ["<p>", "Hola ", "<b>", "mundo", "</b>", "</p>"]);
}

#[test]
fn attributes_are_dropped() {
    assert_eq!(
        show(r#"<a href="x.html" class='c' hidden data-x=1>y</a>"#),
        ["<a>", "y", "</a>"]
    );
}

#[test]
fn quoted_values_may_hold_a_bracket() {
    assert_eq!(show(r#"<a title="1 > 0" alt='<b>'>x</a>"#), ["<a>", "x", "</a>"]);
}

#[test]
fn uppercase_names_become_lowercase() {
    assert_eq!(show("<DIV Class=X>a</Div>"), ["<div>", "a", "</div>"]);
}

#[test]
fn names_with_digits_and_dashes() {
    assert_eq!(show("<h1>t</h1><my-tag/>"), ["<h1>", "t", "</h1>", "<my-tag>"]);
}

#[test]
fn self_closing() {
    assert_eq!(show("a<br/>b<BR />c<img src=\"x\"/>"), ["a", "<br>", "b", "<br>", "c", "<img>"]);
    assert_eq!(show("<br>"), ["<br>"]);
    assert_eq!(show(r#"<a href="/">"#), ["<a>"]);
}

#[test]
fn a_quote_starts_a_value_only_after_equals() {
    assert_eq!(show("<p class=it's>a</p>b"), ["<p>", "a", "</p>", "b"]);
    assert_eq!(show("<p a=b\"c d>e"), ["<p>", "e"]);
    assert_eq!(show("<a b = \"x>y\" c='>'>z</a>"), ["<a>", "z", "</a>"]);
}

#[test]
fn raw_text_elements_do_not_close_themselves() {
    assert_eq!(show("<script/>x</script>y"), ["<script>", "x", "</script>", "y"]);
    assert_eq!(show("<p/>"), ["<p>"]);
}

#[test]
fn abrupt_empty_comments() {
    assert_eq!(show("a<!-->b<!--->c"), ["a", "b", "c"]);
}

#[test]
fn comments_are_dropped() {
    assert_eq!(show("a<!-- <p>no</p> -->b"), ["a", "b"]);
    assert_eq!(show("a<!-- sin cerrar <p>"), ["a"]);
}

#[test]
fn doctype_and_processing_instructions_are_dropped() {
    assert_eq!(show("<!DOCTYPE html><?xml version=\"1.0\"?><html>"), ["<html>"]);
}

#[test]
fn script_text_is_raw() {
    assert_eq!(
        show("<script>if (a < b) document.write(\"<b>&amp;</b>\")</script>x"),
        ["<script>", "if (a < b) document.write(\"<b>&amp;</b>\")", "</script>", "x"]
    );
}

#[test]
fn style_text_is_raw_and_ends_ignoring_case() {
    assert_eq!(show("<STYLE>p > a {}</Style>"), ["<style>", "p > a {}", "</style>"]);
}

#[test]
fn script_without_end_keeps_the_rest() {
    assert_eq!(show("<script>a<b>"), ["<script>", "a<b>"]);
    assert_eq!(show("<script></script>"), ["<script>", "</script>"]);
}

#[test]
fn entities_are_decoded() {
    assert_eq!(
        show("a &amp; &lt;b&gt; &quot;c&quot; &#39;d&#39; e&nbsp;f"),
        ["a & <b> \"c\" 'd' e\u{a0}f"]
    );
}

#[test]
fn unknown_entities_stay() {
    assert_eq!(show("AT&T &nada; &amp"), ["AT&T &nada; &amp"]);
}

#[test]
fn a_lone_bracket_is_text() {
    assert_eq!(show("1 < 2 <3 </ x <"), ["1 < 2 <3 </ x <"]);
}

#[test]
fn unterminated_tag_at_end_is_dropped() {
    assert_eq!(show("texto <a href=\"x"), ["texto "]);
    assert_eq!(show("texto </p"), ["texto "]);
    assert_eq!(show("<"), ["<"]);
}

#[test]
fn page_from_examples() {
    let page = "<HTML>\n<BODY>\n<!-- c <p>x</p> -->\n<P CLASS=\"x\">Uno &amp; dos\n<ul><li>uno<li>dos</ul>\n</BODY>";
    assert_eq!(
        show(page),
        [
            "<html>", "\n", "<body>", "\n", "\n", "<p>", "Uno & dos\n", "<ul>", "<li>", "uno", "<li>", "dos",
            "</ul>", "\n", "</body>",
        ]
    );
}

#[test]
fn contract_holds_on_odd_inputs() {
    let inputs: [&[u8]; 9] = [
        b"",
        b"<",
        b"&",
        b"<<<>>>",
        b"</>",
        b"<a<b>",
        b"<A-B9 x='>'/>",
        b"\xff<\xfe>&#39",
        b"<script>",
    ];
    for input in inputs {
        holds_contract(input);
    }
    let mut every_byte = Vec::new();
    for b in 0..=255u8 {
        every_byte.push(b);
        every_byte.push(b'<');
        every_byte.push(b);
    }
    holds_contract(&every_byte);
}

#[test]
fn values_of_links_and_images() {
    let value = |page: &str| match tokenize(page.as_bytes()).remove(0) {
        Token::Start { name, attributes, .. } => {
            let wanted: &[u8] = if name == b"img" { b"alt" } else { b"href" };
            attribute(&attributes, wanted).map_or("-".into(), |v| String::from_utf8(v).unwrap())
        }
        _ => panic!("no tag"),
    };
    assert_eq!(value("<a href=x>"), "x");
    assert_eq!(value("<a class='a href=no' HREF = \"a?b=1&amp;c>d\" id=z>"), "a?b=1&c>d");
    assert_eq!(value("<a data-href=no href='s&iacute;'>"), "sí");
    assert_eq!(value("<a/href=/x/y>"), "/x/y");
    assert_eq!(value("<a href>"), "");
    assert_eq!(value("<img src=a.png alt='una foto'/>"), "una foto");
    assert_eq!(value("<p id=x>"), "-");
}
