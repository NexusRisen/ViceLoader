# Clang/LLD toolchain (override via CLANG=... LD=... on Linux/Docker or macOS Homebrew).
CLANG ?= clang
LD ?= ld.lld
# Full LTO plus the version script (local: *) internalises and inlines across modules.
# Entry points and loader-written globals (including g_offs for multi-region runtime addresses)
# are kept alive with -u so LTO cannot constant-fold or dead-strip them.
CFLAGS := -Isrc -target x86_64-pc-freebsd12-elf -ffreestanding -fno-builtin -nostdlib -fPIC -O2 -std=gnu17 -mavx2 -mfma -mbmi -mbmi2 -momit-leaf-frame-pointer -flto -Wall -Wextra
KEEP := script_hook pad_hook acq_hook teleport_tick gfx_tick g_orig g_args g_fnGettimeofday g_fnUtcToLocal g_acq_orig g_offs
KEEP += g_evt g_hookLog g_dbgOn g_padTsc g_dbgSig g_dbgX g_dbgW g_dbgY g_dbgThrW g_dbgThrR g_animOn g_iconsOn \
	g_vsDist g_fakeFrames g_fakePad
LDFLAGS := -shared -Bsymbolic --no-undefined -z max-page-size=0x4000 --build-id=none -e menu_entry -T menu.ld $(addprefix -u ,$(KEEP))
SOURCES := $(wildcard src/*.c src/tables/*.c)
OBJECTS := $(patsubst src/%.c,build/%.o,$(SOURCES))

.PHONY: all clean
all: ViceMenu.elf
ViceMenu.elf: $(OBJECTS) menu.ld Makefile
	$(LD) $(LDFLAGS) -o $@ $(OBJECTS)
build/%.o: src/%.c Makefile
	@mkdir -p $(dir $@)
	$(CLANG) $(CFLAGS) -MMD -MP -c $< -o $@
clean:
	rm -rf build ViceMenu.elf
-include $(OBJECTS:.o=.d)
