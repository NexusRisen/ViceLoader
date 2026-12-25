ifndef PS5_PAYLOAD_SDK
$(error PS5_PAYLOAD_SDK is undefined)
endif
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk
# Build against a ps5-payload-sdk with PS5 FW 14.42 kernel offsets.

# Menu image to embed: the rebuilt Vice Custom Mod menu (build ViceMenu first) by default.
MENU_ELF ?= ../ViceMenu/ViceMenu.elf

# Shared menu headers (game_offsets.h, visual_sites.h).
VICE_SRC ?= ../ViceMenu/src

CFLAGS := -std=gnu17 -O2 -Wall -Ibuild -I"$(VICE_SRC)"

all: ViceLoader.elf

# MENU_SYM_<name> offsets of the menu symbols the loader patches/hooks (including g_offs for multi-region).
MENU_SYMS := g_orig g_args g_fnGettimeofday g_fnUtcToLocal g_acq_orig g_offs pad_hook acq_hook script_hook

build/menu_syms.h: $(MENU_ELF)
	@mkdir -p build
	@{ echo "/* generated from $(MENU_ELF) */"; echo "#pragma once"; \
	   for s in $(MENU_SYMS); do \
	       v=`$(NM) $(MENU_ELF) | awk -v s=$$s '$$3 == s { print $$1 }'`; \
	       [ -n "$$v" ] || { echo "missing symbol $$s in $(MENU_ELF)" >&2; exit 1; }; \
	       echo "#define MENU_SYM_$$s 0x$${v}ul"; \
	   done; } > $@

ViceLoader.elf: source/main.c source/region_profiles.h source/menu_blob.S build/menu_syms.h $(MENU_ELF)
	$(CC) $(CFLAGS) -DMENU_ELF='"$(abspath $(MENU_ELF))"' -o $@ source/main.c source/menu_blob.S -lkernel_sys

clean:
	rm -rf build ViceLoader.elf

.PHONY: all clean
