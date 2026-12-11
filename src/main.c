/*
 * OS Watch v1 - 純正OSのタッチ状態変数(RAM)を、触りながらリアルタイムで見るアプリ (exword-template 版)
 *
 * RAMダンプの解析から、OSのタッチ処理(0x80094F00-0x80096C00)は 0x8C026A40-0x8C026A60 付近の
 * RAM変数を使い、0x8C026A70 と 0x8C026A7C に 02BD 00F2 (= X 701, Y 242 の10bit値らしい) が入っていた。
 * 純正OSは割り込みでタッチを処理し続けているので、触った時にこの領域が変わるはず。
 *
 * 画面: 各語を 4語/行で表示。直近に変わった語は緑、いつか変わった語は黄、変わらない語は灰。
 *       0x8C026A70 / 0x8C026A7C は X(上位16bit) / Y(下位16bit) として10進でも表示。
 * BACK か POWER で終了し、OSWATCH.LOG に各語の変化回数と最終値を保存する。
 */
#include <string.h>
#include <stdio.h>
#include <syscalls/syscalls.h>
#include <graphics/drawing.h>
#include <graphics/color.h>
#include <graphics/text.h>
#include <graphics/lcdc.h>
#include <sh4a/input/keypad.h>

#define SCREEN_WIDTH   528
#define SCREEN_HEIGHT  320

#define WATCH_BASE     0x8C026A40UL
#define WATCH_WORDS    40               /* 10行 x 4語 = 0x8C026A40..0x8C026ADF */
#define RECENT_FRAMES  25               /* この回数以内に変わった語を「直近」とする */

typedef unsigned short u16;
typedef unsigned long  u32;

#define PFC_PRCR (*(volatile u16 *)0xA405011Cu)

extern char *log_filename(char *name);

static u32 last[WATCH_WORDS], first[WATCH_WORDS];
static unsigned int nchg[WATCH_WORDS], last_frame[WATCH_WORDS];

static void save_log(void)
{
	char *p = (char *)0x8C800000UL, *path;
	unsigned int i, off, len;
	int fd;
	sprintf(p, "# OSWATCH v1 base %08X words %d\n", (unsigned int)WATCH_BASE, WATCH_WORDS);
	p += strlen(p);
	for (i = 0; i < WATCH_WORDS; i++) {
		sprintf(p, "W %08X chg %u first %08X last %08X\n", (unsigned int)(WATCH_BASE + i * 4), nchg[i],
		        (unsigned int)first[i], (unsigned int)last[i]);
		p += strlen(p);
	}
	len = (unsigned int)(p - (char *)0x8C800000UL);
	path = log_filename("_USER\\OSWATCH.LOG");
	sys_delete(path);
	if (sys_create(path, 1) < 0) {
		path = log_filename("OSWATCH.LOG");
		sys_delete(path);
		if (sys_create(path, 1) < 0) return;
	}
	fd = sys_open(path, FILE_WR);
	if (fd < 0) return;
	for (off = 0; off < len; ) {
		unsigned int c = len - off;
		if (c > 0x8000u) c = 0x8000u;
		sys_write(fd, (char *)0x8C800000UL + off, (int)c);
		off += c;
	}
	sys_close(fd);
}

int main(void)
{
	struct font *fnt = get_font();
	int fh = fnt->height, key_armed = 0, released = 0, row, r, c;
	unsigned int frame = 0, i;
	char buf[96];

	for (i = 0; i < WATCH_WORDS; i++)
		last[i] = first[i] = *(volatile u32 *)(WATCH_BASE + i * 4);

	for (;;) {
		frame++;
		for (i = 0; i < WATCH_WORDS; i++) {
			u32 v = *(volatile u32 *)(WATCH_BASE + i * 4);
			if (v != last[i]) { last[i] = v; nchg[i]++; last_frame[i] = frame; }
		}

		keypad_read();
		if (!get_key_state(KEY_POWER) && !get_key_state(KEY_BACK)) { if (++released >= 8) key_armed = 1; }
		else { released = 0; if (key_armed) break; }

		row = 0;
		set_pen(create_rgb16(0, 0, 0));
		draw_rect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
		set_pen(create_rgb16(255, 255, 255));
		sprintf(buf, "OSWATCH v1  frame=%u  PRCR=%04X  BACK=exit", frame, (unsigned int)PFC_PRCR);
		render_text(0, row++ * fh, buf);

		for (r = 0; r < WATCH_WORDS / 4; r++) {
			sprintf(buf, "%04X", (unsigned int)((WATCH_BASE + r * 16) & 0xFFFF));
			set_pen(create_rgb16(255, 255, 255));
			render_text(0, row * fh, buf);
			for (c = 0; c < 4; c++) {
				i = (unsigned int)(r * 4 + c);
				if (nchg[i] && frame - last_frame[i] < RECENT_FRAMES) set_pen(create_rgb16(0, 255, 0));
				else if (nchg[i]) set_pen(create_rgb16(255, 255, 0));
				else set_pen(create_rgb16(130, 130, 130));
				sprintf(buf, "%08X", (unsigned int)last[i]);
				render_text(56 + c * 120, row * fh, buf);
			}
			row++;
		}
		/* 座標候補: 0x8C026A70 / 0x8C026A7C を X(上位16bit)/Y(下位16bit) として表示 */
		i = (0x8C026A70UL - WATCH_BASE) / 4;
		set_pen(create_rgb16(0, 255, 255));
		sprintf(buf, "A70: X=%u Y=%u   A7C: X=%u Y=%u", (unsigned int)(last[i] >> 16), (unsigned int)(last[i] & 0xFFFF),
		        (unsigned int)(last[i + 3] >> 16), (unsigned int)(last[i + 3] & 0xFFFF));
		render_text(0, row++ * fh, buf);
		lcdc_copy_vram();
	}

	save_log();
	return -2;
}
