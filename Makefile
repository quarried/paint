system := $(shell uname -s)
VERSION := 0.1.2
version := -DPAINT_VERSION='"$(VERSION)"'
bin := paint
src := src/paint.c $(wildcard src/*.h) Makefile
flags := $(version) -O3 -fno-math-errno -ffp-contract=off -fno-strict-aliasing -Wall -Wno-unused-function
HOSTCC ?= cc

ifeq ($(system),Darwin)
native := -x objective-c -fblocks -DPTM_APPLE -Wl,-headerpad_max_install_names -framework AppKit -framework CoreText -framework ImageIO -framework CoreFoundation -framework CoreGraphics
else ifneq ($(filter MSYS% MINGW% CYGWIN%,$(system)),)
bin := paint.exe
native := -mwindows -static-libgcc -DPTM_DWRITE -DPTM_WIC
image := -lole32
else
pkg = $(shell pkg-config --exists $(1) && echo -DPTM_$(2) && pkg-config --cflags --libs $(1))
image = $(call pkg,fontconfig,FC) $(call pkg,freetype2 harfbuzz,FT) $(call pkg,fribidi,BIDI) $(call pkg,sdl3-image,IMG) \
  $(call pkg,'libheif >= 1.12',HEIF) $(call pkg,'libjxl >= 0.7',JXL) $(call pkg,'libopenjp2 >= 2.3',JP2) $(call pkg,lcms2,LCMS)
endif

.PHONY: all install uninstall pwa clean
all: $(bin) index.html

tmp = set -e; t=$$(mktemp -d); trap 'rm -rf "$$t"' EXIT;
icons = $(HOSTCC) $(version) -DPTM_ICONS -Os -fno-strict-aliasing src/paint.c -o "$$t/icons" -lm;

$(bin): $(src)
	@pkg-config --exists sdl3 || { echo 'Install SDL3 development files and pkg-config'; exit 1; }
	@$(tmp) $(CC) $(flags) $(CFLAGS) -fstack-protector-strong $(native) $< -o "$$t/$@" $(image) $$(pkg-config --cflags --libs sdl3) -lm $(LDFLAGS); mv "$$t/$@" $@
	@echo "Built $@"

index.html: $(src) src/web.html
	@$(tmp) zig cc -target wasm32-wasi -mexec-model=reactor $(flags) -fno-unroll-loops -mllvm -inline-threshold=65 -msimd128 -s \
	  -Wl,--export=malloc,--export=free,-z,stack-size=1048576,--max-memory=2147483648 -o "$$t/w" $<; \
	if command -v zopfli >/dev/null; then zopfli -c --i5 "$$t/w"; else gzip -9nc "$$t/w"; fi > "$$t/g"; \
	base64 < "$$t/g" > "$$t/b"; \
	{ cat src/web.html; printf '<script type=wasm id=w>'; tr -d '\n' < "$$t/b"; echo '</script>'; } > "$$t/$@"; mv "$$t/$@" $@
	@echo "Built $@ ($$(( $$(wc -c < $@) / 1024 )) KiB)"

pwa: index.html
	@$(tmp) $(icons) (cd "$$t" && ./icons) < $<; mkdir -p $@; mv "$$t/index.html" "$$t/paint.webmanifest" "$$t"/paint-*.png "$$t/paint-sw.js" $@/
	@echo "Built pwa/"

install: $(bin)
	@$(tmp) $(icons) sh src/install.sh install "$$t/icons" "$(VERSION)"

uninstall:
	@sh src/install.sh uninstall

clean:
	@rm -f paint paint.exe index.html
	@if test -d pwa && ! test -L pwa; then rm -f pwa/index.html pwa/paint.webmanifest pwa/paint-48.png pwa/paint-192.png pwa/paint-512.png pwa/paint-sw.js; rmdir pwa 2>/dev/null || :; fi
