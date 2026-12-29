# TutuFind: compilar, probar, instalar, desinstalar y empaquetar.
#
#   make               compila tutufind-ventana y, si hay WPE, tutufind-webkit
#   make ventana       solo tutufind-ventana
#   make webkit        solo tutufind-webkit (se saltea con aviso sin wpe-webkit-2.0)
#   make probar        corre herramientas/probar_todo.sh
#   make instalar      instala en $(PREFIX) (por defecto ~/.local); DESTDIR sirve para empaquetar
#   make desinstalar   borra solo lo que instala make instalar
#   make tarball       genera paquete/arch/tutufind-$(TUTUFIND_VERSION).tar.gz desde HEAD
#   make limpiar       borra bin/tutufind-ventana y bin/tutufind-webkit

TUTUFIND_VERSION := 7.0.0

PREFIX ?= $(HOME)/.local
DESTDIR ?=

# Se respetan CFLAGS y LDFLAGS del entorno (makepkg los define); si no, estos.
CFLAGS ?= -O2 -fPIE -fstack-protector-strong -D_FORTIFY_SOURCE=3
LDFLAGS ?= -pie -Wl,-z,relro,-z,now

BIN := bin
VENTANA := $(BIN)/tutufind-ventana
WEBKIT := $(BIN)/tutufind-webkit
VENTANA_FUENTES := $(wildcard ventana/*.c ventana/*.h)

WPE_PAQUETES := wpe-webkit-2.0 wpe-platform-2.0
WEBKIT_OK := $(shell pkg-config --exists $(WPE_PAQUETES) 2>/dev/null && echo si)
WPE_FLAGS := $(shell pkg-config --cflags --libs $(WPE_PAQUETES) 2>/dev/null)

# Rutas de instalación, dentro de DESTDIR.
LIB := $(DESTDIR)$(PREFIX)/lib/tutufind
ICONO_TAM := 256x256

.PHONY: all ventana webkit probar instalar desinstalar tarball limpiar

all: ventana webkit

ventana: $(VENTANA)

$(VENTANA): $(VENTANA_FUENTES)
	$(CC) $(CFLAGS) -o $@ ventana/ventana.c ventana/aparte.c $(LDFLAGS) -lSDL2 -lSDL2_ttf -lSDL2_image -lm

webkit: $(if $(WEBKIT_OK),$(WEBKIT))
	@if [ -z "$(WEBKIT_OK)" ]; then echo "aviso: pkg-config no encuentra $(WPE_PAQUETES); se saltea tutufind-webkit"; fi

$(WEBKIT): $(VENTANA_FUENTES)
	$(CC) $(CFLAGS) -o $@ ventana/webkit.c $(WPE_FLAGS) $(LDFLAGS)

probar: all
	sh herramientas/probar_todo.sh

instalar: all
	install -d "$(LIB)/bin" "$(LIB)/recursos"
	install -m 755 $(BIN)/texto $(BIN)/tutufind-guiones $(BIN)/tutufind $(VENTANA) "$(LIB)/bin/"
	if [ -f $(WEBKIT) ]; then install -m 755 $(WEBKIT) "$(LIB)/bin/"; fi
	cp -R recursos/. "$(LIB)/recursos/"
	install -d "$(DESTDIR)$(PREFIX)/bin"
	ln -sf ../lib/tutufind/bin/tutufind-ventana "$(DESTDIR)$(PREFIX)/bin/tutufind-ventana"
	ln -sf ../lib/tutufind/bin/tutufind-ventana "$(DESTDIR)$(PREFIX)/bin/tutufind-terminal"
	ln -sf ../lib/tutufind/bin/tutufind "$(DESTDIR)$(PREFIX)/bin/tutufind"
	install -d "$(DESTDIR)$(PREFIX)/share/applications" "$(DESTDIR)$(PREFIX)/share/metainfo"
	install -d "$(DESTDIR)$(PREFIX)/share/icons/hicolor/$(ICONO_TAM)/apps" "$(DESTDIR)$(PREFIX)/share/licenses/tutufind"
	install -m 644 paquete/tutufind.desktop "$(DESTDIR)$(PREFIX)/share/applications/tutufind.desktop"
	# Con la ruta entera: el escritorio puede no tener $(PREFIX)/bin en su PATH
	sed -i 's|^Exec=tutufind-ventana|Exec="$(PREFIX)/bin/tutufind-ventana"|' "$(DESTDIR)$(PREFIX)/share/applications/tutufind.desktop"
	install -m 644 paquete/tutufind.metainfo.xml "$(DESTDIR)$(PREFIX)/share/metainfo/tutufind.metainfo.xml"
	install -m 644 marca/icono-256.png "$(DESTDIR)$(PREFIX)/share/icons/hicolor/$(ICONO_TAM)/apps/tutufind.png"
	install -m 644 LICENSE LICENCIAS.txt "$(DESTDIR)$(PREFIX)/share/licenses/tutufind/"

# Borra solo las rutas que instala make instalar; nunca datos del usuario.
desinstalar:
	rm -f "$(LIB)/bin/texto" "$(LIB)/bin/tutufind-guiones" "$(LIB)/bin/tutufind"
	rm -f "$(LIB)/bin/tutufind-ventana" "$(LIB)/bin/tutufind-webkit"
	rm -f $(addprefix $(LIB)/recursos/,$(notdir $(wildcard recursos/*)))
	rm -f "$(DESTDIR)$(PREFIX)/bin/tutufind-ventana" "$(DESTDIR)$(PREFIX)/bin/tutufind-terminal" "$(DESTDIR)$(PREFIX)/bin/tutufind"
	rm -f "$(DESTDIR)$(PREFIX)/share/applications/tutufind.desktop"
	rm -f "$(DESTDIR)$(PREFIX)/share/metainfo/tutufind.metainfo.xml"
	rm -f "$(DESTDIR)$(PREFIX)/share/icons/hicolor/$(ICONO_TAM)/apps/tutufind.png"
	rm -f "$(DESTDIR)$(PREFIX)/share/licenses/tutufind/LICENSE" "$(DESTDIR)$(PREFIX)/share/licenses/tutufind/LICENCIAS.txt"
	-rmdir "$(LIB)/bin" "$(LIB)/recursos" "$(LIB)" "$(DESTDIR)$(PREFIX)/share/licenses/tutufind" 2>/dev/null

tarball:
	git archive --prefix=tutufind-$(TUTUFIND_VERSION)/ -o paquete/arch/tutufind-$(TUTUFIND_VERSION).tar.gz HEAD

limpiar:
	rm -f $(VENTANA) $(WEBKIT)
