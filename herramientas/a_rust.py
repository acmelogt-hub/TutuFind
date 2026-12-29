"""Turns Rattle .rt files into one plain Rust file, to test their code with rustc.

    python3 -I a_rust.py src/main.rt -o /tmp/x/main.rs     # a crate: `mod x;` gets x.rt inlined
    python3 -I a_rust.py src/tokens.rt -o /tmp/x/tokens.rs # one module

It drops what only Rattle has: the clauses between a function's signature and its body (requires,
ensures, total_if, panics_only_if, canceled, always, spec, with or without a name or `*`),
Rattle's attributes (#[total], #[never_panics], #[unconfined], #[partial], #![targets(..)],
#![dialect(..)], ..), `Drop` in derives and bounds, `ghost .. { .. };` items and fields,
`prove! { .. };`, and `impl Model for ..` blocks with their `use ..::marker::Model;`.

It does not touch closures' clauses, `level` generics or library calls that Rust's std lacks.
"""

import argparse
import re
import sys
from pathlib import Path

RATTLE_ATTRIBUTES = {
    "total", "never_panics", "unconfined", "partial", "targets", "dialect", "tactic", "may_dangle",
}
CLAUSES = {"requires", "ensures", "total_if", "panics_only_if", "canceled", "always", "spec"}
WORD = re.compile(r"[A-Za-z_][A-Za-z0-9_]*")
MODEL_IMPL = re.compile(r"impl\s*(<[^{}]*?>)?\s*Model\s+for\b")
MODEL_USE = re.compile(r"use\s+(core|std)::marker::Model\s*;")


def literal_end(src, i):
    """If a comment or a literal starts at i, returns where it ends. Otherwise returns None."""
    n = len(src)
    if src.startswith("//", i):
        j = src.find("\n", i)
        return n if j < 0 else j
    if src.startswith("/*", i):
        depth, j = 0, i
        while j < n:
            if src.startswith("/*", j):
                depth, j = depth + 1, j + 2
            elif src.startswith("*/", j):
                depth, j = depth - 1, j + 2
                if depth == 0:
                    return j
            else:
                j += 1
        return n
    raw = re.match(r"b?r(#*)\"", src[i:i + 300])
    if raw and (i == 0 or not (src[i - 1].isalnum() or src[i - 1] == "_")):
        close = '"' + raw.group(1)
        j = src.find(close, i + raw.end())
        return n if j < 0 else j + len(close)
    start = i + 1 if src.startswith('b"', i) or src.startswith("b'", i) else i
    if start != i and i > 0 and (src[i - 1].isalnum() or src[i - 1] == "_"):
        return None
    if src[start:start + 1] == '"':
        j = start + 1
        while j < n and src[j] != '"':
            j += 2 if src[j] == "\\" else 1
        return min(j + 1, n)
    if src[start:start + 1] == "'":
        if src[start + 1:start + 2] == "\\":
            j = start + 2
            while j < n and src[j] != "'":
                j += 2 if src[j] == "\\" else 1
            return min(j + 1, n)
        if src[start + 2:start + 3] == "'":
            return start + 3
        return None  # a lifetime
    return None


def balanced(src, i, open_char, close_char):
    """Returns the index after the bracket that closes the one at i."""
    depth, j, n = 0, i, len(src)
    while j < n:
        end = literal_end(src, j)
        if end is not None:
            j = end
            continue
        if src[j] == open_char:
            depth += 1
        elif src[j] == close_char:
            depth -= 1
            if depth == 0:
                return j + 1
        j += 1
    raise SystemExit(f"a_rust: unclosed {open_char!r} at offset {i}")


def skip_space(src, i):
    while i < len(src):
        if src[i].isspace():
            i += 1
            continue
        end = literal_end(src, i)
        if end is not None and src.startswith(("//", "/*"), i):
            i = end
            continue
        break
    return i


def braced_after(src, i, allow_name, separators=""):
    """Matches `[*] [name] [sep] { .. }` at i, and returns the index after the `}`, or None."""
    j = i
    if src[j:j + 1] == "*":
        j += 1
    j = skip_space(src, j)
    if allow_name:
        name = WORD.match(src, j)
        if name:
            k = skip_space(src, name.end())
            if src[k:k + 1] in separators and src[k:k + 1]:
                k = skip_space(src, k + 1)
            if src[k:k + 1] == "{":
                return balanced(src, k, "{", "}")
    if src[j:j + 1] == "{":
        return balanced(src, j, "{", "}")
    return None


class Stripper:
    def __init__(self, src):
        self.src = src
        self.out = []

    def drop(self, start, end):
        """Drops src[start:end], and its line too if nothing else is on it."""
        tail = "".join(self.out[-200:])
        line_start = tail.rfind("\n")
        before = tail[line_start + 1:] if line_start >= 0 else tail
        rest = re.match(r"[ \t]*(\n|$)", self.src[end:])
        if before.strip() == "" and rest and line_start >= 0:
            text = "".join(self.out)
            self.out = [text[:len(text) - len(before)]]
            return end + rest.end()
        return end

    def attribute(self, i):
        inner = 3 if self.src.startswith("#![", i) else 2
        end = balanced(self.src, i + inner - 1, "[", "]")
        body = self.src[i + inner:end - 1].strip()
        name = WORD.match(body)
        name = name.group(0) if name else ""
        if name in RATTLE_ATTRIBUTES:
            return self.drop(i, end)
        if name == "derive":
            items = [x.strip() for x in body[body.find("(") + 1:body.rfind(")")].split(",")]
            kept = [x for x in items if x and x != "Drop"]
            if not kept:
                return self.drop(i, end)
            self.out.append(self.src[i:i + inner] + "derive(" + ", ".join(kept) + ")]")
            return end
        self.out.append(self.src[i:end])
        return end

    def signature(self, i):
        """Copies a function's signature from after `fn`, dropping its clauses."""
        src = self.src
        while i < len(src) and src[i] not in "({;}":
            i = self.copy_one(i)
        if src[i:i + 1] == "(":
            end = balanced(src, i, "(", ")")
            self.out.append(src[i:end])
            i = end
        while i < len(src) and src[i] not in "{;}":
            word = WORD.match(src, i)
            if word and (word.group(0) in CLAUSES or word.group(0) == "ghost"):
                end = braced_after(src, word.end(), allow_name=True, separators=":")
                if end is not None:
                    i = self.drop(i, end)
                    continue
            i = self.copy_one(i)
        return i

    def copy_one(self, i):
        end = literal_end(self.src, i)
        if end is None:
            word = WORD.match(self.src, i)
            end = word.end() if word else i + 1
        self.out.append(self.src[i:end])
        return end

    def run(self):
        src, i = self.src, 0
        while i < len(src):
            end = literal_end(src, i)
            if end is not None:
                self.out.append(src[i:end])
                i = end
                continue
            if src.startswith("#[", i) or src.startswith("#![", i):
                i = self.attribute(i)
                continue
            word = WORD.match(src, i)
            if not word:
                self.out.append(src[i])
                i += 1
                continue
            w = word.group(0)
            if w == "ghost":
                end = braced_after(src, word.end(), allow_name=True, separators=":=")
                if end is not None:
                    end = skip_space(src, end)
                    if src[end:end + 1] in (";", ","):
                        end += 1
                    i = self.drop(i, end)
                    continue
            if w == "prove" and src.startswith("!", word.end()):
                end = braced_after(src, word.end() + 1, allow_name=False)
                if end is not None:
                    end = skip_space(src, end)
                    if src[end:end + 1] == ";":
                        end += 1
                    i = self.drop(i, end)
                    continue
            if w == "impl" and MODEL_IMPL.match(src, i):
                body = src.find("{", i)
                i = self.drop(i, balanced(src, body, "{", "}"))
                continue
            if w == "use" and MODEL_USE.match(src, i):
                i = self.drop(i, MODEL_USE.match(src, i).end())
                continue
            self.out.append(w)
            i = word.end()
            if w == "fn":
                i = self.signature(i)
        text = "".join(self.out)
        text = re.sub(r"\s*\+\s*Drop\b", "", text)
        text = re.sub(r":\s*Drop\s*\+\s*", ": ", text)
        text = re.sub(r"(\b[A-Z]\w*)\s*:\s*Drop\b\s*(?=[,>{]|where\b)", r"\1", text)
        return text


MOD_LINE = re.compile(r"^([ \t]*)((?:pub(?:\([^)]*\))?\s+)?)mod\s+([A-Za-z_]\w*)\s*;", re.M)


def convert(path, as_root):
    text = Stripper(path.read_text(encoding="utf-8")).run()
    children = path.parent if as_root else path.parent / path.stem

    def inline(match):
        indent, visibility, name = match.groups()
        for candidate in (children / f"{name}.rt", children / name / "mod.rt", children / f"{name}.rs"):
            if candidate.exists():
                body = convert(candidate, candidate.name == "mod.rt")
                body = "\n".join((indent + "    " + line) if line else line for line in body.splitlines())
                return f"{indent}{visibility}mod {name} {{\n{body}\n{indent}}}"
        raise SystemExit(f"a_rust: no file for `mod {name};` beside {path}")

    return MOD_LINE.sub(inline, text)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("source", type=Path, help="a .rt file; main.rt or lib.rt inline their modules")
    parser.add_argument("-o", "--output", type=Path, help="where to write, or standard output")
    args = parser.parse_args()
    as_root = args.source.stem in ("main", "lib", "mod")
    text = f"// Made by a_rust.py from {args.source.name}. Don't edit.\n" + convert(args.source, as_root)
    if args.output:
        args.output.write_text(text, encoding="utf-8")
    else:
        sys.stdout.write(text)


if __name__ == "__main__":
    main()
