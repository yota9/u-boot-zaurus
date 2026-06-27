/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Sharp zaurus NAND driver
 *
 * Copyright (C) 2026 Vladislav Khmelevskii <och95v@gmail.com>
 *
 * Based on linux nand sharpsl driver
 *  Copyright (C) 2004 Richard Purdie
 *  Copyright (C) 2008 Dmitry Baryshkov
 */

#include <common.h>
#include <nand.h>
#include <linux/mtd/rawnand.h>
#include <linux/mtd/nand_ecc.h>
#include <asm/io.h>

#define ECCLPLB		0x00	/* line parity 7 - 0 bit */
#define ECCLPUB		0x04	/* line parity 15 - 8 bit */
#define ECCCP		0x08	/* column parity 5 - 0 bit */
#define ECCCNTR		0x0C	/* ECC byte counter */
#define ECCCLRR		0x10	/* clear ECC */
#define FLASHIO		0x14	/* Flash I/O */
#define FLASHCTL	0x18	/* Flash Control */

/* Flash control bit */
#define FLRYBY		(1 << 5)
#define FLCE1		(1 << 4)
#define FLWP		(1 << 3)
#define FLALE		(1 << 2)
#define FLCLE		(1 << 1)
#define FLCE0		(1 << 0)

static void __iomem *borzoi_nand_io;   /* база CPLD (= CONFIG_SYS_NAND_BASE) */

static struct nand_ecclayout borzoi_nand_oob = {
	.eccbytes = 24,
	.eccpos = {
		 5,  1,  2,  3,  6,  7,
		0x15, 0x11, 0x12, 0x13, 0x16, 0x17,
		0x25, 0x21, 0x22, 0x23, 0x26, 0x27,
		0x35, 0x31, 0x32, 0x33, 0x36, 0x37,
	},
	.oobfree = {
		{ .offset = 8,    .length = 9 },
		{ .offset = 0x18, .length = 9 },
		{ .offset = 0x28, .length = 9 },
		{ .offset = 0x38, .length = 8 },
	},
};

static void borzoi_nand_hwcontrol(struct mtd_info *mtd, int cmd,
				  unsigned int ctrl)
{
	struct nand_chip *chip = mtd_to_nand(mtd);

	if (ctrl & NAND_CTRL_CHANGE) {
		unsigned char bits = ctrl & 0x07;

		bits |= (ctrl & 0x01) << 4;
		bits ^= 0x11;

		writeb((readb(borzoi_nand_io + FLASHCTL) & ~0x17) | bits,
		       borzoi_nand_io + FLASHCTL);
	}

	if (cmd != NAND_CMD_NONE)
		writeb(cmd, chip->IO_ADDR_W);
}

static int borzoi_nand_dev_ready(struct mtd_info *mtd)
{
	return !((readb(borzoi_nand_io + FLASHCTL) & FLRYBY) == 0);
}

static void borzoi_nand_enable_hwecc(struct mtd_info *mtd, int mode)
{
	writeb(0, borzoi_nand_io + ECCCLRR);
}

static int borzoi_nand_calculate_ecc(struct mtd_info *mtd,
				     const u_char *dat, u_char *ecc_code)
{
	ecc_code[0] = ~readb(borzoi_nand_io + ECCLPUB);
	ecc_code[1] = ~readb(borzoi_nand_io + ECCLPLB);
	ecc_code[2] = (~readb(borzoi_nand_io + ECCCP) << 2) | 0x03;
	return readb(borzoi_nand_io + ECCCNTR) != 0;
}

int board_nand_init(struct nand_chip *this)
{
	borzoi_nand_io = this->IO_ADDR_W;

	writeb(readb(borzoi_nand_io + FLASHCTL) | FLWP,
	       borzoi_nand_io + FLASHCTL);

	/* IO lines NAND */
	this->IO_ADDR_R = borzoi_nand_io + FLASHIO;
	this->IO_ADDR_W = borzoi_nand_io + FLASHIO;

	/* hardware control */
	this->cmd_ctrl = borzoi_nand_hwcontrol;
	this->dev_ready = borzoi_nand_dev_ready;
	this->chip_delay = 15;

	/* hardware ECC */
	this->ecc.mode = NAND_ECC_HW;
	this->ecc.size = 256;
	this->ecc.bytes = 3;
	this->ecc.strength = 1;
	this->ecc.hwctl = borzoi_nand_enable_hwecc;
	this->ecc.calculate = borzoi_nand_calculate_ecc;
	this->ecc.correct = nand_correct_data;

	this->ecc.layout = &borzoi_nand_oob;

	return 0;
}
