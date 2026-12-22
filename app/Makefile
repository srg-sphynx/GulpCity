APP_NAME   := gulpcity
# The launcher enters every app in Thumb state, so the SDK and its entry point are built the
# usual way (Thumb, no FP). Only the game itself is ARM code using the VFP unit; it is
# compiled apart, below, and linked in as a library.
SRCS       := ../../sdk/hb_blob_mem.c
GL_SURFACE := 1
CHECK_NO_THUMB_FP := 1
EXTRA_CFLAGS := -mword-relocations -fno-tree-loop-distribute-patterns
LDLIBS_LVGL := build/libgulp.a
include ../../sdk/hb_app.mk

GAME_CFLAGS := -marm -mcpu=cortex-a5 -mfloat-abi=softfp -mfpu=vfpv3-d16 -mword-relocations -O2 \
               -ffp-contract=off -fno-math-errno -fno-pic -fno-builtin -ffreestanding -fno-common -fno-jump-tables \
               -fno-strict-aliasing -fno-tree-loop-distribute-patterns -fno-optimize-sibling-calls \
               -ffunction-sections -fdata-sections -Wall -Wextra -Wno-unused-function -Wno-missing-braces \
               -Wno-missing-field-initializers -Wno-misleading-indentation \
               -I../../sdk -I../../sdk/freestanding -DHB_GL_SURFACE_APP -DHB_LV_RELOC
build/libgulp.a: core/gulp.c nano/gulpcity.c $(wildcard core/*.h) Makefile
	@mkdir -p build
	$(CC) $(GAME_CFLAGS) -c core/gulp.c -o build/game.o
	$(CC) $(GAME_CFLAGS) -c nano/gulpcity.c -o build/nano.o
	rm -f $@ && $(AR) crs $@ build/game.o build/nano.o

# An ARM entry point restarts the iPod the moment the app is opened (it did once), so refuse it.
all: check-entry
check-entry: $(APP_OUT)
	@python3 host/entry.py $(APP_OUT)
.PHONY: check-entry

# Repaint the art and rebuild the models (needs only clang): make art
art:
	clang -O2 art/mkassets.c -o /tmp/gulpcity-mkassets -lm && /tmp/gulpcity-mkassets core/assets.h
.PHONY: art
