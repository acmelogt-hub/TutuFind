// Tests of src/tree.rt, run as plain Rust:
//
//   mkdir -p /tmp/tree_test && cd /tmp/tree_test
//   python3 -I RUTA/herramientas/a_rust.py RUTA/src/tree.rt -o tree.rs
//   cp RUTA/herramientas/tests_tree.rs . && rustc --edition 2021 --test tests_tree.rs -o tests_tree && ./tests_tree
//
// `tokens` is a stub with the enum of INTERFACES.md, so these tests don't depend on the tokenizer.

#![allow(dead_code)]

mod tokens {
    pub enum Token {
        Start { name: Vec<u8>, attributes: Vec<u8> },
        End { name: Vec<u8> },
        Text { bytes: Vec<u8> },
    }

    pub fn same(name: &[u8], other: &[u8]) -> bool {
        name == other
    }
}

#[path = "tree.rs"]
mod tree;

use tokens::Token;
use tree::{build, Document};

fn start(name: &str) -> Token {
    Token::Start { name: name.as_bytes().to_vec(), attributes: Vec::new() }
}

fn end(name: &str) -> Token {
    Token::End { name: name.as_bytes().to_vec() }
}

fn text(bytes: &str) -> Token {
    Token::Text { bytes: bytes.as_bytes().to_vec() }
}

/// The tree as nested text: `div(p("hi"))`, with the root's children at the top.
fn show(doc: &Document) -> String {
    fn at(doc: &Document, i: usize, out: &mut String) {
        let node = doc.node(i);
        if node.name.is_empty() {
            out.push_str(&format!("{:?}", String::from_utf8_lossy(&node.text)));
        } else {
            out.push_str(&String::from_utf8_lossy(&node.name));
        }
        if !node.children.is_empty() {
            out.push('(');
            for (k, &c) in node.children.iter().enumerate() {
                if k > 0 {
                    out.push(' ');
                }
                at(doc, c, out);
            }
            out.push(')');
        }
    }
    let mut out = String::new();
    let root = doc.node(0);
    for (k, &c) in root.children.iter().enumerate() {
        if k > 0 {
            out.push(' ');
        }
        at(doc, c, &mut out);
    }
    out
}

/// The invariant that the proofs claim, and that the tree is a tree: each node but the root is
/// some node's child exactly once.
fn check(doc: &Document) {
    let n = doc.len();
    assert!(n > 0);
    let root = doc.node(0);
    assert!(root.name.is_empty() && root.text.is_empty());
    let mut seen = vec![0usize; n];
    for i in 0..n {
        let node = doc.node(i);
        assert!(node.name.is_empty() || node.text.is_empty(), "node {i} has both a name and text");
        if node.name.is_empty() && i > 0 {
            assert!(node.children.is_empty(), "text node {i} has children");
            assert!(!node.text.is_empty(), "text node {i} is empty");
        }
        for &c in &node.children {
            assert!(i < c, "child {c} of {i} isn't after it");
            assert!(c < n, "child {c} of {i} is out of bounds");
            seen[c] += 1;
        }
    }
    assert_eq!(seen[0], 0);
    for (c, &times) in seen.iter().enumerate().skip(1) {
        assert_eq!(times, 1, "node {c} is a child {times} times");
    }
}

fn tree(tokens: &[Token]) -> String {
    let doc = build(tokens);
    check(&doc);
    show(&doc)
}

#[test]
fn empty() {
    let doc = build(&[]);
    check(&doc);
    assert_eq!(doc.len(), 1);
}

#[test]
fn nesting() {
    let tokens = [start("html"), start("body"), start("p"), text("hi"), end("p"), end("body"), end("html")];
    assert_eq!(tree(&tokens), r#"html(body(p("hi")))"#);
}

#[test]
fn siblings() {
    let tokens = [start("ul"), start("li"), text("a"), end("li"), start("li"), text("b"), end("li"), end("ul"), text("c")];
    assert_eq!(tree(&tokens), r#"ul(li("a") li("b")) "c""#);
}

#[test]
fn void_elements() {
    let tokens = [start("p"), text("a"), start("br"), text("b"), start("img"), start("hr"), end("p"), text("c")];
    assert_eq!(tree(&tokens), r#"p("a" br "b" img) hr "c""#);
}

#[test]
fn every_void_element() {
    for name in ["area", "base", "br", "col", "embed", "hr", "img", "input", "link", "meta", "source", "track", "wbr"] {
        let tokens = [start(name), text("x")];
        assert_eq!(tree(&tokens), format!(r#"{name} "x""#));
    }
    let tokens = [start("brr"), text("x")];
    assert_eq!(tree(&tokens), r#"brr("x")"#);
}

#[test]
fn stray_end_tag() {
    let tokens = [end("b"), start("p"), end("i"), text("x"), end("p"), end("p"), text("y")];
    assert_eq!(tree(&tokens), r#"p("x") "y""#);
}

#[test]
fn end_tag_of_a_void_element() {
    let tokens = [start("p"), start("br"), end("br"), text("x"), end("p")];
    assert_eq!(tree(&tokens), r#"p(br "x")"#);
}

#[test]
fn mismatched_end_closes_several() {
    let tokens = [start("div"), start("p"), start("b"), text("x"), end("div"), text("y")];
    assert_eq!(tree(&tokens), r#"div(p(b("x"))) "y""#);
}

#[test]
fn end_closes_the_nearest() {
    let tokens = [start("div"), start("div"), text("a"), end("div"), text("b"), end("div"), text("c")];
    assert_eq!(tree(&tokens), r#"div(div("a") "b") "c""#);
}

#[test]
fn unclosed_at_the_end() {
    let tokens = [start("html"), start("body"), start("div"), text("x"), start("p"), text("y")];
    assert_eq!(tree(&tokens), r#"html(body(div("x" p("y"))))"#);
}

#[test]
fn names_and_text_are_copied() {
    let tokens = [start("a"), text("one & two"), end("a")];
    let doc = build(&tokens);
    check(&doc);
    assert_eq!(doc.len(), 3);
    assert_eq!(doc.node(1).name, b"a");
    assert!(doc.node(1).text.is_empty());
    assert!(doc.node(2).name.is_empty());
    assert_eq!(doc.node(2).text, b"one & two");
}

/// Random tokens from a few names, with many mismatches.
#[test]
fn invariant_on_random_tokens() {
    let names = ["div", "p", "b", "br", "img", "li", "ul"];
    let mut state: u64 = 0x2545_f491_4f6c_dd1d;
    let mut next = |below: u64| {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        state % below
    };
    let mut nodes = 0;
    for _ in 0..3000 {
        let count = next(60) as usize;
        let mut tokens = Vec::new();
        for _ in 0..count {
            let name = names[next(names.len() as u64) as usize];
            tokens.push(match next(10) {
                0..=3 => start(name),
                4 => start(name),
                5..=7 => end(name),
                _ => text("t"),
            });
        }
        let doc = build(&tokens);
        check(&doc);
        let made = tokens.iter().filter(|t| !matches!(t, Token::End { .. })).count();
        assert_eq!(doc.len(), made + 1);
        nodes += doc.len();
    }
    assert!(nodes > 3000 * 10);
}

/// A deep page doesn't recurse in `build`.
#[test]
fn deep_nesting() {
    let mut tokens = Vec::new();
    for _ in 0..200_000 {
        tokens.push(start("div"));
    }
    tokens.push(text("x"));
    let doc = build(&tokens);
    assert_eq!(doc.len(), 200_002);
    for i in 0..doc.len() - 1 {
        assert_eq!(doc.node(i).children, vec![i + 1]);
    }
}

#[test]
fn a_list_element_ends_the_one_before() {
    // <ol><li>..<ul><li></ul><li></ol>
    let doc = build(&[start("ol"), start("li"), start("ul"), start("li"), Token::End { name: b"ul".to_vec() }, start("li")]);
    let names: Vec<_> = doc.node(1).children.iter().map(|&c| doc.node(c).name.clone()).collect();
    assert_eq!(names, [b"li".to_vec(), b"li".to_vec()]);
}

#[test]
fn a_block_ends_an_open_paragraph() {
    let doc = build(&[start("p"), start("b"), start("p"), start("div")]);
    assert_eq!(doc.node(0).children, [1, 3, 4]);
    // But not one outside the table, or the button, where it is.
    let doc = build(&[start("p"), start("button"), start("div")]);
    assert_eq!(doc.node(0).children, [1]);
}
