# SPDX-License-Identifier: GPL-2.0+
#
# borzoi Support
#
# Copyright (C) 2026 Vladislav Khmelevskii <och95v@gmail.com>

obj-y	:= borzoi.o borzoi_lcd.o borzoi_scoop.o borzoi_keyboard.o borzoi_nand.o borzoi_pcmcia.o

extra-y := borzoi-header.bin

$(obj)/borzoi-header.bin: $(obj)/borzoi-header.o
	$(OBJCOPY) -O binary $< $@
