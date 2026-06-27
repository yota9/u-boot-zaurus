/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Borzoi keyboard driver
 *
 * Copyright (C) 2026 Vladislav Khmelevskii <och95v@gmail.com>
 *
 * Based on linux corgi_keyb driver.
 * (C) Copyright 2001 Lineo Japan, Inc.
 */

#include <common.h>
#include <stdio_dev.h>
#include <asm/io.h>
#include <asm/arch/pxa-regs.h>
#include <mmc.h>

#include "board.h"

#define G0_STROBE  0x0f800000u
#define G1_STROBE  0x00100000u
#define G2_STROBE  0x01000000u
#define G3_STROBE  0x00041880u

#define _GPSR0 0x40E00018u
#define _GPSR1 0x40E0001Cu
#define _GPSR2 0x40E00020u
#define _GPSR3 0x40E00118u
#define _GPCR0 0x40E00024u
#define _GPCR1 0x40E00028u
#define _GPCR2 0x40E0002Cu
#define _GPCR3 0x40E00124u
#define _GPDR0 0x40E0000Cu
#define _GPDR1 0x40E00010u
#define _GPDR2 0x40E00014u
#define _GPDR3 0x40E0010Cu

#define KB_COLS 12
#define KB_ROWS 7
#define KB_DISCHARGE_DELAY 10
#define KB_ACTIVATE_DELAY  10

/* auto-repeat + debounce timing (ms) */
#define KBD_DEBOUNCE_MS      20
#define KBD_REPEAT_DELAY_MS  500
#define KBD_REPEAT_RATE_MS   100

static const int strobe2gpio[KB_COLS] = {
	88, 23, 24, 25, 26, 27, 52, 103, 107, -1, 108, 114
};

/* GPIO buttons handler */

static inline int gpio_level(unsigned long reg, int bit)
{
	return !!(readl(reg) & (1u << bit));
}

static inline int no_sd_card(void)       { return gpio_level(GPLR0, 9);  }
static inline int usb_is_client(void)    { return gpio_level(GPLR1, 9);  }
static inline int btn_onoff(void)        { return gpio_level(GPLR2, 31); }
static inline int bat_cover(void)        { return gpio_level(GPLR2, 26); }
static inline int ac_cable_out(void)     { return gpio_level(GPLR3, 19); }
static inline int sw_a(void)             { return gpio_level(GPLR3, 1);  }
static inline int sw_b(void)             { return gpio_level(GPLR3, 0);  }
static inline int hinge_status(void)     { return (sw_a() << 1) | sw_b(); }
static inline int hinge_is_flipped(void) { return hinge_status() == 0x1; }
static inline int hinge_is_closed(void)  { return hinge_status() == 0x3; }

static void sd_detect(void)
{
#ifdef	CONFIG_CMD_MMC
#define SD_DEBOUNCE  10
	static int ins_count = -1;

	if (ins_count < 0) {
		ins_count = no_sd_card() ? 0 : SD_DEBOUNCE;
		return;
	}

	if (!no_sd_card()) {
		if (ins_count < SD_DEBOUNCE) {
			ins_count++;
			if (ins_count == SD_DEBOUNCE) {
				mdelay(500);
				struct mmc *mmc = find_mmc_device(0);
				if (mmc) {
					mmc->has_init = 0;
					if (mmc_init(mmc))
						printf("SD: init failed\n");
					else
						printf("SD: card initalized\n");
				}
			}
		}
	} else {
		if (ins_count >= SD_DEBOUNCE) {
			struct mmc *mmc = find_mmc_device(0);
			if (mmc)
				mmc->has_init = 0;
			printf("SD: card removed\n");
		}
		ins_count = 0;
	}
#undef SD_DEBOUNCE
#endif
}

static void check_usb_host(void)
{
	if (!usb_is_client()) {
		printf("\nUsb host is currently unsupported");
		while(!usb_is_client())
			mdelay(100);
		printf("\n");
	}
}

static void check_power_off(void)
{
    if (btn_onoff() || !bat_cover() || hinge_is_closed()) {
        printf("\nPowering off...\n");
        mdelay(1000);
        reset_cpu(0);
    }
}

static void check_is_charging(void) {
	static bool charging_is_off = true;
	int ac_cable_is_out = ac_cable_out();
	if (ac_cable_is_out != charging_is_off) {
		charging_is_off = ac_cable_is_out;
		ac_cable_is_out ? reset_scoop_gpio(SCP_LED_ORANGE) :
    	       	          set_scoop_gpio(SCP_LED_ORANGE);
	}
}

/* Special-key codes (outside ASCII). */
#define K_NONE   0
#define K_SHIFT  0x100
#define K_FN     0x101
#define K_CTRL   0x102

/* special keys that emit ANSI escape sequences */
#define K_UP     0x200
#define K_DOWN   0x201
#define K_LEFT   0x202
#define K_RIGHT  0x203
#define K_HOME   0x204
#define K_CANCEL 0x205

/*
 * Base keymap
 */
static const unsigned short keymap_base[KB_ROWS][KB_COLS] = {
 { K_CTRL,'1','3','5','6','7','9','0','\b',     0,   '\r', K_CANCEL }, /* r0 */
 {      0,'2','4','r','y','8','i','o','p',      0, K_DOWN,     K_UP }, /* r1 */
 {   '\t','q','e','t','g','u','j','k',  0,      0,      0,        0 }, /* r2 */
 {      0,'w','s','f','v','h','m','l',  0,      0,K_SHIFT,        0 }, /* r3 */
 {      0,'a','d','c','b','n','.',  0,'\r',     0,K_SHIFT,        0 }, /* r4 */
 {      0,'z','x','-',' ',',',  0,K_UP, 0,      0,      0,     K_FN }, /* r5 */
 {      0,'/','\'',K_CANCEL,'\r',0,K_LEFT,K_DOWN,K_RIGHT,0,0,     0 }, /* r6 */
};

/*
 * Shift layer
 */
static const unsigned short keymap_shift[KB_ROWS][KB_COLS] = {
 { K_CTRL,'!','#','%','&','\'',')','~','\b',    0,  '\r', K_CANCEL },
 {      0,'"','$','R','Y','(','I','O','P',      0, K_DOWN,    K_UP },
 {   '\t','Q','E','T','G','U','J','K',  0,      0,      0,       0 },
 {      0,'W','S','F','V','H','M','L',  0,      0,K_SHIFT,       0 },
 {      0,'A','D','C','B','N','?',  0,'\r',     0,K_SHIFT,       0 },
 {      0,'Z','X','-',' ','/',  0,K_UP, 0,      0,      0,    K_FN },
 {      0,'/','\'',K_CANCEL,'\r',0,K_LEFT,K_DOWN,K_RIGHT,0,0,    0 },
};

/*
 * Fn layer
 */
static const unsigned short keymap_fn[KB_ROWS][KB_COLS] = {
 { K_CTRL,'1','3','5','6','7','9','0','\b',     0,  '\r', K_CANCEL },
 {      0,'2','4','+',']','8','i','o','p',      0, K_DOWN,    K_UP },
 {   '\t','q','=','[',';','u','*','k', 0,       0,      0,       0 },
 {      0,'^','s','\\','v',':','m','|',  0,     0,K_SHIFT,       0 },
 {      0,'a','.','c','_','n','>',  0,'\r',     0,K_SHIFT,       0 },
 {      0,'z','x','@',' ','<',  0,K_UP, 0,      0,      0,    K_FN },
 {      0,'/','\'',K_CANCEL,'\r',0,K_LEFT,K_DOWN,K_RIGHT,0,0,    0 },
};

/* ANSI escape sequences for special keys [u-boot cli_readline.c:297-341] */
static const char *escseq(unsigned short k)
{
	switch (k) {
	case K_UP:     return "\x1b[A";  /* history prev (Ctrl-P) */
	case K_DOWN:   return "\x1b[B";  /* history next (Ctrl-N) */
	case K_RIGHT:  return "\x1b[C";  /* cursor right (Ctrl-F) */
	case K_LEFT:   return "\x1b[D";  /* cursor left  (Ctrl-B) */
	case K_HOME:   return "\x1b[H";
	case K_CANCEL: return "\x1b";
	}
	return 0;
}

static inline void gpio_set(int g)
{
	if (g < 32)      writel(1u << g,      _GPSR0);
	else if (g < 64) writel(1u << (g-32), _GPSR1);
	else if (g < 96) writel(1u << (g-64), _GPSR2);
	else             writel(1u << (g-96), _GPSR3);
}
static inline void gpio_clr(int g)
{
	if (g < 32)      writel(1u << g,      _GPCR0);
	else if (g < 64) writel(1u << (g-32), _GPCR1);
	else if (g < 96) writel(1u << (g-64), _GPCR2);
	else             writel(1u << (g-96), _GPCR3);
}
static inline void gpio_dir_out(int g)
{
	unsigned long r = (g<32)?_GPDR0:(g<64)?_GPDR1:(g<96)?_GPDR2:_GPDR3;
	int b = (g<32)?g:(g<64)?g-32:(g<96)?g-64:g-96;
	setbits_le32(r, 1u << b);
}

static void kbd_discharge_all(void)
{
	writel(G0_STROBE, _GPCR0); clrbits_le32(_GPDR0, G0_STROBE);
	writel(G1_STROBE, _GPCR1); clrbits_le32(_GPDR1, G1_STROBE);
	writel(G2_STROBE, _GPCR2); clrbits_le32(_GPDR2, G2_STROBE);
	writel(G3_STROBE, _GPCR3); clrbits_le32(_GPDR3, G3_STROBE);
}

static void kbd_activate_col(int col)
{
	int gpio = strobe2gpio[col];
	clrbits_le32(_GPDR0, G0_STROBE);
	clrbits_le32(_GPDR1, G1_STROBE);
	clrbits_le32(_GPDR2, G2_STROBE);
	clrbits_le32(_GPDR3, G3_STROBE);
	if (gpio >= 0) {
		gpio_set(gpio);
		gpio_dir_out(gpio);
	}
}

static unsigned int kbd_get_rows(void)
{
	unsigned int l0 = readl(GPLR0);
	unsigned int l1 = readl(GPLR1);
	unsigned int l2 = readl(GPLR2);
	return ((l0 >> 12) & 0x01) |
	       ((l0 >> 16) & 0x02) |
	       ((l2 >> 25) & 0x04) |
	       ((l1 << 1)  & 0x08) |
	       ((l1 >> 0)  & 0x10) |
	       ((l1 >> 1)  & 0x60);
}

static unsigned short kbd_scan_key(void)
{
	int col, row;
	int shift = 0, fn = 0, ctrl = 0;
	int fr = -1, fc = -1;

	/* pass 1: read whole matrix, detect modifiers + first normal key */
	for (col = 0; col < KB_COLS; col++) {
		unsigned int rowd;
		if (strobe2gpio[col] < 0)
			continue;
		kbd_discharge_all();
		udelay(KB_DISCHARGE_DELAY);
		kbd_activate_col(col);
		udelay(KB_ACTIVATE_DELAY);
		rowd = kbd_get_rows();
		for (row = 0; row < KB_ROWS; row++) {
			if (rowd & (1u << row)) {
				unsigned short k = keymap_base[row][col];
				if (k == K_SHIFT) shift = 1;
				else if (k == K_FN) fn = 1;
				else if (k == K_CTRL) ctrl = 1;
				else if (fr < 0) { fr = row; fc = col; }
			}
		}
		gpio_clr(strobe2gpio[col]);
		gpio_dir_out(strobe2gpio[col]);
	}
	kbd_discharge_all();

	if (fr < 0)
		return 0;

	/* select layer (Fn takes priority over Shift, tweak if needed) */
	unsigned short k = fn    ? keymap_fn[fr][fc]
	                 : shift ? keymap_shift[fr][fc]
	                         : keymap_base[fr][fc];

	/* Ctrl: letter -> control code 1..26 [cli_readline.c:62 CTL_CH] */
	if (ctrl && k >= 'a' && k <= 'z')
		return k - 'a' + 1;
	if (ctrl && k >= 'A' && k <= 'Z')
		return k - 'A' + 1;

	return k;
}

/* lookahead: pending escape sequence + single char buffer */
static const char *kbd_seq;     // current escape sequence being emitted
static int  kbd_buf = -1;

/* auto-repeat state machine */
static unsigned short kbd_cur;      // key currently held (0 = none)
static unsigned long  kbd_since;    // timestamp when kbd_cur first seen
static unsigned long  kbd_next_rep; // timestamp for next repeat emit
static int            kbd_emitted;  // already emitted first press?

/* queue a key (ASCII or special escape) into the output path */
static int kbd_emit(unsigned short k)
{
	if (k >= 0x200) {
		const char *s = escseq(k);
		if (s) { kbd_seq = s; return 1; }
		return 0;           // unknown special -> drop
	}
	kbd_buf = (int)k;
	return 1;
}

static int bkeyboard_tstc(struct stdio_dev *dev)
{
	unsigned short k;
	unsigned long now;

	check_is_charging();
	check_power_off();
	check_usb_host();
	sd_detect();

	/* still draining a pending escape seq or buffered char */
	if (kbd_seq && *kbd_seq)
		return 1;
	if (kbd_buf >= 0)
		return 1;

	k = kbd_scan_key();
	now = get_timer(0);

	if (k == 0) {
		/* nothing held -> reset repeat state */
		kbd_cur = 0;
		kbd_emitted = 0;
		return 0;
	}

	if (k != kbd_cur) {
		/* new key (or changed) -> start debounce window */
		kbd_cur = k;
		kbd_since = now;
		kbd_emitted = 0;
		return 0;
	}

	/* same key still held */
	if (!kbd_emitted) {
		/* first emit after debounce window passed */
		if (get_timer(kbd_since) >= KBD_DEBOUNCE_MS) {
			kbd_emitted = 1;
			kbd_next_rep = now + KBD_REPEAT_DELAY_MS;
			return kbd_emit(k);
		}
		return 0;
	}

	/* auto-repeat: emit again once repeat interval elapsed */
	if ((long)(now - kbd_next_rep) >= 0) {
		kbd_next_rep = now + KBD_REPEAT_RATE_MS;
		return kbd_emit(k);
	}

	return 0;
}

static int bkeyboard_getc(struct stdio_dev *dev)
{
	int c;
	while (!bkeyboard_tstc(dev));

	/* emit pending escape sequence byte by byte */
	if (kbd_seq && *kbd_seq) {
		c = *kbd_seq++;
		if (!*kbd_seq) kbd_seq = 0;
		return c;
	}

	c = kbd_buf;
	kbd_buf = -1;
	return c;
}

static int bkeyboard_start(struct stdio_dev *dev)
{
	kbd_discharge_all();
	kbd_seq = 0;
	kbd_buf = -1;
	kbd_cur = 0;
	kbd_emitted = 0;
	return 0;
}

int drv_keyboard_init(void)
{
	struct stdio_dev dev;
	memset(&dev, 0, sizeof(dev));
	strcpy(dev.name, "bkeyboard");
	dev.flags = DEV_FLAGS_INPUT;
	dev.start = bkeyboard_start;
	dev.tstc  = bkeyboard_tstc;
	dev.getc  = bkeyboard_getc;
	return stdio_register(&dev);
}
