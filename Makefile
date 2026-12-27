TARGET := kohlanta
ARM7 := $(firstword $(wildcard $(DEVKITPRO)/calico/bin/ds7_maine.elf $(DEVKITPRO)/libnds/default.elf))
CC := $(DEVKITARM)/bin/arm-none-eabi-gcc
CFLAGS := -O2 -mthumb -mthumb-interwork -march=armv5te -mtune=arm946e-s -D__NDS__ -D__ARM9__ -DARM9 -I$(DEVKITPRO)/libnds/include -I$(DEVKITPRO)/calico/include
LDFLAGS := -specs=ds_arm9.specs -L$(DEVKITPRO)/libnds/lib -L$(DEVKITPRO)/calico/lib -lnds9
ifneq ($(wildcard $(DEVKITPRO)/calico/lib/libcalico_ds9.a),)
LDFLAGS += -lcalico_ds9
endif

all: $(TARGET).nds

$(TARGET).elf: source/main.c
	$(CC) $(CFLAGS) source/main.c $(LDFLAGS) -o $@

$(TARGET).nds: $(TARGET).elf
	ndstool -c $@ -9 $< -7 $(ARM7) -b $(DEVKITPRO)/libnds/icon.bmp "Koh-Lanta DS;Prototype;Perso" 2>/dev/null || ndstool -c $@ -9 $< -7 $(ARM7)

clean:
	rm -f *.elf *.nds
