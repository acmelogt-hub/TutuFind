#!/bin/sh
# Corre todas las pruebas de herramientas/ en tres tandas, con nice -n 10, y resume el resultado.
# Usage: sh herramientas/probar_todo.sh   (desde cualquier lugar; cada prueba pide lo suyo: Xvfb, xdotool, rustc, WebKit)
# Si algo falla, deja las salidas completas en la carpeta temporal que imprime.
set -u
root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
cd "$root"

prueba() {
    # nombre, comando...: corre el comando con nice y guarda su salida, su código y sus segundos
    nombre=$1
    shift
    inicio=$(date +%s)
    nice -n 10 "$@" > "$work/$nombre.txt" 2>&1
    echo "$?" > "$work/$nombre.codigo"
    echo "$(( $(date +%s) - inicio ))" > "$work/$nombre.segundos"
}

fallas_total=0

resumen() {
    # nombre: cuenta las líneas ok y FALLA, y muestra cada FALLA con su prueba
    nombre=$1
    codigo=$(cat "$work/$nombre.codigo")
    segundos=$(cat "$work/$nombre.segundos")
    ok=$(grep -c '^ok' "$work/$nombre.txt")
    fallas=$(grep -c '^FALLA' "$work/$nombre.txt")
    if [ "$codigo" != 0 ] && [ "$fallas" = 0 ]; then
        fallas=1
        echo "FALLA $nombre: salió con código $codigo"
    fi
    echo "$nombre: $ok ok, $fallas fallas, $segundos segundos"
    grep '^AVISO' "$work/$nombre.txt" | sed "s/^/  /" || true
    grep '^FALLA' "$work/$nombre.txt" | sed "s/^/  $nombre: /" || true
    fallas_total=$((fallas_total + fallas))
}

# En tres tandas parejas: cada una espera a la anterior, para no cargar la PC ni falsear los tiempos
prueba probar.sh sh "$root/herramientas/probar.sh" &
prueba probar_ventana python3 -I "$root/herramientas/probar_ventana.py" &
# Sin WebKit no hay bin/tutufind-webkit que probar: se saltea. Con WebKit instalado, se prueba igual.
if [ -x "${WEBKIT:-$root/bin/tutufind-webkit}" ] || pkg-config --exists wpe-webkit-2.0 wpe-platform-2.0 2>/dev/null; then
    prueba probar_webkit python3 -I "$root/herramientas/probar_webkit.py" &
else
    echo "AVISO: probar_webkit salteada: falta WebKit (wpe-webkit-2.0 y wpe-platform-2.0)" > "$work/probar_webkit.txt"
    echo 0 > "$work/probar_webkit.codigo"
    echo 0 > "$work/probar_webkit.segundos"
fi
wait
prueba probar_union python3 -I "$root/herramientas/probar_union.py" &
prueba probar_red python3 -I "$root/herramientas/probar_red.py" &
prueba probar_aparte python3 -I "$root/herramientas/probar_aparte.py" &
prueba encierro sh -c 'gcc -o "$1/encierro" "$2" && "$1/encierro"' sh "$work" "$root/herramientas/probar_encierro.c" &
wait
prueba probar_guiones python3 -I "$root/herramientas/probar_guiones.py" &
prueba probar_uso python3 -I "$root/herramientas/probar_uso.py" &
prueba probar_terminal python3 -I "$root/herramientas/probar_terminal.py" &
wait

for nombre in probar.sh probar_ventana probar_union probar_webkit probar_guiones probar_aparte probar_red encierro probar_uso probar_terminal; do
    resumen "$nombre"
done

if [ "$fallas_total" = 0 ]; then
    rm -rf "$work"
    echo "todo ok"
    exit 0
fi
echo "fallas: $fallas_total (salidas completas en $work)"
exit 1
