/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Borzoi board configuration
 *
 * Copyright (C) 2026 Vladislav Khmelevskii <och95v@gmail.com>
 */

#include <asm/io.h>
#include <asm/arch/pxa-regs.h>
#include <common.h>
#include <lcd.h>

#include "board.h"

DECLARE_GLOBAL_DATA_PTR;

int dram_init(void)
{
    gd->ram_size = PHYS_SDRAM_1_SIZE;
    return 0;
}

int board_init(void)
{
	gd->bd->bi_arch_number = MACH_TYPE_BORZOI;
	gd->bd->bi_boot_params = 0xa0000100;

    /* TODO Prevents PDA from turning off during boot */
    writel(0, PCFR);

    /* TODO LCD fb is in cacheble zone */
    lcd_set_flush_dcache(1);

    scoop_init();

    return 0;
}
