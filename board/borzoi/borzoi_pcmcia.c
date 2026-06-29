/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * PCMCIA/CompactFlash support for sharp zaurus
 *
 * Copyright (C) 2026 Vladislav Khmelevskii <och95v@gmail.com>
 *
 * Based on linux pxa_sharpsl and pxa2xx_base pcmcia drivers
 * (C) Copyright 2001 Lineo Japan, Inc.
 * Copyright (c) 2004-2005 Richard Purdie
 * (c) Ian Molton (spyro@f2s.com) 2003
 * (c) Stefan Eletzhofer (stefan.eletzhofer@inquant.de) 2003,4
 */

#include <asm/arch/pxa-regs.h>
#include <asm/io.h>
#include <ata.h>
#include <common.h>
#include <ide.h>

#include "board.h"

#define BORZOI_NUM_SOCKETS  2

#ifdef CONFIG_BORZOI_SLOT0_IS_CF
#define BORZOI_SLOT0_TYPE  BORZOI_DEV_CF
#else
#define BORZOI_SLOT0_TYPE  BORZOI_DEV_HDD
#endif

#ifdef CONFIG_BORZOI_SLOT1_IS_CF
#define BORZOI_SLOT1_TYPE  BORZOI_DEV_CF
#else
#define BORZOI_SLOT1_TYPE  BORZOI_DEV_HDD
#endif

#define PCMCIA_PART_SP   0x04000000
#define PCMCIA_SOCK_SP   (4 * PCMCIA_PART_SP)
#define PCMCIA_BASE(nr)  (0x20000000 + (nr) * PCMCIA_SOCK_SP)
#define PCMCIA_IO(nr)    (PCMCIA_BASE(nr))
#define PCMCIA_ATTR(nr)  (PCMCIA_BASE(nr) + 2 * PCMCIA_PART_SP)
#define PCMCIA_MEM(nr)   (PCMCIA_BASE(nr) + 3 * PCMCIA_PART_SP)

// mem_clk in 10khz. Borzoi: Mem clock 208 MHz -> 20800.
#define MEM_CLK_10KHZ    20800

#ifndef MECR_CIT
#define MECR_CIT  (1 << 1)   /* Card Is There */
#endif

#ifndef MECR_NOS
#define MECR_NOS  (1 << 0)   /* Number Of Sockets (1 = два сокета) */
#endif

// Card Information Structure bytes
#define CISTPL_FUNCID        0x21
#define CISTPL_END           0xFF
#define CISTPL_FUNCID_FIXED  0x04

/* Setup PCMCIA timings */

#define MCXX_SETUP_MASK  0x7f
#define MCXX_ASST_MASK   0x1f
#define MCXX_HOLD_MASK   0x3f
#define MCXX_SETUP_SHIFT 0
#define MCXX_ASST_SHIFT  7
#define MCXX_HOLD_SHIFT  14

static unsigned long mcmem_reg(int sock) { return sock ? MCMEM1 : MCMEM0; }
static unsigned long mcatt_reg(int sock) { return sock ? MCATT1 : MCATT0; }
static unsigned long mcio_reg(int sock)  { return sock ? MCIO1  : MCIO0;  }

static unsigned int mcxx_setup(unsigned int ns, unsigned int clk)
{
	unsigned int code = ns * clk;
	return (code / 100000) + ((code % 100000) ? 1 : 0) - 1;
}

static unsigned int mcxx_asst(unsigned int ns, unsigned int clk)
{
	unsigned int code = ns * clk;
	return (code / 300000) + ((code % 300000) ? 1 : 0) + 1;
}

static unsigned int mcxx_hold(unsigned int ns, unsigned int clk)
{
	unsigned int code = ns * clk;
	return (code / 300000) + ((code % 300000) ? 1 : 0) - 1;
}

static unsigned int mcxx_val(unsigned int ns, unsigned int clk)
{
	return ((mcxx_setup(ns, clk) & MCXX_SETUP_MASK) << MCXX_SETUP_SHIFT)
	     | ((mcxx_asst(ns, clk)  & MCXX_ASST_MASK)  << MCXX_ASST_SHIFT)
	     | ((mcxx_hold(ns, clk)  & MCXX_HOLD_MASK)  << MCXX_HOLD_SHIFT);
}

static void pcmcia_set_timing(int sock)
{
	writel(mcxx_val(300, MEM_CLK_10KHZ), mcmem_reg(sock));
	writel(mcxx_val(300, MEM_CLK_10KHZ), mcatt_reg(sock));
	writel(mcxx_val(165, MEM_CLK_10KHZ), mcio_reg(sock));
}

enum borzoi_dev_type {
	BORZOI_DEV_CF  = 0,
	BORZOI_DEV_HDD = 1,
};

static const enum borzoi_dev_type borzoi_slot_type[BORZOI_NUM_SOCKETS] = {
	BORZOI_SLOT0_TYPE,   /* Slot 0 external */
	BORZOI_SLOT1_TYPE,   /* Slot 1 internal */
};

static void pcmcia_power_on(int sock, enum borzoi_dev_type type)
{
	unsigned short cpr_vcc;

	// 3v for microdrive, 5v for CF
	cpr_vcc = (type == BORZOI_DEV_HDD) ? SCP_CPR_CF_3V : SCP_CPR_CF_5V;

	if (sock == 0) {
		// SD_CF power enable only for external slot
		set_scoop_gpio(SCP_SD_CF_POWER);
		mdelay(5);
		reset_scoop_cpr(SCP_CPR_OUT | SCP_CPR_CF_3V | SCP_CPR_CF_5V);
		set_scoop_cpr(SCP_CPR_OUT | cpr_vcc);
	} else {
		reset_scoop2_cpr(SCP_CPR_OUT | SCP_CPR_CF_3V | SCP_CPR_CF_5V);
		set_scoop2_cpr(SCP_CPR_OUT | cpr_vcc);
	}

	mdelay(type == BORZOI_DEV_HDD ? 100 : 50);
}

static int pcmcia_wait_ata_ready(int sock)
{
	unsigned long base = PCMCIA_MEM(sock);
	unsigned char status;
	int timeout;

	for (timeout = 0; timeout < 10000; timeout++) {
		status = readb(base + ATA_STATUS);   /* base + 7 */

		if (!(status & ATA_STAT_BUSY)) {
			if (status & ATA_STAT_READY)
				return 0;
		}

		mdelay(1);
	}

	printf("PCMCIA socket %d: ATA spin-up timeout (status=0x%02x)\n",
	       sock, status);
	return -1;
}

static void pcmcia_reset_assert(int sock)
{
	if (sock == 0)
		scoop_card_control(SCP_CCR_RESET);
	else
		scoop2_card_control(SCP_CCR_RESET);
}

static void pcmcia_reset_deassert(int sock)
{
	if (sock == 0)
		scoop_card_control(SCP_CCR_OK);
	else
		scoop2_card_control(SCP_CCR_OK);
}

static void pcmcia_reset(int sock)
{
	pcmcia_reset_assert(sock);
	mdelay(10);
	pcmcia_reset_deassert(sock);
	mdelay(20);
}

static int pcmcia_card_status(int sock)
{
	return  (sock == 0) ? scoop_card_status() : scoop2_card_status();
}

static int pcmcia_card_present(int sock)
{
	return (pcmcia_card_status(sock) & SCP_CSR_DETECT) ? 0 : 1;
}

static int pcmcia_card_ready(int sock)
{
	return (pcmcia_card_status(sock) & SCP_CSR_READY);
}

// Card Information Structure
static unsigned char cis_readb(unsigned long attr_base, unsigned int idx)
{
	return readb(attr_base + idx * 2);
}

static int pcmcia_card_funcid(int sock)
{
	unsigned long attr = PCMCIA_ATTR(sock);
	unsigned int pos = 0;
	int guard;

	for (guard = 0; guard < 64; guard++) {
		unsigned char code = cis_readb(attr, pos);
		unsigned char link;

		if (code == CISTPL_END)
			return -1;

		if (code == CISTPL_FUNCID)
			return cis_readb(attr, pos + 2);

		link = cis_readb(attr, pos + 1);
		if (link == 0xFF)
			return -1;

		pos += 2 + link;
	}

	return -1;
}

static int pcmcia_card_is_storage(int sock)
{
	int funcid = pcmcia_card_funcid(sock);

	if (funcid < 0)
		return 1;

	return (funcid == CISTPL_FUNCID_FIXED) ? 1 : 0;
}

static int borzoi_pcmcia_init(int sock, enum borzoi_dev_type type)
{
	int timeout;

	if (sock < 0 || sock >= BORZOI_NUM_SOCKETS)
		return -1;

	// Enable PCMCIA for both slots
	writel(MECR_CIT | MECR_NOS, MECR);

	// Set timings
	pcmcia_set_timing(sock);

	// Check PCMCIA present
	if (!pcmcia_card_present(sock)) {
		debug("PCMCIA socket %d: no card\n", sock);
		return -1;
	}

	// Power on card
	pcmcia_power_on(sock, type);

	// Reset card
	pcmcia_reset(sock);

	// Wait for card ready
	for (timeout = 0; timeout < 1000; timeout++) {
		if (pcmcia_card_ready(sock))
			break;
		mdelay(1);
	}

	if (!pcmcia_card_ready(sock)) {
		printf("PCMCIA socket %d: card not ready (CSR=0x%04x)\n",
		       sock, pcmcia_card_status(sock));
		return -1;
	}

	// Only storage cards are currently supported
	if (!pcmcia_card_is_storage(sock)) {
		printf("PCMCIA socket %d: not a storage card "
		       "(funcid=%d), skipping\n",
		       sock, pcmcia_card_funcid(sock));
		return -1;
	}

	// Wait for hdd speen up
	if (type == BORZOI_DEV_HDD) {
		if (pcmcia_wait_ata_ready(sock) < 0)
			return -1;
	}

	debug("PCMCIA socket %d: %s ready (task file in Common Mem 0x%08lx)\n",
	       sock, (type == BORZOI_DEV_HDD) ? "HDD" : "CF",
	       (unsigned long)PCMCIA_MEM(sock));
	return 0;
}

static int base_to_sock(unsigned long base)
{
	int s;

	for (s = 0; s < BORZOI_NUM_SOCKETS; s++)
		if (base == (unsigned long)PCMCIA_MEM(s))
			return s;
	return -1;
}

// Override ide weak implementation to support presens and card type check
unsigned char ide_inb(int dev, int port)
{
	unsigned long base = ATA_CURR_BASE(dev);
	int sock = base_to_sock(base);
	unsigned char val;

	// Check if card is here and it is memory, otherwise remove non busy/ready
	if (port == ATA_STATUS) {
		if (sock >= 0 &&
            (!pcmcia_card_present(sock) || !pcmcia_card_is_storage(sock)))
			return 0x00;
	}

	val = readb(base + port);
	return val;
}

// Pre init hook
int ide_preinit(void)
{
	int sock;

	for (sock = 0; sock < BORZOI_NUM_SOCKETS; sock++)
		borzoi_pcmcia_init(sock, borzoi_slot_type[sock]);

	return 0;
}

// Reset hook called on ide_init
void ide_set_reset(int idereset)
{
	int sock;

	for (sock = 0; sock < BORZOI_NUM_SOCKETS; sock++) {
		if (!pcmcia_card_present(sock))
			continue;

		if (idereset)
			pcmcia_reset_assert(sock);
		else
			pcmcia_reset_deassert(sock);
	}
}

// Call in loop to detect changes
void ide_detect(void)
{
#ifdef CONFIG_CMD_IDE
#define IDE_DEBOUNCE  10
	static int ins_count[BORZOI_NUM_SOCKETS];
	static int initialized;
	int sock;
	int changed = 0;

	if (!initialized) {
		for (sock = 0; sock < BORZOI_NUM_SOCKETS; sock++)
			ins_count[sock] =
				pcmcia_card_present(sock) ? IDE_DEBOUNCE : 0;
		initialized = 1;
		return;
	}

	for (sock = 0; sock < BORZOI_NUM_SOCKETS; sock++) {
		int present = pcmcia_card_present(sock);

		if (present) {
			if (ins_count[sock] < IDE_DEBOUNCE) {
				if (++ins_count[sock] == IDE_DEBOUNCE) {
					printf("IDE: card inserted in socket %d\n",
					       sock);
					changed = 1;
				}
			}
		} else {
			if (ins_count[sock] >= IDE_DEBOUNCE) {
				printf("IDE: card removed from socket %d\n",
				       sock);
				changed = 1;
			}
			ins_count[sock] = 0;
		}
	}

	if (changed)
		ide_init();

#undef IDE_DEBOUNCE
#endif
}
