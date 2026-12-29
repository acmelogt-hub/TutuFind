#!/bin/sh
# Pone una plantilla en TutuFind:  sh poner.sh fideos
# Vuelve a lo que tenías antes:    sh poner.sh quitar
set -eu
aqui=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
conf=${XDG_CONFIG_HOME:-$HOME/.config}/tutufind
claves='modo titulos.fuente pestanas.goteo pestanas.lugar inicio.ilustracion estilo.ascii'

lista() { for d in "$aqui"/*/ajustes.conf "$aqui"/vivas/*/plantilla.py; do printf '  %s\n' "$(basename "$(dirname "$d")")"; done; }
viva() { python3 "$aqui/vivas/viva.py" "$1"; }

# Saca de tutufind.conf las líneas de esas claves y suma las del archivo $1. El resto no se toca.
cambiar() {
    nuevo=$(mktemp "$conf/.plantilla.XXXXXX")
    trap 'rm -f "$nuevo"' EXIT
    { awk -v claves="$claves" 'BEGIN { split(claves, c, " "); for (i in c) es[c[i]] = 1 }
        { k = $0; sub(/=.*/, "", k); gsub(/[ \t]/, "", k); if (!(index($0, "=") && k in es)) print }' "$conf/tutufind.conf"
      cat "$1"; } > "$nuevo"
    cat "$nuevo" > "$conf/tutufind.conf"
}

nombre=${1:-}
antes=$conf/antes-de-la-plantilla.conf
mkdir -p "$conf/temas" "$conf/plantillas"
touch "$conf/tutufind.conf"

if [ "$nombre" = quitar ]; then
    if [ -f "$conf/antes-de-la-viva.conf" ]; then viva quitar; exit; fi
    [ -f "$antes" ] || { echo 'No hay ninguna plantilla puesta.' >&2; exit 1; }
    cambiar "$antes"
    rm -f "$antes"
    echo 'Listo: volvió lo que tenías antes.'
    exit
fi
case $nombre in ''|*[!a-z0-9-]*) echo 'Uso: sh poner.sh NOMBRE   (o «quitar»). Las que hay:'; lista; exit 1;; esac
if [ -f "$aqui/vivas/$nombre/plantilla.py" ]; then  # las vivas las maneja su propio programa
    if [ -f "$antes" ]; then cambiar "$antes"; rm -f "$antes"; fi
    viva "$nombre"
    exit
fi
[ -f "$aqui/$nombre/ajustes.conf" ] || { echo "No existe «$nombre». Las que hay:" >&2; lista >&2; exit 1; }

if [ -f "$conf/antes-de-la-viva.conf" ]; then viva quitar > /dev/null; fi

# La primera vez guarda tus ajustes, para poder volver.
if [ ! -f "$antes" ]; then
    awk -v claves="$claves" 'BEGIN { split(claves, c, " "); for (i in c) es[c[i]] = 1 }
        { k = $0; sub(/=.*/, "", k); gsub(/[ \t]/, "", k); if (index($0, "=") && k in es) print }' "$conf/tutufind.conf" > "$antes"
fi
mkdir -p "$conf/plantillas/$nombre"
cp "$aqui/$nombre/goteo.png" "$aqui/$nombre/dibujo.png" "$conf/plantillas/$nombre/"
cp "$aqui/$nombre/$nombre.tema" "$conf/temas/"
ajustes=$(mktemp)
awk -v de='~/.config/tutufind' -v a="$conf" '{ i = index($0, de); if (i) $0 = substr($0, 1, i - 1) a substr($0, i + length(de)); print }' "$aqui/$nombre/ajustes.conf" > "$ajustes"
cambiar "$ajustes"
rm -f "$ajustes"
echo "Listo: «$nombre». Si TutuFind está abierto, cambia solo."
