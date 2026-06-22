/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * borzoi board configuration
 *
 * Copyright (C) 2026 Vladislav Khmelevskii <och95v@gmail.com>
 */

#ifndef __CONFIG_H
#define __CONFIG_H

#define CONFIG_MACH_TYPE		MACH_TYPE_BORZOI
#define CONFIG_CPU_PXA27X		1
#define CONFIG_BOARD_SIZE_LIMIT		0x13C000

#define CONFIG_PXA2XX_SKIP_DRAM_INIT 		true /* DRAM is inited by sharp bootloader */
#define PHYS_SDRAM_1			0xa0000000 /* SDRAM Bank #1 */
#define PHYS_SDRAM_1_SIZE		0x04000000 /* 64 MB */
#define CONFIG_SYS_SDRAM_BASE	PHYS_SDRAM_1

#define CONFIG_SYS_MEM_TOP_HIDE 0x100000 /* Reserve 1MB for stack below */
#define CONFIG_SYS_INIT_SP_ADDR 0xa3FFFF00
#define CONFIG_ENV_SIZE		0x40000 /* Default value */
#define CONFIG_SYS_LOAD_ADDR    0xa1000000 /* ~16 MB offset to load other images */
#define CONFIG_SYS_MALLOC_LEN	(512 * 1024)

/* GPIO */
/* GPDR - GPIO pin direction registers, sets if pin is input or output */
#define CONFIG_SYS_GPDR0_VAL    0xDF800000
#define CONFIG_SYS_GPDR1_VAL    0xFCFF8001
#define CONFIG_SYS_GPDR2_VAL    0x01A1FFFF
#define CONFIG_SYS_GPDR3_VAL    0x00041980
/* GAFR - GPIO alternate function registers
 * 0b00 - Normal pin
 * 0b01 - Alt function 1
 * 0b10 - Alt function 2
 * 0b11 - Alt function 3 */
#define CONFIG_SYS_GAFR0_L_VAL  0x00000000
#define CONFIG_SYS_GAFR0_U_VAL  0x59000050
#define CONFIG_SYS_GAFR1_L_VAL  0x60000002
#define CONFIG_SYS_GAFR1_U_VAL  0xAAA5A0AA
#define CONFIG_SYS_GAFR2_L_VAL	0xAAAAAAAA
#define CONFIG_SYS_GAFR2_U_VAL  0x01005402
#define CONFIG_SYS_GAFR3_L_VAL  0x54013000
#define CONFIG_SYS_GAFR3_U_VAL  0x00001401
/* GPSR - GPIO Pin Output Set registers, sets output pins to high*/
#define CONFIG_SYS_GPSR0_VAL 0
#define CONFIG_SYS_GPSR1_VAL 0
#define CONFIG_SYS_GPSR2_VAL 0
#define CONFIG_SYS_GPSR3_VAL 0
/* GPCR - GPIO Pin Output Clear registers, sets output pins to low */
#define CONFIG_SYS_GPCR0_VAL 0
#define CONFIG_SYS_GPCR1_VAL 0
#define CONFIG_SYS_GPCR2_VAL 0
#define CONFIG_SYS_GPCR3_VAL 0
/* PSSR - Power Manager Sleep Status Register, enable pins */
#define CONFIG_SYS_PSSR_VAL		0x30

/* TODO CCCR, CKEN clocks */
#define CONFIG_PXA2XX_SKIP_CLOCK_SETUP true

/* Enable full uart */
#define CONFIG_FFUART

/* Enable LCD */
#ifdef CONFIG_LCD
#define CONFIG_PXA_LCD
#define CONFIG_BORZOI_LCD
#define CONFIG_LCD_ROTATION
#define LCD_BPP  LCD_COLOR16
#endif

/* Enable keyboard */
#define CONFIG_KEYBOARD

#define CONFIG_EXTRA_ENV_SETTINGS \
    "stdin=bkeyboard\0" \
    "stdout=lcd\0" \
    "stderr=lcd\0"

#endif /* __CONFIG_H */
