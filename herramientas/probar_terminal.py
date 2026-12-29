#!/usr/bin/env python3
# Prueba tutufind-terminal como la usaría una persona: le manda teclas y mouse por una terminal simulada, y mira qué
# quedó escrito en la pantalla. No abre ninguna ventana ni toca los datos del usuario.
import base64, fcntl, http.server, os, pty, re, select, shutil, signal, struct, subprocess, sys, tempfile, termios, threading, time, zlib

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PROG = os.environ.get('TUTUFIND_PROG', RAIZ + '/bin/tutufind-terminal')
F, C = 30, 100
bien = mal = 0
recibido = []

def png(w, h, rgb):
    def parte(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    return b'\x89PNG\r\n\x1a\n' + parte(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + parte(b'IDAT', zlib.compress((b'\0' + bytes(rgb) * w) * h)) + parte(b'IEND', b'')

PAGINAS = {
    '/': '<title>Portada</title><h1>Hola terminal</h1><p>Un párrafo con <a href="/dos">un enlace</a> y <b>negrita</b>.</p><ul><li>uno<li>dos<li>tres</ul>'
         '<p>日本語 y ñandú</p><img src="/foto.png" width=160 height=80><p>después de la foto</p>',
    '/dos': '<title>Segunda</title><h1>Página dos</h1><p>Llegaste.</p><a href="/">volver</a>',
    '/larga': '<title>Larga</title>' + ''.join(f'<p>renglón número {i}</p>' for i in range(200)) + '<p>aguja final</p>',
    '/form': '<title>Formulario</title><form action="/recibe" method="get"><input name="q" placeholder="nombre"><input type="checkbox" name="c" value="si"> acepto '
             '<select name="s"><option value="1">rojo<option value="2">verde<option value="3">azul</select><textarea name="t" rows=3></textarea><input type="submit" value="Mandar"></form>',
    '/js': '<title>Guion</title><p id="p">antes</p><button id="b">tocame</button><script>document.getElementById("b").addEventListener("click",function(){document.getElementById("p").textContent="cambió con el guion"})</script>',
    '/malo': '<title>Malo&#155;31m\x1b]2;robado\x07</title><p>texto\x1b[2Jpeligro&#27;[31m&#155;2J fin</p>',
    '/vacia': '',
}
class Sitio(http.server.BaseHTTPRequestHandler):
    def do_GET(self):
        ruta = self.path.split('?')[0]
        recibido.append(self.path)
        tipo, extra = 'text/html; charset=utf-8', []
        if ruta == '/foto.png': tipo, b = 'image/png', png(160, 80, (200, 30, 60))
        elif ruta == '/archivo.zip': tipo, b, extra = 'application/zip', b'PK\3\4' + b'x' * 5000, [('Content-Disposition', 'attachment; filename="archivo.zip"')]
        elif ruta == '/recibe': b = b'<title>Recibido</title><p>gracias</p>'
        elif ruta in PAGINAS: b = PAGINAS[ruta].encode()
        else: self.send_error(404); return
        self.send_response(200); self.send_header('Content-Type', tipo); self.send_header('Content-Length', str(len(b)))
        for k, v in extra: self.send_header(k, v)
        self.end_headers(); self.wfile.write(b)
    def log_message(self, *a): pass
servidor = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Sitio)
threading.Thread(target=servidor.serve_forever, daemon=True).start()
WEB = f'http://127.0.0.1:{servidor.server_port}'

class Terminal:
    def __init__(self, url='', conf='', fotos='no', f=F, c=C):
        self.casa = tempfile.mkdtemp(prefix='tutufind-terminal-')
        os.makedirs(self.casa + '/.config/tutufind')
        open(self.casa + '/.config/tutufind/tutufind.conf', 'w').write(conf)
        ent = {'PATH': os.environ['PATH'], 'HOME': self.casa, 'TERM': 'xterm-256color', 'COLORTERM': 'truecolor', 'LANG': 'C.UTF-8', 'TUTUFIND_FOTOS': fotos, 'no_proxy': '*', 'ASAN_OPTIONS': 'detect_leaks=0'}
        self.f, self.c, self.crudo, self.resto, self.pant, self.titulo, self.y, self.x = f, c, b'', b'', {}, '', 0, 0
        self.pid, self.fd = pty.fork()
        if not self.pid:
            fcntl.ioctl(0, termios.TIOCSWINSZ, struct.pack('HHHH', f, c, c * 10, f * 20))
            os.execve(PROG, ['tutufind-terminal'] + ([url] if url else []), ent)
        self.codigo = None
    def leer(self, t=0.05):
        while select.select([self.fd], [], [], t)[0]:
            try: b = os.read(self.fd, 1 << 16)
            except OSError: return False
            if not b: return False
            self.crudo += b; self.resto += b; self.entender()
        return True
    def entender(self):
        s = self.resto
        i = 0
        while i < len(s):
            if s[i] == 27:
                m = re.compile(rb'\x1b\[([?<]?[0-9;]*)([A-Za-z@])').match(s, i)
                if m:
                    if m[2] == b'H': a = [int(x or 1) for x in (m[1] or b'1;1').split(b';')]; self.y, self.x = a[0] - 1, a[1] - 1
                    elif m[2] == b'J': self.pant = {}
                    i = m.end(); continue
                if s[i + 1:i + 2] in (b']', b'_'):
                    fin = s.find(b'\x1b\\', i)
                    if fin < 0: break
                    if s[i + 1:i + 4] == b']2;': self.titulo = s[i + 4:fin].decode()
                    i = fin + 2; continue
                if len(s) - i < 40: break
                raise SystemExit(f'escape que no se esperaba: {s[i:i + 30]!r}')
            n = 1 if s[i] < 0x80 else 4 if s[i] >= 0xF0 else 3 if s[i] >= 0xE0 else 2
            if i + n > len(s): break
            ch = s[i:i + n].decode()
            if ord(ch) < 32: raise SystemExit(f'byte de control en la pantalla: {ch!r}')
            self.pant[self.y, self.x] = ch
            self.x += 2 if 0x2E80 <= ord(ch) < 0xA000 else 1
            i += n
        self.resto = s[i:]
    def texto(self): return '\n'.join(''.join(self.pant.get((y, x), ' ') for x in range(self.c)) for y in range(self.f))
    def espera(self, que, t=8):
        fin = time.time() + t * float(os.environ.get('LENTO', 1))
        while time.time() < fin:
            self.leer(.03)
            if (que(self) if callable(que) else que in self.texto()): return True
        return False
    def manda(self, s): os.write(self.fd, s.encode() if isinstance(s, str) else s); self.leer(.08)
    def toca(self, que, boton=0, dx=1):
        for y, r in enumerate(self.texto().split('\n')):
            if que in r:
                x = r.index(que) + dx + 1
                self.manda(f'\x1b[<{boton};{x};{y + 1}M\x1b[<{boton};{x};{y + 1}m'); return True
        return False
    def salio(self, t=4):
        fin = time.time() + t
        while time.time() < fin:
            self.leer(.02)
            p, e = os.waitpid(self.pid, os.WNOHANG)
            if p: self.codigo = os.waitstatus_to_exitcode(e); return True
        return False
    def cerrar(self):
        if self.codigo is None:
            try: os.kill(self.pid, signal.SIGKILL); os.waitpid(self.pid, 0)
            except OSError: pass
        os.close(self.fd); shutil.rmtree(self.casa, ignore_errors=True)

def caso(nombre, si, t=None):
    global bien, mal
    if si: bien += 1; print('ok', nombre)
    else:
        mal += 1; print('FALLA', nombre)
        if t: print('\n'.join('   |' + r for r in t.texto().split('\n') if r.strip()))

def lectura():
    t = Terminal(WEB)
    caso('abre una página', t.espera('Hola terminal') and t.espera('después de la foto'), t)
    s = t.texto()
    caso('título de la terminal', 'Portada' in t.titulo)
    caso('acentos y letras anchas', '日' in s and 'ñandú' in s, t)
    caso('una lista va en renglones seguidos', (lambda r: [i for i, x in enumerate(r) if 'uno' in x][0] + 1 == [i for i, x in enumerate(r) if ' dos' in x][0])(s.split('\n')), t)
    caso('la imagen, en medias celdas', t.espera('▀'), t)
    caso('tocar un enlace con el mouse', t.toca('un enlace') and t.espera('Llegaste'), t)
    t.manda('\x1b[D'); caso('atrás', t.espera('Hola terminal'), t)
    t.manda('\x1b[C'); caso('adelante', t.espera('Llegaste'), t)
    t.manda('\t\r'); caso('Tab y Enter', t.espera('Hola terminal'), t)
    t.toca('un enlace', 1); caso('el botón del medio abre otra pestaña', t.espera('Segunda') and 'Hola terminal' in t.texto(), t)
    t.manda('2'); caso('ir a la segunda pestaña', t.espera('Llegaste'), t)
    t.manda('w'); caso('cerrarla', t.espera('Hola terminal'), t)
    t.manda('u'); caso('reabrirla', t.espera('Llegaste'), t)
    t.manda('d'); caso('marcar', t.espera('★'), t)
    t.manda('M'); caso('ver los marcadores', t.espera('Marcadores') and t.espera('Segunda'), t)
    t.manda('H'); caso('ver el historial', t.espera('Historial') and t.espera('Portada'), t)
    t.manda('?'); caso('ayuda', t.espera('escribir una dirección'), t)
    t.manda('q'); t.manda('q')
    caso('sale bien', t.salio() and t.codigo == 0)
    caso('deja la terminal como estaba', b'\x1b[?1049l' in t.crudo[-200:] and b'\x1b[?1000l' in t.crudo[-200:])
    t.cerrar()

def moverse():
    t = Terminal(WEB + '/larga')
    t.espera('renglón número 0')
    t.manda(' '); caso('una pantalla más abajo', t.espera(lambda t: 'renglón número 0 ' not in t.texto() and 'renglón número 1' in t.texto()), t)
    t.manda('G'); caso('hasta el final', t.espera('aguja final'), t)
    t.manda('g'); caso('hasta el comienzo', t.espera('renglón número 0'), t)
    t.manda('/aguja'); caso('buscar lleva hasta ahí', t.espera('aguja final') and t.espera('1 de 1'), t)
    t.manda('\r'); t.manda('\x1b'); time.sleep(.1); t.leer(.1)
    t.manda('g/número 1\r'); caso('cuenta lo hallado', t.espera('1 de 111'), t)
    t.manda('n'); caso('la que sigue', t.espera('2 de 111'), t)
    t.manda('\x1b[<65;5;10M' * 5); caso('la rueda', t.espera(lambda t: 'renglón número 0 ' not in t.texto()), t)
    fcntl.ioctl(t.fd, termios.TIOCSWINSZ, struct.pack('HHHH', 12, 50, 500, 240)); os.kill(t.pid, signal.SIGWINCH); t.pant = {}; t.f, t.c = 12, 50
    caso('se achica la terminal', t.espera(lambda t: '━' * 20 in t.texto() and max(x for _, x in t.pant) == 49), t)
    fcntl.ioctl(t.fd, termios.TIOCSWINSZ, struct.pack('HHHH', 3, 8, 80, 60)); os.kill(t.pid, signal.SIGWINCH); time.sleep(.2); t.leer()
    caso('aguanta una terminal diminuta', os.waitpid(t.pid, os.WNOHANG)[0] == 0)
    os.kill(t.pid, signal.SIGTERM); caso('SIGTERM sale y deja todo en orden', t.salio() and b'\x1b[?1049l' in t.crudo[-200:])
    t.cerrar()

def formularios():
    t = Terminal(WEB + '/form')
    t.espera('Mandar')
    t.manda('\t'); t.manda('ñato'); caso('escribir en un campo', t.espera('ñato'), t)
    t.toca('[ ]'); caso('marcar una casilla', t.espera('[x]'), t)
    t.toca('rojo'); caso('abrir una lista', t.espera('azul'), t)
    t.manda('\x1b[B\r'); caso('elegir de la lista', t.espera(lambda t: 'verde' in t.texto() and 'azul' not in t.texto()), t)
    t.toca('[ Mandar ]', dx=3); caso('sin cifrar, pregunta antes', t.espera('viaja sin cifrar'), t)
    n = len(recibido)
    t.manda('\r'); time.sleep(.2); t.leer(); caso('Enter no alcanza para mandar', not any(r.startswith('/recibe') for r in recibido[n:]))
    t.manda('s'); caso('con s se manda', t.espera('gracias'), t)
    caso('llega lo escrito', any('q=%C3%B1ato' in r and 'c=si' in r and 's=2' in r for r in recibido), None)
    t.cerrar()
    t = Terminal(WEB + '/js')
    t.espera('tocame')
    caso('el JavaScript cambia la página', any(t.toca('tocame') and t.espera('cambió con el guion', .5) for _ in range(10)), t)  # hasta que el guion arranca, el botón no hace nada
    t.cerrar()

def cuidado():
    t = Terminal(WEB + '/malo')
    caso('una página no le habla a la terminal', t.espera('peligro') and b'\x1b]2;robado' not in t.crudo, t)
    caso('ni con controles de 8 bits', b'\xc2\x9b' not in t.crudo and b'\x1b[2Jpeligro' not in t.crudo)
    t.cerrar()
    t = Terminal(WEB + '/archivo.zip')
    caso('pregunta antes de bajar', t.espera('¿Bajo archivo.zip'), t)
    def esta(): return [r for r, _, a in os.walk(t.casa) for x in a if x == 'archivo.zip']
    t.manda('\r'); time.sleep(.2); t.leer(); caso('Enter no baja nada', not esta())
    t.manda('s'); caso('con s, lo guarda', t.espera(lambda t: esta()), t)
    t.manda('\x1b'); time.sleep(.1); t.manda('D'); caso('se ve en Descargas', t.espera(lambda t: 'Descargas' in t.texto() and '/archivo.zip' in t.texto()), t)
    t.cerrar()
    t = Terminal('http://127.0.0.1:1/')
    caso('un sitio que no contesta', t.espera('No se pudo conectar') and 'Reintentar' in t.texto(), t)
    t.cerrar()
    t = Terminal('', 'modo = Noche\n')
    caso('el inicio', t.espera('¿A quién buscas?') and '%' in t.texto(), t)
    t.manda(b'\x1b[200~' + (WEB + '/dos').encode() + b'\x1b[201~'); t.manda('\r'); caso('pegar una dirección', t.espera('Llegaste'), t)
    t.manda('a'); t.manda('\x15' + WEB + '/larga\r'); caso('escribir otra en la barra', t.espera('renglón número 3'), t)
    t.manda('y'); caso('copiar la dirección', t.espera(lambda t: base64.b64encode((WEB + '/larga').encode()) in t.crudo), t)
    os.kill(t.pid, signal.SIGSTOP); os.kill(t.pid, signal.SIGCONT); t.manda('\x03'); caso('Ctrl+C sale', t.salio() and t.codigo == 0)
    t.cerrar()
    t = Terminal(WEB, fotos='sí')
    caso('fotos de verdad donde se puede', t.espera(lambda t: b'\x1b_Ga=t,f=24' in t.crudo and b'\x1b_Ga=p' in t.crudo), t)
    t.manda('i'); caso('imágenes en caracteres', t.espera('Imágenes: en caracteres'), t)
    t.cerrar()
    r = subprocess.run([PROG, WEB], stdin=subprocess.DEVNULL, capture_output=True, env={'HOME': tempfile.gettempdir() + '/tutufind-nada', 'PATH': os.environ['PATH']})
    caso('sin terminal lo dice y no sigue', r.returncode == 1 and b'terminal' in r.stderr)
    shutil.rmtree(tempfile.gettempdir() + '/tutufind-nada', ignore_errors=True)

GRUPOS = [lectura, moverse, formularios, cuidado]
if len(sys.argv) > 1: GRUPOS[int(sys.argv[1])]()
else:
    empezo = time.time()
    partes = [subprocess.Popen([sys.executable, __file__, str(i)], stdout=subprocess.PIPE, text=True) for i in range(len(GRUPOS))]
    for p in partes:
        s = p.communicate()[0]
        print('\n'.join(s.splitlines()[:-1]), end='\n' if s.count('\n') > 1 else '')
        try: a, b = map(int, s.splitlines()[-1].split()); bien += a; mal += b
        except (ValueError, IndexError): mal += 1; print('FALLA una parte se cortó', s[-300:])
    print(f'probar_terminal: {bien} ok, {mal} fallas, {time.time() - empezo:.0f} segundos')
    sys.exit(mal > 0)
print(bien, mal)
