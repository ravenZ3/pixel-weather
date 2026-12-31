PREFIX ?= $(HOME)/.local
CFLAGS ?= -O3 -fno-math-errno
# layer-shell has to be linked before GTK's Wayland library
PKGS = gtk4-layer-shell-0 gtk4 gtk4-wayland gtk4-x11 json-glib-1.0 x11

SOURCES := $(wildcard src/*.c src/*/*.c)
OBJECTS := $(SOURCES:src/%.c=build/%.o)
PKG_CFLAGS = $(eval PKG_CFLAGS := $$(shell pkg-config --cflags $(PKGS)))$(PKG_CFLAGS)

pixel-weather: $(OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^ $$(pkg-config --libs $(PKGS)) -lm

build/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -Wall -Wextra -Wshadow -Isrc -MMD -MP $(PKG_CFLAGS) -c -o $@ $<

build/test: tests/test.c $(filter-out build/main.o,$(OBJECTS))
	$(CC) $(CPPFLAGS) $(CFLAGS) -Wall -Wextra -Isrc $(PKG_CFLAGS) $(LDFLAGS) -o $@ $^ $$(pkg-config --libs $(PKGS)) -lm

check: build/test
	build/test --quiet

install: pixel-weather
	install -Dm755 pixel-weather $(DESTDIR)$(PREFIX)/bin/pixel-weather

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/pixel-weather

clean:
	rm -rf pixel-weather build

-include $(OBJECTS:.o=.d)

.PHONY: check install uninstall clean
