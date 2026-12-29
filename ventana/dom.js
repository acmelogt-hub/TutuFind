// La página tal como la ve su JavaScript: un DOM chico. Corre dentro de tutufind-guiones, que está aislado, así que acá
// no hay nada que cuidar: lo único que sale es otra página HTML y pedidos que la ventana revisa como si fueran de
// cualquiera.
(() => {
'use strict';
const G = globalThis, {__decir: decir, __correr: correr, __ahora: ahora} = G;
for (const k of ['__decir', '__correr', '__ahora']) delete G[k];
let base = '', cambio = true, dicho = 0, oidos = 0, cargando = true, cuenta = 0;
const inicio = ahora();
let numeros = new Map(), antes = new Map();       // qué elemento es cada número de las dos últimas páginas que salieron
const tocar = () => { cambio = true; };
const nada = () => {};
const intentar = (f, ...a) => { try { return f(...a); } catch (e) { G.console.error(e); } };

// ---------------------------------------------------------------- eventos

class Event {
    constructor(type, o = {}) {
        Object.assign(this, {type, bubbles: !!o.bubbles, cancelable: !!o.cancelable, defaultPrevented: false, target: null, currentTarget: null, timeStamp: ahora(), isTrusted: false});
        for (const k in o) if (!(k in this)) this[k] = o[k];
    }
    preventDefault() { if (this.cancelable) this.defaultPrevented = true; }
    get returnValue() { return !this.defaultPrevented; }
    set returnValue(v) { if (!v) this.preventDefault(); }
    stopPropagation() { this.quieto = true; }
    stopImmediatePropagation() { this.quieto = this.basta = true; }
    set cancelBubble(v) { if (v) this.quieto = true; }
    composedPath() { return camino(this.target); }
    initEvent(type, bubbles, cancelable) { Object.assign(this, {type, bubbles, cancelable}); }
}
class CustomEvent extends Event { constructor(t, o = {}) { super(t, o); this.detail = o.detail ?? null; } }
const camino = n => { const c = []; for (; n; n = n.parentNode) c.push(n); if (c.at(-1) === document) c.push(G); return c; };

class EventTarget {
    addEventListener(tipo, f, o) {
        if (!f) return;
        const captura = !!(o?.capture ?? (o === true)), l = (this.oyentes ??= {})[tipo] ??= [];
        if (!l.some(x => x.f === f && x.captura === captura)) l.push({f, captura, una: !!o?.once});
        o?.signal?.addEventListener?.('abort', () => this.removeEventListener(tipo, f, o));
    }
    removeEventListener(tipo, f, o) {
        const captura = !!(o?.capture ?? (o === true)), l = this.oyentes?.[tipo];
        if (l) this.oyentes[tipo] = l.filter(x => x.f !== f || x.captura !== captura);
    }
    dispatchEvent(e) {
        e.target = this; e.quieto = e.basta = false;
        const c = this instanceof Node ? camino(this) : [this];
        const en = (n, captura) => {
            e.currentTarget = n;
            for (const x of [...n.oyentes?.[e.type] ?? []]) {
                if (e.basta) return;
                if (n !== this && x.captura !== captura) continue;
                if (x.una) n.removeEventListener(e.type, x.f, x.captura);
                intentar(() => typeof x.f === 'function' ? x.f.call(n, e) : x.f.handleEvent(e));
            }
            if (captura) return;
            const f = n['on' + e.type] ?? n.enAtributo?.(e.type);
            if (typeof f === 'function' && intentar(() => f.call(n, e)) === false) e.preventDefault();
        };
        G.event = e;
        for (let i = c.length - 1; i > 0 && !e.quieto; i--) en(c[i], true);
        if (!e.quieto) en(this, false);
        for (let i = 1; i < c.length && e.bubbles && !e.quieto; i++) en(c[i], false);
        G.event = undefined; e.currentTarget = null;
        return !e.defaultPrevented;
    }
}

// ---------------------------------------------------------------- nodos

const VACIOS = new Set('area base br col embed hr img input link meta source track wbr'.split(' '));
const CRUDOS = new Set(['script', 'style', 'textarea', 'title', 'noscript']);
const ENTIDADES = {amp: '&', lt: '<', gt: '>', quot: '"', apos: "'", nbsp: '\u00a0'};
const leer_entidades = s => s.includes('&') ? s.replace(/&(?:#(x[\da-f]+|\d+)|(amp|lt|gt|quot|apos|nbsp));?/gi, (todo, n, nombre) =>
    nombre ? ENTIDADES[nombre.toLowerCase()] : String.fromCodePoint(Math.min(0x10ffff, Number(n[0] === 'x' || n[0] === 'X' ? '0' + n : n)) || 0xfffd)) : s;
// Una entidad que no está en la lista quedó como vino, y el núcleo la entiende.
const escapar = s => s.replace(/&(?![a-z]\w*;)|&(?=(?:amp|lt|gt|quot|apos|nbsp);)/gi, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;').replace(/"/g, '&quot;');

class Node extends EventTarget {
    constructor() { super(); this.parentNode = null; this.childNodes = []; }
    get ownerDocument() { return document; }
    get parentElement() { return this.parentNode instanceof Element ? this.parentNode : null; }
    get isConnected() { return this.getRootNode() === document; }
    getRootNode() { let n = this; while (n.parentNode) n = n.parentNode; return n; }
    get firstChild() { return this.childNodes[0] ?? null; }
    get lastChild() { return this.childNodes.at(-1) ?? null; }
    hermano(d) { const l = this.parentNode?.childNodes; return l?.[l.indexOf(this) + d] ?? null; }
    get nextSibling() { return this.hermano(1); }
    get previousSibling() { const l = this.parentNode?.childNodes, i = l ? l.indexOf(this) : 0; return i > 0 ? l[i - 1] : null; }
    hasChildNodes() { return this.childNodes.length > 0; }
    contains(n) { for (; n; n = n.parentNode) if (n === this) return true; return false; }
    compareDocumentPosition(n) {
        if (n === this) return 0;
        if (this.contains(n)) return 20;
        if (n.contains(this)) return 10;
        const a = camino(this).reverse(), b = camino(n).reverse();
        let i = 0;
        while (a[i] === b[i]) i++;
        return a[i - 1]?.childNodes?.indexOf(a[i]) < a[i - 1]?.childNodes?.indexOf(b[i]) ? 4 : 2;
    }
    insertBefore(n, ref) {
        if (n.contains(this)) throw new Error('HierarchyRequestError');
        for (const x of n.nodeType === 11 ? [...n.childNodes] : [n]) {
            x.remove();
            const i = ref ? this.childNodes.indexOf(ref) : -1;
            if (i < 0) this.childNodes.push(x); else this.childNodes.splice(i, 0, x);
            x.parentNode = this;
            if (this.isConnected) puesto(x);
        }
        tocar();
        return n;
    }
    appendChild(n) { return this.insertBefore(n, null); }
    removeChild(n) {
        const i = this.childNodes.indexOf(n);
        if (i < 0) throw new Error('NotFoundError');
        this.childNodes.splice(i, 1);
        n.parentNode = null;
        tocar();
        return n;
    }
    replaceChild(n, viejo) { this.insertBefore(n, viejo); return this.removeChild(viejo); }
    remove() { this.parentNode?.removeChild(this); }
    varios(l, ref) { for (const n of l) this.insertBefore(n instanceof Node ? n : new Text(n), ref); }
    append(...l) { this.varios(l, null); }
    prepend(...l) { this.varios(l, this.firstChild); }
    before(...l) { this.parentNode?.varios(l, this); }
    after(...l) { this.parentNode?.varios(l, this.nextSibling); }
    replaceWith(...l) { const p = this.parentNode, s = this.nextSibling; this.remove(); p?.varios(l, s); }
    replaceChildren(...l) { for (const n of [...this.childNodes]) n.remove(); this.append(...l); }
    get textContent() { return this.childNodes.map(n => n.nodeType === 8 ? '' : n.textContent).join(''); }
    set textContent(s) { this.replaceChildren(...(s === null || s === '' ? [] : [String(s)])); }
    get nodeValue() { return null; }
    normalize() {}
    isEqualNode(n) { return n?.nodeType === this.nodeType && sacar(n) === sacar(this); }
    isSameNode(n) { return n === this; }
    get children() { return lista(this.childNodes.filter(n => n.nodeType === 1)); }
    get childElementCount() { return this.children.length; }
    get firstElementChild() { return this.children[0] ?? null; }
    get lastElementChild() { return this.children.at(-1) ?? null; }
    *todos() { for (const n of this.childNodes) if (n.nodeType === 1) { yield n; yield* n.todos(); } }
    querySelectorAll(s) { const f = selector(s), l = []; for (const e of this.todos()) if (f(e, this)) l.push(e); return lista(l); }
    querySelector(s) { const f = selector(s); for (const e of this.todos()) if (f(e, this)) return e; return null; }
    getElementsByTagName(t) { t = t.toLowerCase(); return lista([...this.todos()].filter(e => t === '*' || e.localName === t)); }
    getElementsByClassName(c) { const l = c.trim().split(/\s+/); return lista([...this.todos()].filter(e => l.every(x => e.classList.contains(x)))); }
}
Object.assign(Node.prototype, {ELEMENT_NODE: 1, TEXT_NODE: 3, COMMENT_NODE: 8, DOCUMENT_NODE: 9, DOCUMENT_FRAGMENT_NODE: 11, namespaceURI: 'http://www.w3.org/1999/xhtml'});
Object.assign(Node, {ELEMENT_NODE: 1, TEXT_NODE: 3, COMMENT_NODE: 8, DOCUMENT_NODE: 9, DOCUMENT_FRAGMENT_NODE: 11});
const lista = l => { l.item = i => l[i] ?? null; l.namedItem = n => l.find(e => e.id === n || e.getAttribute('name') === n) ?? null; return l; };

class CharacterData extends Node {
    constructor(s = '') { super(); this.dato = String(s); }
    get data() { return this.dato; }
    set data(s) { this.dato = String(s ?? ''); tocar(); }
    get nodeValue() { return this.dato; }
    set nodeValue(s) { this.data = s; }
    get textContent() { return this.dato; }
    set textContent(s) { this.data = s; }
    get length() { return this.dato.length; }
    splitText(i) { const n = new Text(this.dato.slice(i)); this.data = this.dato.slice(0, i); this.after(n); return n; }
}
class Text extends CharacterData { get nodeType() { return 3; } get nodeName() { return '#text'; } get wholeText() { return this.dato; } }
class Comment extends CharacterData { get nodeType() { return 8; } get nodeName() { return '#comment'; } }
class DocumentFragment extends Node { get nodeType() { return 11; } get nodeName() { return '#document-fragment'; } getElementById(i) { return document.getElementById.call(this, i); } }

const guion = k => k.replace(/[A-Z]/g, c => '-' + c.toLowerCase());
const estilo = e => {
    const leer = () => new Map((e.getAttribute('style') ?? '').split(/;(?![^(]*\))/).map(p => { const i = p.indexOf(':'); return [p.slice(0, i).trim().toLowerCase(), p.slice(i + 1).trim()]; }).filter(p => p[0]));
    const poner = (k, v) => { const m = leer(); v === '' || v == null ? m.delete(k) : m.set(k, String(v)); e.setAttribute('style', [...m].map(p => p.join(': ')).join('; ')); };
    const f = {
        getPropertyValue: k => leer().get(k) ?? '', setProperty: (k, v) => poner(k, v), removeProperty: k => poner(k, ''),
        get cssText() { return e.getAttribute('style') ?? ''; }, set cssText(v) { e.setAttribute('style', v); },
    };
    return new Proxy(f, {get: (_, k) => typeof k !== 'string' || k in f ? f[k] : leer().get(guion(k)) ?? '', set: (_, k, v) => { k in f ? f[k] = v : poner(guion(k), v); return true; }});
};
class DOMTokenList {
    constructor(e) { this.e = e; }
    get l() { return (this.e.getAttribute('class') ?? '').split(/\s+/).filter(Boolean); }
    poner(l) { this.e.setAttribute('class', l.join(' ')); }
    contains(c) { return this.l.includes(c); }
    add(...c) { this.poner([...new Set([...this.l, ...c.map(String)])]); }
    remove(...c) { this.poner(this.l.filter(x => !c.includes(x))); }
    toggle(c, si = !this.contains(c)) { si ? this.add(c) : this.remove(c); return si; }
    replace(a, b) { const hay = this.contains(a); if (hay) this.poner(this.l.map(x => x === a ? b : x)); return hay; }
    item(i) { return this.l[i] ?? null; }
    get length() { return this.l.length; }
    get value() { return this.l.join(' '); }
    forEach(f) { this.l.forEach(f); }
    [Symbol.iterator]() { return this.l[Symbol.iterator](); }
    toString() { return this.value; }
}

class Element extends Node {
    constructor(nombre) { super(); this.localName = nombre; this.atributos = new Map(); }
    get nodeType() { return 1; }
    get nodeName() { return this.localName.toUpperCase(); }
    get tagName() { return this.nodeName; }
    getAttribute(k) { return this.atributos.get(k.toLowerCase()) ?? null; }
    setAttribute(k, v) { k = k.toLowerCase(); v = String(v); if (this.atributos.get(k) !== v) { this.atributos.set(k, v); tocar(); } }
    removeAttribute(k) { if (this.atributos.delete(k.toLowerCase())) tocar(); }
    hasAttribute(k) { return this.atributos.has(k.toLowerCase()); }
    toggleAttribute(k, si = !this.hasAttribute(k)) { si ? this.setAttribute(k, '') : this.removeAttribute(k); return si; }
    getAttributeNames() { return [...this.atributos.keys()]; }
    hasAttributes() { return this.atributos.size > 0; }
    get attributes() { return lista([...this.atributos].map(([name, value]) => ({name, value, nodeName: name}))); }
    getAttributeNS(_, k) { return this.getAttribute(k); }
    setAttributeNS(_, k, v) { this.setAttribute(k.replace(/^.*:/, ''), v); }
    removeAttributeNS(_, k) { this.removeAttribute(k); }
    getAttributeNode(k) { return this.hasAttribute(k) ? {name: k, value: this.getAttribute(k)} : null; }
    get classList() { return this.clases ??= new DOMTokenList(this); }
    get style() { return this.estilo ??= estilo(this); }
    set style(v) { this.setAttribute('style', v); }
    get dataset() {
        return new Proxy({}, {get: (_, k) => typeof k === 'string' ? this.getAttribute('data-' + guion(k)) ?? undefined : undefined, set: (_, k, v) => { this.setAttribute('data-' + guion(k), v); return true; },
            has: (_, k) => this.hasAttribute('data-' + guion(k)), deleteProperty: (_, k) => { this.removeAttribute('data-' + guion(k)); return true; },
            ownKeys: () => this.getAttributeNames().filter(k => k.startsWith('data-')).map(k => k.slice(5).replace(/-([a-z])/g, (_, c) => c.toUpperCase())),
            getOwnPropertyDescriptor: (_, k) => ({value: this.getAttribute('data-' + guion(k)), enumerable: true, configurable: true})});
    }
    get innerHTML() { return this.childNodes.map(n => sacar(n)).join(''); }
    set innerHTML(s) { for (const n of this.childNodes) n.parentNode = null; this.childNodes = []; new Lector(String(s ?? ''), this).seguir(); tocar(); }
    get outerHTML() { return sacar(this); }
    set outerHTML(s) { const d = trozo(s, this.parentNode); this.replaceWith(d); }
    get innerText() { return this.textContent; }
    set innerText(s) { this.textContent = s; }
    insertAdjacentHTML(donde, s) { this.insertAdjacentElement(donde, trozo(s, this)); }
    insertAdjacentText(donde, s) { this.insertAdjacentElement(donde, new Text(s)); }
    insertAdjacentElement(donde, n) { this[{beforebegin: 'before', afterbegin: 'prepend', beforeend: 'append', afterend: 'after'}[donde.toLowerCase()]](n); return n; }
    get nextElementSibling() { let n = this.nextSibling; while (n && n.nodeType !== 1) n = n.nextSibling; return n; }
    get previousElementSibling() { let n = this.previousSibling; while (n && n.nodeType !== 1) n = n.previousSibling; return n; }
    matches(s) { return selector(s)(this, this); }
    closest(s) { const f = selector(s); for (let e = this; e?.nodeType === 1; e = e.parentNode) if (f(e, e)) return e; return null; }
    cloneNode(hondo) {
        const e = document.createElement(this.localName);
        for (const [k, v] of this.atributos) e.atributos.set(k, v);
        if (this.valor !== undefined) e.valor = this.valor;
        if (this.tildado !== undefined) e.tildado = this.tildado;
        if (hondo) e.append(...this.childNodes.map(n => n.cloneNode(true)));
        return e;
    }
    enAtributo(tipo) {  // onclick="…"
        const s = this.getAttribute('on' + tipo);
        if (s === null) return null;
        if (this.escrito?.[tipo]?.s !== s) (this.escrito ??= {})[tipo] = {s, f: intentar(() => new Function('event', s))};
        return this.escrito[tipo].f;
    }
    getBoundingClientRect() { return {x: 0, y: 0, top: 0, left: 0, right: 0, bottom: 0, width: 0, height: 0}; }
    getClientRects() { return []; }
    click() { tocado(this, false); }
    focus() { document.activeElement = this; }
    blur() { document.activeElement = document.body; }
    scrollIntoView() {} scrollTo() {} scroll() {} select() {} setSelectionRange() {} setCustomValidity() {} attachShadow() { return this; } animate() { return {finished: Promise.resolve(), cancel: nada}; }
    checkValidity() { return [this, ...this.todos()].every(e => !e.hasAttribute('required') || (/^(checkbox|radio)$/.test(e.type) ? e.checked : e.value !== '')); }
    reportValidity() { return this.checkValidity(); }

    // ---- lo que tienen algunos elementos
    get value() {
        switch (this.localName) {
        case 'select': return this.options[this.selectedIndex]?.value ?? '';
        case 'option': return this.getAttribute('value') ?? this.textContent.trim();
        case 'textarea': return this.valor ?? this.textContent;
        case 'input': return this.valor ?? this.getAttribute('value') ?? (/^(checkbox|radio)$/.test(this.type) ? 'on' : '');
        default: return this.getAttribute('value') ?? undefined;
        }
    }
    set value(v) {
        v = String(v ?? '');
        if (this.localName === 'select') this.selectedIndex = this.options.findIndex(o => o.value === v);
        else if (this.localName === 'input' || this.localName === 'textarea') { if (this.valor !== v) { this.valor = v; tocar(); } } else this.setAttribute('value', v);
    }
    get defaultValue() { return this.localName === 'textarea' ? this.textContent : this.getAttribute('value') ?? ''; }
    set defaultValue(v) { this.localName === 'textarea' ? this.textContent = v : this.setAttribute('value', v); }
    get checked() { return this.tildado ?? this.hasAttribute('checked'); }
    set checked(v) {
        if (v && this.type === 'radio') for (const e of (this.form ?? document).querySelectorAll('input[type=radio]')) if (e.name === this.name) e.tildado = false;
        this.tildado = !!v; tocar();
    }
    get options() { return lista([...this.todos()].filter(e => e.localName === 'option')); }
    get selectedIndex() { const l = this.options, i = l.findLastIndex(o => o.elegida ?? o.hasAttribute('selected')); return i < 0 && l.length ? 0 : i; }
    set selectedIndex(i) { this.options.forEach((o, j) => { o.elegida = i === j; }); tocar(); }
    get selectedOptions() { return lista(this.options.filter((_, i) => i === this.selectedIndex)); }
    get selected() { const s = this.closest('select'); return s ? s.options[s.selectedIndex] === this : this.hasAttribute('selected'); }
    set selected(v) { const s = this.closest('select'); if (s && v) s.selectedIndex = s.options.indexOf(this); else this.toggleAttribute('selected', !!v); }
    get text() { return this.textContent; }
    set text(v) { this.textContent = v; }
    get type() { return this.getAttribute('type')?.toLowerCase() ?? ({input: 'text', button: 'submit', select: 'select-one', textarea: 'textarea'}[this.localName] ?? ''); }
    set type(v) { this.setAttribute('type', v); }
    get form() { return this.closest('form'); }
    get elements() { return lista([...this.todos()].filter(e => /^(input|select|textarea|button)$/.test(e.localName))); }
    submit() { mandar(this, null); }
    requestSubmit(b) { if (this.dispatchEvent(new Event('submit', {bubbles: true, cancelable: true, submitter: b}))) mandar(this, b); }
    reset() { for (const e of this.elements) { e.valor = e.tildado = undefined; for (const o of e.options) o.elegida = undefined; } tocar(); }
    get href() { const h = this.getAttribute('href'); return h === null ? '' : absoluta(h); }
    set href(v) { this.setAttribute('href', v); }
    get src() { const h = this.getAttribute('src'); return h === null ? '' : absoluta(h); }
    set src(v) { this.setAttribute('src', v); if (this.localName === 'img') setTimeout(() => this.dispatchEvent(new Event('load')), 50); }
    get action() { return absoluta(this.getAttribute('action') ?? ''); }
    set action(v) { this.setAttribute('action', v); }
    get content() { return this.localName === 'template' ? this.hoja ??= Object.assign(new DocumentFragment(), {childNodes: this.childNodes}) : this.getAttribute('content') ?? undefined; }
    get offsetParent() { return this.parentElement; }
}
for (const k of ['id', 'name', 'title', 'alt', 'placeholder', 'rel', 'target', 'lang', 'dir', 'method', 'width', 'height', 'min', 'max', 'step', 'rows', 'cols', 'role', 'accept', 'className:class', 'htmlFor:for', 'tabIndex:tabindex']) {
    const [p, a = p] = k.split(':');
    Object.defineProperty(Element.prototype, p, {configurable: true, enumerable: true, get() { return this.getAttribute(a) ?? ''; }, set(v) { this.setAttribute(a, v); }});
}
for (const p of ['hidden', 'disabled', 'required', 'readOnly', 'multiple', 'async', 'defer', 'open', 'autofocus', 'noModule'])
    Object.defineProperty(Element.prototype, p, {configurable: true, enumerable: true, get() { return this.hasAttribute(p); }, set(v) { this.toggleAttribute(p, !!v); }});
for (const p of ['offsetWidth', 'offsetHeight', 'offsetTop', 'offsetLeft', 'clientWidth', 'clientHeight', 'scrollTop', 'scrollLeft', 'scrollWidth', 'scrollHeight'])
    Object.defineProperty(Element.prototype, p, {configurable: true, get: () => 0, set: nada});
// Las bibliotecas miran si `onclick` existe para saber qué eventos hay.
for (const k of 'click dblclick mousedown mouseup mousemove mouseover mouseout mouseenter mouseleave pointerdown pointerup keydown keyup keypress input change submit reset focus blur focusin focusout load error scroll touchstart touchend'.split(' ')) Node.prototype['on' + k] = null;
class HTMLElement extends Element {}
CharacterData.prototype.cloneNode = function () { return new this.constructor(this.dato); };
DocumentFragment.prototype.cloneNode = function (h) { const d = new DocumentFragment(); if (h) d.append(...this.childNodes.map(n => n.cloneNode(true))); return d; };

// El HTML de un nodo. Con `ver`, es para la ventana: cada elemento lleva su número, y lo que se escribió en los campos.
function sacar(n, ver) {
    if (n.nodeType === 3) return CRUDOS.has(n.parentNode?.localName) && !/^(textarea|title)$/.test(n.parentNode.localName) ? n.dato : escapar(n.dato);
    if (n.nodeType === 8) return ver ? '' : `<!--${n.dato}-->`;
    if (n.nodeType !== 1) return n.childNodes.map(x => sacar(x, ver)).join('');
    const t = n.localName;
    if (ver && /^(script|noscript|template)$/.test(t)) return '';
    let s = '<' + t, dentro = null;
    for (const [k, v] of n.atributos) if (!ver || !/^(on|value$|checked$|selected$|tutu-id$)|[^a-z0-9-]/.test(k)) s += ` ${k}="${escapar(v)}"`;
    if (ver) {
        const i = n.numero ??= ++cuenta;
        numeros.set(i, n);
        s += ` tutu-id="${i}"`;
        if (/^(input|button|option)$/.test(t) && n.value !== undefined) s += ` value="${escapar(n.value)}"`;
        if (t === 'input' && n.checked) s += ' checked';
        if (t === 'option' && n.selected) s += ' selected';
        if (t === 'textarea') dentro = '\n' + escapar(n.value);
    }
    return VACIOS.has(t) ? s + '>' : `${s}>${dentro ?? n.childNodes.map(x => sacar(x, ver)).join('')}</${t}>`;
}

// ---------------------------------------------------------------- selectores

const guardados = new Map();
function selector(s) {
    s = String(s);
    let f = guardados.get(s);
    if (f) return f;
    const partes = [];
    let q = s.trim(), m, actual = [];             // `actual`: pares de unión y prueba, de izquierda a derecha
    const simple = () => {
        const p = [];
        while (q && (m = /^(?:([\w-]+|\*)|#((?:[\w-]|[^\0-\x7f]|\\.)+)|\.((?:[\w-]|[^\0-\x7f]|\\.)+)|\[\s*([\w:-]+)\s*(?:([~|^$*]?=)\s*(?:"([^"]*)"|'([^']*)'|([^\]\s]+))\s*i?\s*)?\]|::?([\w-]+)(?:\(((?:[^()]|\([^()]*\))*)\))?)/.exec(q))) {
            if (m[1] && p.length) break;
            q = q.slice(m[0].length);
            const [, t, id, c, a, op, v1, v2, v3, ps, arg] = m, v = v1 ?? v2 ?? v3, li = x => x.replace(/\\(.)/g, '$1');
            if (t) p.push(e => t === '*' || e.localName === t.toLowerCase());
            else if (id) p.push(e => e.getAttribute('id') === li(id));
            else if (c) p.push(e => e.classList.contains(li(c)));
            else if (a) p.push(e => { const x = e.getAttribute(a); return x !== null && (!op || {'=': x === v, '~=': x.split(/\s+/).includes(v), '|=': x === v || x.startsWith(v + '-'), '^=': !!v && x.startsWith(v), '$=': !!v && x.endsWith(v), '*=': !!v && x.includes(v)}[op]); });
            else p.push(pseudo(ps, arg));
        }
        if (!p.length) throw new SyntaxError(`selector: ${s}`);
        return e => p.every(x => x(e));
    };
    for (;;) {
        const inicio = /^([>+~])\s*/.exec(q);
        if (inicio) q = q.slice(inicio[0].length);
        actual.push([inicio && !actual.length ? inicio[1] : null, simple()]);
        while ((m = /^\s*([>+~])\s*|^\s+(?=[^,])/.exec(q))) { q = q.slice(m[0].length); actual.push([m[1] ?? ' ', simple()]); }
        partes.push(actual);
        actual = [];
        if (!(m = /^\s*,\s*/.exec(q))) break;
        q = q.slice(m[0].length);
    }
    if (q.trim()) throw new SyntaxError(`selector: ${s}`);
    const cumple = (l, i, e, raiz) => {
        if (!l[i][1](e)) return false;
        const u = l[i][0];
        if (!i) return !u || (u === '>' && e.parentNode === raiz);
        if (u === '>') return e.parentNode?.nodeType === 1 && cumple(l, i - 1, e.parentNode, raiz);
        if (u === '+') return !!e.previousElementSibling && cumple(l, i - 1, e.previousElementSibling, raiz);
        const paso = u === '~' ? x => x.previousElementSibling : x => x.parentNode;
        for (let x = paso(e); x?.nodeType === 1; x = paso(x)) if (cumple(l, i - 1, x, raiz)) return true;
        return false;
    };
    f = (e, raiz) => partes.some(l => cumple(l, l.length - 1, e, raiz));
    guardados.set(s, f);
    return f;
}
function pseudo(n, arg) {
    const lugar = (e, fin, tipo) => { const l = (e.parentNode?.children ?? [e]).filter(x => !tipo || x.localName === e.localName), i = l.indexOf(e); return fin ? l.length - i : i + 1; };
    const cuento = f => {
        const [, a, b] = /^\s*([+-]?\d*n)?\s*([+-]?\s*\d+)?\s*$/.exec({odd: '2n+1', even: '2n'}[arg] ?? arg) ?? [];
        const x = a ? Number(a.slice(0, -1).replace(/^[+-]?$/, '$&1')) : 0, y = Number((b ?? '0').replace(/\s/g, ''));
        return e => { const i = f(e) - y; return x ? i % x === 0 && i / x >= 0 : i === 0; };
    };
    switch (n) {
    case 'not': { const f = selector(arg); return e => !f(e, e); }
    case 'is': case 'where': return selector(arg);
    case 'has': return e => !!e.querySelector(arg.trim());
    case 'first-child': return e => lugar(e) === 1;
    case 'last-child': return e => lugar(e, true) === 1;
    case 'only-child': return e => lugar(e) === 1 && lugar(e, true) === 1;
    case 'first-of-type': return e => lugar(e, false, true) === 1;
    case 'last-of-type': return e => lugar(e, true, true) === 1;
    case 'nth-child': return cuento(e => lugar(e));
    case 'nth-last-child': return cuento(e => lugar(e, true));
    case 'nth-of-type': return cuento(e => lugar(e, false, true));
    case 'empty': return e => !e.childNodes.length;
    case 'checked': return e => e.localName === 'option' ? e.selected : e.checked;
    case 'disabled': return e => e.disabled;
    case 'enabled': return e => 'form' in e && !e.disabled;
    case 'root': return e => e === document.documentElement;
    case 'scope': return () => true;
    case 'focus': return e => e === document.activeElement;
    default: return () => false;
    }
}

// ---------------------------------------------------------------- lectura de HTML

const CIERRA = {li: ['li'], option: ['option'], dt: ['dt', 'dd'], dd: ['dt', 'dd'], td: ['td', 'th'], th: ['td', 'th'], tr: ['tr'], tbody: ['tbody', 'thead', 'tfoot'], tfoot: ['tbody', 'thead', 'tfoot'], thead: ['tbody', 'thead', 'tfoot']};
const FRENA = new Set(['ul', 'ol', 'menu', 'dl', 'table', 'select', 'template']);
const BLOQUES = /^(p|div|ul|ol|dl|table|form|h[1-6]|pre|blockquote|section|article|header|footer|nav|main|aside|hr|figure|fieldset|address)$/;
const CABEZA = /^(title|meta|link|base|script|style|noscript|template)$/;

class Lector {  // con `donde` llena un elemento; sin él, lee la página entera y corre sus guiones al pasar
    constructor(s, donde) { this.s = s; this.i = 0; this.pila = donde ? [donde.localName === 'template' ? donde.content : donde] : [document.head]; this.pagina = !donde; }
    get aca() { return this.pila.at(-1); }
    poner(n) { const p = this.aca; p.childNodes.push(n); n.parentNode = p; }
    texto(s) {
        if (!s) return;
        if (this.aca === document.head && this.pagina) { if (!s.trim()) return; this.pila = [document.body]; }
        const u = this.aca.lastChild;
        if (u?.nodeType === 3) u.dato += leer_entidades(s); else this.poner(new Text(leer_entidades(s)));
    }
    seguir() {
        const {s} = this;
        while (this.i < this.s.length && !this.espera) {
            const t = this.s, m = t.indexOf('<', this.i);
            if (m < 0) { this.texto(t.slice(this.i)); this.i = t.length; break; }
            this.texto(t.slice(this.i, m));
            this.i = m;
            if (t.startsWith('<!--', m)) { const f = t.indexOf('-->', m + 4); this.i = f < 0 ? t.length : f + 3; this.poner(new Comment(t.slice(m + 4, f < 0 ? t.length : f))); continue; }
            if (t[m + 1] === '!' || t[m + 1] === '?') { const f = t.indexOf('>', m); this.i = f < 0 ? t.length : f + 1; continue; }
            const A = /<(\/?)([a-z][^\s\/>]*)((?:"[^"]*"|'[^']*'|[^>"'])*)>/iy, B = /<(\/?)([a-z][^\s\/>]*)([^>]*)>/iy;
            A.lastIndex = B.lastIndex = m;
            const e = A.exec(t) ?? B.exec(t);
            if (!e) { this.texto('<'); this.i++; continue; }
            this.i += e[0].length;
            e[1] ? this.cerrar(e[2].toLowerCase()) : this.abrir(e[2].toLowerCase(), e[3]);
        }
        if (this.pagina && this.i >= this.s.length && !this.espera) leida();
    }
    cerrar(t) {
        for (let k = this.pila.length - 1; k > 0; k--) {
            if (this.pila[k].localName === t) { this.pila.length = k; return; }
            if (/^t[dh]$/.test(this.pila[k].localName) && !/^t(able|head|body|foot|r|d|h)$/.test(t)) return;
        }
    }
    abrir(t, resto) {
        const atributos = new Map();
        for (const a of resto.matchAll(/([^\s=\/"'][^\s=\/]*)(?:\s*=\s*(?:"([^"]*)"|'([^']*)'|([^\s"']\S*)))?/g)) if (!atributos.has(a[1].toLowerCase())) atributos.set(a[1].toLowerCase(), leer_entidades(a[2] ?? a[3] ?? a[4] ?? ''));
        if (this.pagina && /^(html|head|body)$/.test(t)) {
            const e = {html: document.documentElement, head: document.head, body: document.body}[t];
            for (const [k, v] of atributos) e.atributos.set(k, v);
            if (t === 'body' && this.pila[0] === document.head) this.pila = [document.body];
            return;
        }
        if (this.pagina && this.pila[0] === document.head && !CABEZA.test(t)) this.pila = [document.body];
        if (BLOQUES.test(t) && this.pila.length > 1 && this.aca.localName === 'p') this.pila.pop();
        for (let k = this.pila.length - 1, l = CIERRA[t]; l && k > 0; k--) {
            if (l.includes(this.pila[k].localName)) { this.pila.length = k; break; }
            if (FRENA.has(this.pila[k].localName)) break;
        }
        const e = document.createElement(t);
        e.atributos = atributos;
        this.poner(e);
        if (CRUDOS.has(t)) {
            const F = new RegExp(`</${t}(?=[\\s/>])`, 'ig');
            F.lastIndex = this.i;
            const f = F.exec(this.s)?.index ?? this.s.length, d = this.s.slice(this.i, f);
            this.i = f;
            if (d) { const n = new Text(/^t/.test(t) ? leer_entidades(t === 'textarea' ? d.replace(/^\r?\n/, '') : d) : d); e.childNodes.push(n); n.parentNode = e; }
            const g = this.s.indexOf('>', f);
            this.i = g < 0 ? this.s.length : g + 1;
            if (t === 'script') this.pagina ? this.guion(e) : e.hecho = true;
            return;
        }
        if (!VACIOS.has(t) && !(resto.endsWith('/') && (t === 'svg' || this.pila.some(p => p.localName === 'svg')))) this.pila.push(t === 'template' ? e.content : e);
    }
    guion(e) {
        const fuera = e.getAttribute('src'), luego = e.hasAttribute('defer') || e.type === 'module';
        if (!se_corre(e)) return;
        e.hecho = true;
        if (fuera !== null && e.hasAttribute('async')) { traer_guion(e, nada); return; }
        if (luego) { diferidos.push(e); if (fuera !== null) traer_guion(e, null); return; }
        if (fuera === null) { correr_guion(e, e.textContent); return; }
        this.espera = true;
        traer_guion(e, () => { this.espera = false; this.seguir(); });
    }
}
const trozo = (s, cerca) => { const d = new DocumentFragment(); d.localName = cerca?.localName; new Lector(String(s), d).seguir(); return d; };

// ---------------------------------------------------------------- guiones

const diferidos = [];
let lector, con_viejos = false;                   // `nomodule`: la página trae una versión para navegadores viejos, y es la que va
const se_corre = e => !e.hecho && /^$|javascript|ecmascript|^module$/.test(e.type) && !(e.type === 'module' && con_viejos);
function correr_guion(e, s) {
    document.currentScript = e;
    correr(s, e.getAttribute('src') ?? 'página', e.type === 'module');
    document.currentScript = null;
}
function traer_guion(e, luego) {  // con `luego` nulo, se guarda para cuando le toque
    pedir('g', e.getAttribute('src'), null, null, (estado, tipo, s) => {
        const bien = estado >= 200 && estado < 300;
        if (luego === null) { e.traido = bien ? s : ''; correr_diferidos(); return; }
        if (bien) correr_guion(e, s);
        e.dispatchEvent(new Event(bien ? 'load' : 'error'));
        luego();
    });
}
function puesto(n) {  // los guiones que un guion agrega
    for (const e of n.nodeType === 1 ? [n, ...n.todos()] : []) {
        if (e.localName !== 'script' || !se_corre(e)) continue;
        e.hecho = true;
        e.hasAttribute('src') ? traer_guion(e, nada) : correr_guion(e, e.textContent);
    }
}
function correr_diferidos() {
    if (!lector || lector.espera || lector.i < lector.s.length) return;
    while (diferidos.length) {
        const e = diferidos[0];
        if (e.hasAttribute('src') && e.traido === undefined) return;
        diferidos.shift();
        correr_guion(e, e.traido ?? e.textContent);
    }
    if (!cargando) return;
    cargando = false;
    document.readyState = 'interactive';
    document.dispatchEvent(new Event('DOMContentLoaded', {bubbles: true}));
    document.readyState = 'complete';
    document.dispatchEvent(new Event('readystatechange'));
    G.dispatchEvent(new Event('load'));
    tocar();
}
const leida = correr_diferidos;

// ---------------------------------------------------------------- documento

class Document extends Node {
    get nodeType() { return 9; }
    get nodeName() { return '#document'; }
    get ownerDocument() { return null; }
    get documentElement() { return this.firstElementChild; }
    get defaultView() { return G; }
    get location() { return G.location; }
    set location(v) { ir(v); }
    get URL() { return base; }
    get baseURI() { return base; }
    get domain() { return G.location.hostname; }
    get title() { return this.querySelector('title')?.textContent.trim() ?? ''; }
    set title(v) { let t = this.querySelector('title'); if (!t) this.head.append(t = this.createElement('title')); t.textContent = v; }
    createElement(t) { return new HTMLElement(String(t).toLowerCase()); }
    createElementNS(_, t) { return this.createElement(t); }
    createTextNode(s) { return new Text(s); }
    createComment(s) { return new Comment(s); }
    createDocumentFragment() { return new DocumentFragment(); }
    createEvent() { return new CustomEvent(''); }
    createTreeWalker(raiz, que = -1) {
        const l = [], ver = n => { for (const x of n.childNodes) { if (que & 1 << x.nodeType - 1) l.push(x); ver(x); } };
        ver(raiz);
        return {currentNode: raiz, nextNode() { const n = l.shift() ?? null; if (n) this.currentNode = n; return n; }};
    }
    importNode(n, h) { return n.cloneNode(h); }
    adoptNode(n) { return n; }
    getElementById(id) { for (const e of this.todos()) if (e.getAttribute('id') === String(id)) return e; return null; }
    getElementsByName(n) { return lista([...this.todos()].filter(e => e.getAttribute('name') === n)); }
    get forms() { return this.getElementsByTagName('form'); }
    get images() { return this.getElementsByTagName('img'); }
    get links() { return this.querySelectorAll('a[href]'); }
    get scripts() { return this.getElementsByTagName('script'); }
    write(...l) { if (cargando && lector) lector.s = lector.s.slice(0, lector.i) + l.join('') + lector.s.slice(lector.i); }
    writeln(...l) { this.write(...l, '\n'); }
    open() {} close() {} execCommand() { return false; } hasFocus() { return true; } getSelection() { return null; }
    get cookie() { return ''; }                   // las cookies no se le muestran a ningún guion
    set cookie(_) {}
}
const document = G.document = new Document();
Object.assign(document, {readyState: 'loading', hidden: false, visibilityState: 'visible', currentScript: null, compatMode: 'CSS1Compat', characterSet: 'UTF-8', referrer: '', styleSheets: [], fonts: {ready: Promise.resolve()}, implementation: {hasFeature: () => true, createHTMLDocument() {
    const d = new DocumentFragment(), h = d.appendChild(new HTMLElement('html'));
    d.head = h.appendChild(new HTMLElement('head')); d.body = h.appendChild(new HTMLElement('body'));
    return Object.assign(d, {documentElement: h, createElement: document.createElement, createTextNode: document.createTextNode, createDocumentFragment: document.createDocumentFragment});
}}});
{
    const h = new HTMLElement('html');
    document.head = new HTMLElement('head');
    document.body = new HTMLElement('body');
    document.childNodes.push(h); h.parentNode = document;
    h.childNodes.push(document.head, document.body);
    document.head.parentNode = document.body.parentNode = h;
    document.activeElement = document.body;
}

// ---------------------------------------------------------------- ventana

class URLSearchParams {
    constructor(q = '') {
        const leer = s => { try { return decodeURIComponent(s.replace(/\+/g, ' ')); } catch { return s; } };
        this.l = typeof q === 'string' ? q.replace(/^\?/, '').split('&').filter(Boolean).map(p => { const i = p.indexOf('='); return i < 0 ? [leer(p), ''] : [leer(p.slice(0, i)), leer(p.slice(i + 1))]; }) :
            (q[Symbol.iterator] ? [...q] : Object.entries(q)).map(p => p.map(String));
    }
    get(k) { return this.l.find(p => p[0] === k)?.[1] ?? null; }
    getAll(k) { return this.l.filter(p => p[0] === k).map(p => p[1]); }
    has(k) { return this.l.some(p => p[0] === k); }
    append(k, v) { this.l.push([String(k), String(v)]); }
    delete(k) { this.l = this.l.filter(p => p[0] !== k); }
    set(k, v) { this.delete(k); this.append(k, v); }
    forEach(f) { this.l.forEach(p => f(p[1], p[0], this)); }
    entries() { return this.l[Symbol.iterator](); }
    keys() { return this.l.map(p => p[0])[Symbol.iterator](); }
    values() { return this.l.map(p => p[1])[Symbol.iterator](); }
    [Symbol.iterator]() { return this.entries(); }
    toString() { return this.l.map(p => p.map(x => encodeURIComponent(x).replace(/%20/g, '+')).join('=')).join('&'); }
}
class URL {
    constructor(u, b) {
        u = String(u).trim();
        const P = /^([a-z][a-z\d+.-]*:)(?:\/\/([^\/?#]*))?([^?#]*)(\?[^#]*)?(#.*)?$/i;
        if (!P.test(u)) {
            const m = P.exec(b === undefined ? '' : String(b));
            if (!m) throw new TypeError('Invalid URL');
            const [, e, h, c, q] = m, raiz = `${e}//${h ?? ''}`;
            u = u.startsWith('//') ? e + u : u[0] === '/' ? raiz + u : u[0] === '?' ? raiz + c + u : u[0] === '#' || !u ? raiz + c + (q ?? '') + u : raiz + (c.replace(/[^\/]*$/, '') || '/') + u;
        }
        const [, e, h = '', c, q = '', f = ''] = P.exec(u), hechas = [];
        for (const x of c.split('/')) x === '..' ? hechas.length > 1 && hechas.pop() : x !== '.' && hechas.push(x);
        if (/\/\.\.?$/.test(c)) hechas.push('');
        this.protocol = e.toLowerCase(); this.host = h.toLowerCase(); this.pathname = hechas.join('/') || (h ? '/' : ''); this.hash = f;
        this.searchParams = new URLSearchParams(q);
        this.q = q;
    }
    get search() { const s = this.searchParams.toString(); return s === new URLSearchParams(this.q).toString() ? this.q : s && '?' + s; }
    set search(v) { this.q = v; this.searchParams = new URLSearchParams(v); }
    get hostname() { return this.host.replace(/:\d+$/, ''); }
    get port() { return /:(\d+)$/.exec(this.host)?.[1] ?? ''; }
    get origin() { return `${this.protocol}//${this.host}`; }
    get href() { return `${this.protocol}${this.host || this.protocol === 'file:' ? '//' : ''}${this.host}${this.pathname}${this.search}${this.hash}`; }
    toString() { return this.href; }
    toJSON() { return this.href; }
}
const absoluta = u => { try { return new URL(u, base).href; } catch { return u; } };
const ir = u => { u = String(u); if (absoluta(u).split('#')[0] !== base.split('#')[0] || !u.includes('#')) decir('i', u); };
function mandar(form, boton) {
    const e = form.elements[0];
    sacar_pagina();
    if (e) decir('e', `${e.numero ?? 0}\n${boton?.numero ?? 0}`);
}

G.location = {
    assign: ir, replace: ir, reload() { decir('i', base); }, toString() { return this.href; },
    get href() { return base; }, set href(v) { ir(v); },
};
for (const k of ['protocol', 'host', 'hostname', 'port', 'pathname', 'search', 'hash', 'origin'])
    Object.defineProperty(G.location, k, {get: () => { try { return new URL(base)[k]; } catch { return ''; } }, set: v => { if (k !== 'hash') ir(k === 'search' && v[0] !== '?' ? '?' + v : v); }});

const almacen = () => {                           // vive lo que la página
    const m = new Map(), f = {getItem: k => m.get(String(k)) ?? null, setItem: (k, v) => { m.set(String(k), String(v)); }, removeItem: k => { m.delete(String(k)); }, clear: () => m.clear(), key: i => [...m.keys()][i] ?? null, get length() { return m.size; }};
    return new Proxy(f, {get: (_, k) => k in f ? f[k] : m.get(k), set: (_, k, v) => { m.set(k, String(v)); return true; }});
};
const relojes = new Map();
let reloj = 0;
const poner_reloj = (f, ms, cada, a) => { relojes.set(++reloj, {f: typeof f === 'function' ? f : () => correr(String(f), 'reloj', false), cuando: ahora() + Math.max(cada ? 10 : 0, Number(ms) || 0), cada: cada ? Math.max(10, Number(ms) || 0) : 0, a}); return reloj; };
const setTimeout = (f, ms, ...a) => poner_reloj(f, ms, false, a);
class Mudo { constructor(f) { this.f = f; } observe() {} unobserve() {} disconnect() {} takeRecords() { return []; } }
class IntersectionObserver extends Mudo { observe(e) { setTimeout(() => intentar(this.f, [{target: e, isIntersecting: true, intersectionRatio: 1, boundingClientRect: e.getBoundingClientRect()}], this), 0); } }

for (const k of Object.getOwnPropertyNames(EventTarget.prototype)) if (k !== 'constructor') G[k] = EventTarget.prototype[k].bind(G);
Object.assign(G, {
    window: G, self: G, top: G, parent: G, frames: G, name: '', closed: false, length: 0, opener: null, innerWidth: 1280, innerHeight: 800, outerWidth: 1280, outerHeight: 800, devicePixelRatio: 1, scrollX: 0, scrollY: 0, pageXOffset: 0, pageYOffset: 0,
    screen: {width: 1280, height: 800, availWidth: 1280, availHeight: 800}, isSecureContext: true, origin: '',
    navigator: {userAgent: 'Mozilla/5.0 (X11; Linux x86_64) TutuFind/4', language: 'es-AR', languages: ['es-AR', 'es'], platform: 'Linux x86_64', onLine: true, cookieEnabled: false, vendor: '', appName: 'Netscape', appVersion: '5.0', maxTouchPoints: 0, hardwareConcurrency: 1, sendBeacon: () => false},
    history: {length: 1, state: null, pushState(s) { this.state = s; }, replaceState(s) { this.state = s; }, back: nada, forward: nada, go: nada},
    localStorage: almacen(), sessionStorage: almacen(),
    console: Object.fromEntries('log info warn error debug trace group groupCollapsed groupEnd table time timeEnd assert count dir'.split(' ').map(k => [k, k === 'error' ? e => { try { decir('x', String(e?.stack ? `${e}\n${e.stack}` : e)); } catch {} } : nada])),
    setTimeout, setInterval: (f, ms, ...a) => poner_reloj(f, ms, true, a), clearTimeout: i => { relojes.delete(i); }, clearInterval: i => { relojes.delete(i); },
    requestAnimationFrame: f => setTimeout(() => f(ahora()), 16), cancelAnimationFrame: i => { relojes.delete(i); }, requestIdleCallback: f => setTimeout(() => f({didTimeout: false, timeRemaining: () => 10}), 1), cancelIdleCallback: i => { relojes.delete(i); },
    setImmediate: undefined, alert: s => decir('a', String(s)), confirm: s => { decir('a', String(s)); return false; }, prompt: () => null, print: nada, open: u => { if (u) ir(u); return null; }, close: nada, focus: nada, blur: nada, stop: nada, scrollTo: nada, scrollBy: nada, scroll: nada, postMessage: d => setTimeout(() => G.dispatchEvent(new Event('message', {data: d, source: G, origin: G.origin})), 0),
    matchMedia: q => ({matches: /min-width/.test(q) && !/max-width/.test(q), media: q, addListener: nada, removeListener: nada, addEventListener: nada, removeEventListener: nada}),
    getComputedStyle: e => new Proxy({}, {get: (_, k) => k === 'getPropertyValue' ? n => e.style.getPropertyValue(n) : k === 'display' ? e.style.display || (e.hidden ? 'none' : 'block') : typeof k === 'string' ? e.style[k] : undefined}), getSelection: () => null,
    Event, CustomEvent, EventTarget, Node, Element, HTMLElement, CharacterData, Text, Comment, DocumentFragment, Document, HTMLDocument: Document, DOMTokenList, NodeList: Array, HTMLCollection: Array, URL, URLSearchParams, IntersectionObserver, MutationObserver: Mudo, ResizeObserver: Mudo, PerformanceObserver: Mudo,
    Image: function (w, h) { return document.createElement('img'); }, CSS: {supports: () => false, escape: s => String(s).replace(/[^\w-]/g, '\\$&')},
    customElements: {define: nada, get: nada, whenDefined: () => new Promise(nada)},
    AbortController: class { constructor() { this.signal = Object.assign(new EventTarget(), {aborted: false, throwIfAborted: nada}); } abort() { this.signal.aborted = true; this.signal.dispatchEvent(new Event('abort')); } },
    DOMParser: class { parseFromString(s) { const d = trozo(s); d.body = d.documentElement = d; return d; } },
});
delete G.setImmediate;
G.performance ??= {};
G.performance.now ??= ahora;
for (const k of ['mark', 'measure', 'getEntriesByType', 'getEntriesByName']) G.performance[k] ??= () => [];
for (const k of ['MouseEvent', 'KeyboardEvent', 'InputEvent', 'FocusEvent', 'UIEvent', 'PointerEvent', 'SubmitEvent', 'MessageEvent', 'TouchEvent', 'WheelEvent']) G[k] = class extends Event {};
for (const [k, t] of Object.entries({Input: 'input', TextArea: 'textarea', Select: 'select', Option: 'option', Button: 'button', Form: 'form', Anchor: 'a', Image: 'img', Script: 'script', Div: 'div', Template: 'template', IFrame: 'iframe', Canvas: 'canvas', Media: 'video'}))
    G[`HTML${k}Element`] = class { static [Symbol.hasInstance](e) { return e instanceof Element && e.localName === t; } };
G.SVGElement = class { static [Symbol.hasInstance]() { return false; } };

// ---------------------------------------------------------------- pedidos: solo al sitio de la página, y los revisa la ventana

let pedido = 0;
const esperan = new Map();
function pedir(que, url, tipo, cuerpo, f) {
    esperan.set(++pedido, f);
    decir('s', `${pedido} ${que}\n${String(url).replace(/[\n\r]/g, '')}` + (cuerpo === null ? '' : `\n${tipo}\n${cuerpo}`));
}
class FormData extends URLSearchParams {
    constructor(form) { super(); for (const e of form?.elements ?? []) if (e.name && !e.disabled && !/^(submit|button|file|reset)$/.test(e.type) && (!/^(checkbox|radio)$/.test(e.type) || e.checked)) this.append(e.name, e.value); }
}
G.FormData = FormData;
class Headers {
    constructor(h = {}) { this.m = new Map((h[Symbol.iterator] ? [...h] : Object.entries(h)).map(([k, v]) => [k.toLowerCase(), String(v)])); }
    get(k) { return this.m.get(k.toLowerCase()) ?? null; }
    set(k, v) { this.m.set(k.toLowerCase(), String(v)); }
    append(k, v) { this.set(k, v); }
    has(k) { return this.m.has(k.toLowerCase()); }
    delete(k) { this.m.delete(k.toLowerCase()); }
    forEach(f) { this.m.forEach((v, k) => f(v, k)); }
    [Symbol.iterator]() { return this.m[Symbol.iterator](); }
}
class Response {
    constructor(s = '', {status = 200, headers = {}, url = ''} = {}) { this.s = s ?? ''; this.status = status; this.ok = status >= 200 && status < 300; this.statusText = ''; this.url = url; this.type = 'basic'; this.headers = headers instanceof Headers ? headers : new Headers(headers); }
    async text() { return this.s; }
    async json() { return JSON.parse(this.s); }
    clone() { return new Response(this.s, this); }
}
const TIPOS = /^(application\/(json|x-www-form-urlencoded)|text\/plain)\s*(;\s*charset=utf-8)?$/i;
const lanzar = (url, metodo, tipo, cuerpo, bien, mal) => {
    metodo = metodo.toUpperCase();
    if (cuerpo instanceof URLSearchParams) { cuerpo = cuerpo.toString(); tipo = 'application/x-www-form-urlencoded'; }
    tipo ??= 'text/plain;charset=UTF-8';
    if (!/^(GET|POST)$/.test(metodo) || (metodo === 'POST' && !TIPOS.test(tipo))) return mal();
    pedir('f', url, tipo, metodo === 'POST' ? String(cuerpo ?? '') : null, (estado, t, s) => estado ? bien(estado, t, s) : mal());
};
G.Headers = Headers; G.Response = Response;
G.Request = class { constructor(u, o = {}) { Object.assign(this, o); this.url = String(u.url ?? u); } };
G.fetch = (u, o = {}) => new Promise((si, no) => {
    if (u?.url) { o = {...u, ...o}; u = u.url; }
    lanzar(String(u), o.method ?? 'GET', new Headers(o.headers ?? {}).get('content-type'), o.body,
        (status, t, s) => si(new Response(s, {status, headers: {'content-type': t}, url: absoluta(String(u))})), () => no(new TypeError('Failed to fetch')));
});
G.XMLHttpRequest = class extends EventTarget {
    constructor() { super(); Object.assign(this, {readyState: 0, status: 0, responseText: '', response: '', responseType: '', statusText: '', h: new Headers()}); }
    open(m, u) { this.m = m; this.u = String(u); this.readyState = 1; }
    setRequestHeader(k, v) { this.h.set(k, v); }
    getResponseHeader(k) { return k.toLowerCase() === 'content-type' ? this.t ?? null : null; }
    getAllResponseHeaders() { return this.t ? `content-type: ${this.t}\r\n` : ''; }
    overrideMimeType() {} abort() { this.fin = true; }
    send(c) {
        const listo = (tipo, status, t, s) => {
            if (this.fin) return;
            Object.assign(this, {readyState: 4, status, t, responseText: s});
            this.response = this.responseType === 'json' ? (() => { try { return JSON.parse(s); } catch { return null; } })() : s;
            for (const k of ['readystatechange', tipo, 'loadend']) this.dispatchEvent(new Event(k));
        };
        lanzar(this.u, this.m, this.h.get('content-type'), c, (e, t, s) => listo('load', e, t, s), () => listo('error', 0, '', ''));
    }
};
Object.assign(G.XMLHttpRequest, {UNSENT: 0, OPENED: 1, HEADERS_RECEIVED: 2, LOADING: 3, DONE: 4});

// ---------------------------------------------------------------- lo que llega de la ventana

const evento = (e, tipo, o) => e.dispatchEvent(Object.assign(new Event(tipo, {bubbles: true, cancelable: true, ...o}), {isTrusted: true}));
function tocado(e, de_verdad = true) {
    if (e.disabled) return;
    const caja = e.localName === 'input' && /^(checkbox|radio)$/.test(e.type), era = e.checked;
    const o = {button: 0, buttons: 0, detail: 1, clientX: 1, clientY: 1, which: 1, view: G};
    if (de_verdad) { evento(e, 'pointerdown', o); evento(e, 'mousedown', o); evento(e, 'pointerup', o); evento(e, 'mouseup', o); }
    if (caja) e.checked = e.type === 'radio' || !era;
    tocar();
    if (!evento(e, 'click', o)) { if (caja) e.checked = era; return; }
    if (caja) { evento(e, 'input'); evento(e, 'change'); return; }
    const a = e.closest('a[href],button,input,summary,label');
    if (!a) return;
    if (a.localName === 'a') { if (!/^\s*(#|javascript:)/i.test(a.getAttribute('href'))) decir('i', a.getAttribute('href')); }
    else if (a.localName === 'summary') a.parentNode.toggleAttribute('open');
    else if (a.localName === 'label') { const c = a.htmlFor ? document.getElementById(a.htmlFor) : a.querySelector('input,select,textarea'); if (c && c !== e && /^(checkbox|radio)$/.test(c.type)) tocado(c, false); }
    else if (a.form && /^(submit|image)$/.test(a.type)) a.form.requestSubmit(a);
    else if (a.form && a.type === 'reset') a.form.reset();
}
function cambiado(e) { if (e && e.valor !== e.avisado) { e.avisado = e.valor; evento(e, 'change'); } }
const TECLA = {key: 'Enter', code: 'Enter', keyCode: 13, which: 13, charCode: 13};

function sacar_pagina() {
    cambio = false;
    dicho = ahora();
    antes = numeros; numeros = new Map();
    decir('p', `${oidos}\n<html>${sacar(document.head, true)}${sacar(document.body, true)}</html>`);
}
return {
    oir(que, s) {
        oidos++;
        const i = s.indexOf('\n'), cabeza = i < 0 ? s : s.slice(0, i), resto = i < 0 ? '' : s.slice(i + 1), e = numeros.get(+cabeza) ?? antes.get(+cabeza);
        if (que === 'u') { base = s; G.origin = G.location.origin; }
        else if (que === 'h') { con_viejos = /<script[^>]*\snomodule/i.test(s); lector = new Lector(s); lector.seguir(); }
        else if (que === 'r') { const m = /^(\d+) (\d+) (.*)$/.exec(cabeza), f = esperan.get(+m[1]); esperan.delete(+m[1]); f?.(+m[2], m[3], resto); }
        else if (!e) return;
        else if (que === 'k') { if (e.localName === 'input' || e.localName === 'textarea') { document.activeElement = e; e.avisado = e.valor; evento(e, 'focus', {bubbles: false}); evento(e, 'focusin'); } tocado(e); }
        else if (que === 'v') { const era = cambio; e.value = resto; cambio = era; evento(e, 'input', {data: resto.at(-1), inputType: 'insertText'}); if (e.localName === 'select') evento(e, 'change'); else evento(e, 'keyup', {key: resto.at(-1) ?? 'Backspace'}); }
        else if (que === 'b') { cambiado(e); evento(e, 'blur', {bubbles: false}); evento(e, 'focusout'); }
        else if (que === 'n') {
            const sigue = evento(e, 'keydown', TECLA) & evento(e, 'keypress', TECLA);
            evento(e, 'keyup', TECLA);
            cambiado(e);
            if (!sigue || !e.form) return;
            const b = e.form.elements.find(x => x.type === 'submit' && !x.disabled);
            b ? tocado(b, false) : e.form.requestSubmit();
        }
    },
    // Corre los relojes que ya vencieron, manda la página si cambió, y dice cuántos milisegundos faltan para lo próximo.
    tic() {
        const t = ahora();
        for (const [i, r] of [...relojes]) {
            if (r.cuando > t || !relojes.has(i)) continue;
            if (r.cada) r.cuando = t + r.cada; else relojes.delete(i);
            intentar(r.f, ...r.a);
        }
        let falta = 60000;
        if (cambio && !(cargando && lector?.espera && t - inicio < 3000)) {
            if (ahora() - dicho >= 40) sacar_pagina(); else falta = 40;
        }
        for (const r of relojes.values()) falta = Math.min(falta, r.cuando - ahora());
        return Math.max(0, Math.ceil(falta));
    },
};
})()
