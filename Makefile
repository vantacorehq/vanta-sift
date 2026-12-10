CC ?= gcc
AR ?= ar
CPPFLAGS ?= -Iinclude
CFLAGS ?= -O3 -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wstrict-prototypes -Werror
ASFLAGS ?= -g
LDFLAGS ?=
BUILD := build
LIBOBJ := $(BUILD)/search.o
CLI_OBJ := $(BUILD)/main.o

.PHONY: all clean test install uninstall benchmark
all: $(BUILD)/vanta-sift $(BUILD)/libvantasift.a

$(BUILD):
	mkdir -p $@

$(LIBOBJ): src/search.S | $(BUILD)
	$(CC) $(ASFLAGS) -c $< -o $@

$(CLI_OBJ): src/main.c include/vanta_sift.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD)/vanta-sift: $(CLI_OBJ) $(LIBOBJ)
	$(CC) $(LDFLAGS) $^ -o $@

$(BUILD)/libvantasift.a: $(LIBOBJ)
	$(AR) rcs $@ $^

$(BUILD)/test-search: tests/test_search.c $(LIBOBJ) include/vanta_sift.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_search.c $(LIBOBJ) $(LDFLAGS) -o $@

$(BUILD)/test-guard-pages: tests/test_guard_pages.c $(LIBOBJ) include/vanta_sift.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_guard_pages.c $(LIBOBJ) $(LDFLAGS) -o $@

test: all $(BUILD)/test-search $(BUILD)/test-guard-pages
	$(BUILD)/test-search
	$(BUILD)/test-guard-pages
	sh tests/test_cli.sh $(BUILD)/vanta-sift

benchmark: all
	@printf 'Generating 64 MiB multi-byte and single-byte search corpora...\n'
	@dd if=/dev/zero of=$(BUILD)/corpus.bin bs=1M count=64 status=none
	@printf 'VANTASIFT_NEEDLE' | dd of=$(BUILD)/corpus.bin bs=1 seek=67108800 conv=notrunc status=none
	@dd if=/dev/zero of=$(BUILD)/byte-corpus.bin bs=1M count=64 status=none
	@printf 'Z' | dd of=$(BUILD)/byte-corpus.bin bs=1 seek=67108863 conv=notrunc status=none
	@printf 'Multi-byte scan — VantaSift:\n'
	@time $(BUILD)/vanta-sift VANTASIFT_NEEDLE $(BUILD)/corpus.bin >/dev/null
	@printf 'Multi-byte scan — GNU grep:\n'
	@time grep -aF VANTASIFT_NEEDLE $(BUILD)/corpus.bin >/dev/null
	@printf 'SSE2 single-byte scan — VantaSift:\n'
	@time $(BUILD)/vanta-sift Z $(BUILD)/byte-corpus.bin >/dev/null
	@printf 'Single-byte scan — GNU grep:\n'
	@time grep -aF Z $(BUILD)/byte-corpus.bin >/dev/null

PREFIX ?= /usr/local
install: all
	install -d $(DESTDIR)$(PREFIX)/bin $(DESTDIR)$(PREFIX)/include $(DESTDIR)$(PREFIX)/lib $(DESTDIR)$(PREFIX)/share/man/man1
	install -m 0755 $(BUILD)/vanta-sift $(DESTDIR)$(PREFIX)/bin/vanta-sift
	install -m 0644 include/vanta_sift.h $(DESTDIR)$(PREFIX)/include/vanta_sift.h
	install -m 0644 $(BUILD)/libvantasift.a $(DESTDIR)$(PREFIX)/lib/libvantasift.a
	install -m 0644 man/vanta-sift.1 $(DESTDIR)$(PREFIX)/share/man/man1/vanta-sift.1

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/vanta-sift $(DESTDIR)$(PREFIX)/include/vanta_sift.h
	rm -f $(DESTDIR)$(PREFIX)/lib/libvantasift.a $(DESTDIR)$(PREFIX)/share/man/man1/vanta-sift.1

clean:
	rm -rf $(BUILD)
