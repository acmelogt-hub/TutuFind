"""Prueba bin/tutufind-guiones hablándole como la ventana: python3 -I herramientas/probar_guiones.py (unos 25 s)"""

import re
import select
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

PROGRAM = Path(__file__).resolve().parent.parent / "bin/tutufind-guiones"


class Page:
    """Una página con su JavaScript. `files` son los guiones y datos que la ventana iría a buscar."""

    def __init__(self, html, files=None, url="https://a.com/b/c.html?d=1"):
        self.files, self.said, self.buffer, self.html, self.asked = files or {}, [], b"", "", []
        self.program = subprocess.Popen([PROGRAM], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env={"TUTUFIND_ERRORES": "1"}, bufsize=0)
        self.say("u", url)
        self.say("h", html)

    def say(self, kind, text):
        body = text.encode()
        try:
            self.program.stdin.write(f"{kind} {len(body)}\n".encode() + body)
        except BrokenPipeError:
            pass

    def hear(self, seconds=0.4):
        """Junta lo que dice hasta que calla."""
        while select.select([self.program.stdout], [], [], seconds)[0]:
            part = self.program.stdout.read(1 << 20)
            if not part:
                break
            self.buffer += part
            while b"\n" in self.buffer[:40]:
                head, rest = self.buffer.split(b"\n", 1)
                kind, size = head.decode().split()
                if len(rest) < int(size):
                    break
                text, self.buffer = rest[: int(size)].decode(), rest[int(size):]
                if kind == "p":
                    self.html = text.split("\n", 1)[1]
                elif kind == "s":
                    first, url = text.split("\n")[:2]
                    self.asked.append(text.split(" ", 1)[1])
                    found = self.files.get(url)
                    self.say("r", f"{first.split()[0]} {200 if found is not None else 0} text/plain\n{found or ''}")
                else:
                    self.said.append((kind, text))
        return self

    def id(self, mark):
        return re.search(rf'<[^>]*{mark}[^>]*tutu-id="(\d+)"', self.html)[1]

    def do(self, kind, mark, rest="", seconds=0.4):
        self.said = []
        self.say(kind, f"{self.id(mark)}\n{rest}")
        return self.hear(seconds)

    @property
    def text(self):
        return re.sub(r"\s+", " ", re.sub(r"<title.*?</title>|<[^>]*>", " ", self.html)).strip()

    def end(self):
        self.program.kill()
        return self.program.wait()


def shows(body, expected, files=None, **more):
    page = Page(body, files, **more).hear()
    got = page.text
    page.end()
    return got == expected or got


def script(code):
    return f"<p id=x>-</p><script>const x = document.getElementById('x'), put = v => {{ x.textContent = v; }}; {code}</script>"


def says(code, expected, **more):
    return lambda: shows(script(code), str(expected), **more)


def clicks():
    page = Page("""<button id=b>0</button><ul id=l></ul><a id=a href=/x>a</a><a id=n href=/y onclick="return false">n</a>
        <script>let n = 0; b.onclick = () => { b.textContent = ++n; l.insertAdjacentHTML('beforeend', `<li>${n}`); };
        var b = document.querySelector('#b'), l = document.querySelector('#l')</script>""".replace("b.onclick", "document.querySelector('#b').onclick")).hear()
    page.do("k", "id=.b"); page.do("k", "id=.b")
    first = "2" in page.text and page.html.count("<li") == 2
    page.do("k", "id=.a")
    second = page.said == [("i", "/x")]
    page.do("k", "id=.n")
    third = page.said == []
    page.end()
    return first and second and third or (first, second, third)


def forms():
    page = Page("""<form id=f action=/s method=post><input id=t name=t><input id=c type=checkbox name=c><select id=o name=o><option>u<option>d</select>
        <textarea id=m>a\nb</textarea><button id=b>ir</button></form><p id=e></p><script>const $ = i => document.getElementById(i);
        $('t').addEventListener('input', () => { $('e').textContent = $('t').value.toUpperCase(); });
        $('o').onchange = () => { $('e').textContent = $('o').value; };
        $('f').onsubmit = e => { if (!$('c').checked) { e.preventDefault(); $('e').textContent = 'falta'; } };</script>""").hear()
    steps = ["\na\nb</textarea>" in page.html]
    steps.append("ÑU" in page.do("v", "id=.t", "ñu").text)
    steps.append(" d " in page.do("v", "id=.o", "d").text + " " and 'value="d" selected' in page.html)
    page.do("k", "id=.b"); steps.append("falta" in page.text and page.said == [])
    page.do("k", "id=.c"); steps.append(" checked" in page.html)
    page.do("n", "id=.t"); steps.append([k for k, _ in page.said] == ["e"])
    page.end()
    return all(steps) or steps


def survives(code, seconds=9):
    """Lo malo se corta solo, y lo que sigue corre igual."""
    def run():
        page = Page(f"<p id=x>-</p><script>{code}</script><script>document.getElementById('x').textContent = 'sigo'</script>").hear(seconds)
        got, _ = page.text, page.end()
        return "sigo" in got or got
    return run


def dies(code):
    """O se queda sin memoria: la ventana sigue con la última página, y nunca recibe más de lo que acepta."""
    def run():
        page = Page(f"<p id=x>-</p><script>{code}</script><script>document.getElementById('x').textContent = 'sigo'</script>").hear(9)
        fits = len(page.buffer) < 30_000_000
        page.end()
        return fits
    return run


CASES = {
    "escribe en la página": says("put('hola & <b>')", "hola &amp; &lt;b&gt;"),
    "document.write": lambda: shows("a <script>document.write('<b>b</b> ')</script>c", "a b c"),
    "guiones de afuera, en orden": lambda: shows("<p id=x></p><script src=1.js></script><script>f('b')</script><script defer src=3.js></script><script>f('c')</script>", "abcd",
        {"1.js": "function f(s) { document.getElementById('x').textContent += s } f('a')", "3.js": "f('d')"}),
    "un guion que falta no frena": lambda: shows("<p id=x>-</p><script src=no.js></script><script>document.getElementById('x').textContent='ok'</script>", "ok"),
    "un error no frena": lambda: shows("<p id=x>-</p><script>nada.nada()</script><script>document.getElementById('x').textContent='ok'</script>", "ok"),
    "módulo sin importar nada": lambda: shows("<p id=x>-</p><script type=module>document.getElementById('x').textContent=typeof this</script>", "undefined"),
    "nomodule": lambda: shows("<p id=x>-</p><script type=module>document.getElementById('x').textContent='m'</script><script nomodule>document.getElementById('x').textContent='n'</script>", "n"),
    "guiones que agregan guiones": lambda: shows("<p id=x>-</p><script>const s = document.createElement('script'); s.src='1.js'; s.onload = () => { document.getElementById('x').textContent += '!' }; document.head.appendChild(s)</script>", "z!", {"1.js": "document.getElementById('x').textContent='z'"}),
    "relojes y promesas": says("setTimeout(() => Promise.resolve(3).then(put), 50)", 3),
    "DOMContentLoaded y load": says("let s = ''; document.addEventListener('DOMContentLoaded', () => { s += 'd'; }); window.onload = () => put(s + 'l')", "dl"),
    "selectores": says("""x.innerHTML = '<div class="a b"><i data-k="v">1</i><i>2</i><i id=z>3</i></div>'; const q = s => x.querySelectorAll(s).length;
        put([q('i'), q('.a > i'), q('div.b i:not(#z)'), q('[data-k=v] ~ i'), q('i + i'), q('i:nth-child(odd)'), q('b, i:last-child'), q('[data-k^="v"]')].join())""", "3,3,2,2,2,2,1,1"),
    "clases y estilo": says("x.classList.add('u', 'd'); x.classList.toggle('u'); x.style.backgroundColor = 'red'; put(x.className + x.getAttribute('style') + x.style.backgroundColor)", "dbackground-color: redred"),
    "burbujeo y captura": says("""let s = ''; x.innerHTML = '<i><b></b></i>'; const b = x.querySelector('b'), h = c => () => { s += c; };
        x.addEventListener('click', h('1'), true); x.addEventListener('click', h('4')); b.addEventListener('click', h('2')); b.parentNode.addEventListener('click', e => { s += '3'; }); b.click(); put(s)""", "1234"),
    "dirección": says("put(location.href + new URL('../z?q=ñ', location).href + location.pathname)", "https://a.com/b/c.html?d=1https://a.com/z?q=ñ/b/c.html"),
    "fetch": says("fetch('/d.json').then(r => r.json()).then(d => put(d.a))", 7, files={"/d.json": '{"a": 7}'}),
    "fetch que falla": says("fetch('https://otro.com/').catch(e => put(e.name))", "TypeError"),
    "XMLHttpRequest": says("const r = new XMLHttpRequest(); r.onload = () => put(r.status + r.responseText); r.open('GET', '/d'); r.send()", "200si", files={"/d": "si"}),
    "sin cookies a la vista": says("document.cookie = 'a=b'; put('[' + document.cookie + ']')", "[]"),
    "sin archivos ni programas": says("put([typeof std, typeof os, typeof require, typeof process, typeof __decir, typeof __correr].join())", ",".join(["undefined"] * 6)),
    "toques": clicks,
    "formularios": forms,
    "un guion infinito se corta": survives("for (;;);"),
    "una promesa infinita se corta": survives("(async () => { for (;;) await 0; })()"),
    "una expresión regular que explota se corta": survives("/^(a+)+$/.test('a'.repeat(40) + 'b')"),
    "recursión sin fin": survives("(function f() { f(); })()", 1),
    "memoria sin fin": dies("const l = []; for (;;) l.push(new Uint8Array(1e7))"),
    "página sin fin": dies("for (;;) document.body.append('x'.repeat(1e6))"),
}

def check(case):
    name, run = case
    start = time.time()
    try:
        got = run()
    except Exception as error:
        got = repr(error)
    print(f"{'ok   ' if got is True else 'FALLA'} {time.time() - start:4.1f}s {name}{'' if got is True else f': {got!r}'}", flush=True)
    return got is True


with ThreadPoolExecutor(4) as pool:
    results = list(pool.map(check, CASES.items()))
sys.exit(not all(results))
