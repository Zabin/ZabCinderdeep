CC = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
CFLAGS = -mcpu=arm7tdmi -mthumb -mthumb-interwork -O2 -Wall -Wno-main -ffunction-sections -fno-strict-aliasing -std=gnu11
LDFLAGS = -mcpu=arm7tdmi -mthumb -mthumb-interwork -nostartfiles -T src/gba.ld -Wl,--gc-sections -specs=nosys.specs
SRC = src/main.c src/world.c src/actors.c src/items.c src/ui.c src/sound.c src/art.c
OBJ = $(SRC:src/%.c=build/%.o) build/crt0.o
build/cinderdeep.gba: build/cinderdeep.elf tools/fixheader.py
	$(OBJCOPY) -O binary $< $@
	python3 tools/fixheader.py $@
build/cinderdeep.elf: $(OBJ) src/gba.ld
	$(CC) $(LDFLAGS) -o $@ $(OBJ)
build/%.o: src/%.c src/common.h src/gba.h src/art.h
	@mkdir -p build
	$(CC) $(CFLAGS) -c $< -o $@
build/crt0.o: src/crt0.s
	$(CC) -mcpu=arm7tdmi -c $< -o $@
src/art.c src/art.h: tools/make_art.py tools/font5x7.py
	python3 tools/make_art.py
clean:
	rm -f build/*.o build/*.elf build/*.gba
