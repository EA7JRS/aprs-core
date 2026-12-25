// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// The VOR / ILS ident decoder (cwdec.c, cwdec_nav, cwdec.ident): a 1020 Hz tone (ICAO Annex 10) keying 2-4 letters
// over and over. Synthesized idents, slow and fast, in noise. Heard twice: confirmed; once: not; noise: nothing; 60 s
// without it: not confirmed any more. Speech was tried by hand (7 min of a speech synthesizer: nothing confirmed).
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include "cwdec.h"


static int16_t buf[800];
static double ph;
static unsigned rs = 2463534242u;
static double nrnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return ((double)(rs & 0xffff) / 32768.0) - 1.0; }	// ~[-1,1)

static int UNIT_MS = 170;	// 7 WPM: dot = 1200/7 ms
static double TONE = 1020.0;

static void emit(int ms, double amp, double noise)	// 1020 Hz MCW mark (amp>0) or gap (amp=0), plus a noise floor
{
	int tot = ms * 8;	// 8 samples / ms at 8 kHz
	for (int done = 0; done < tot;) {
		int m = tot - done > 800 ? 800 : tot - done;
		for (int i = 0; i < m; i++) {
			ph += 2 * M_PI * TONE / 8000.0;
			double s = amp * sin(ph) + noise * nrnd();
			if (s > 1) s = 1; else if (s < -1) s = -1;
			buf[i] = (int16_t)(s * 30000);
		}
		cwdec_samples(buf, m); done += m;
	}
}

// Morse: '.' and '-' per element; mark = 1 or 3 units, intra-char gap = 1, inter-char gap = 3, word gap = 7
static const struct { char ch; const char *el; } TAB[] = {
	{ 'A', ".-" }, { 'B', "-..." }, { 'C', "-.-." }, { 'D', "-.." }, { 'E', "." },
	{ 'L', ".-.." }, { 'M', "--" }, { 'O', "---" }, { 'S', "..." }, { 'V', "...-" }, { 0, 0 }
};
static const char *morse_of(char c) { for (int i = 0; TAB[i].ch; i++) if (TAB[i].ch == c) return TAB[i].el; return ""; }

static void keyword(const char *id, double amp, double noise)	// send one pass of the ident
{
	for (int l = 0; id[l]; l++) {
		const char *e = morse_of(id[l]);
		for (int k = 0; e[k]; k++) {
			emit((e[k] == '-' ? 3 : 1) * UNIT_MS, amp, noise);	// mark
			if (e[k + 1]) emit(UNIT_MS, 0, noise);			// intra-char gap
		}
		if (id[l + 1]) emit(3 * UNIT_MS, 0, noise);			// inter-char gap
	}
	emit(7 * UNIT_MS, 0, noise);						// word gap (before the next repeat)
}

int main(void)
{
	int fails = 0;
#define CK(name, cond) do { if (cond) printf("ok   %s\n", name); else { printf("FAIL %s\n", name); fails++; } } while (0)

	// 1. A weak 1020 Hz ident "ABC" repeated 3 times, in noise, is confirmed as "ABC"
	cwdec_clear(); cwdec_nav(1);
	emit(600, 0, 0.05);
	for (int r = 0; r < 3; r++) keyword("ABC", 0.30, 0.05);
	CK("weak VOR ident 'ABC' x3 confirmed", !strcmp(cwdec.ident, "ABC"));

	// 2. A different ident "SOL" also confirms (3 letters, mix of dot/dash)
	cwdec_clear(); cwdec_nav(1);
	for (int r = 0; r < 3; r++) keyword("SOL", 0.32, 0.05);
	CK("VOR ident 'SOL' x3 confirmed", !strcmp(cwdec.ident, "SOL"));

	// 3. A single pass must NOT confirm (voting needs two)
	cwdec_clear(); cwdec_nav(1);
	emit(600, 0, 0.05);
	keyword("DME", 0.32, 0.05);
	CK("single pass not confirmed", cwdec.ident[0] == 0);

	// 4. Noise only: no ident
	cwdec_clear(); cwdec_nav(1);
	emit(6000, 0, 0.12);
	CK("noise only -> no ident", cwdec.ident[0] == 0);

	// 5. Leaving NAV and coming back resets the confirmed ident
	cwdec_clear(); cwdec_nav(1);
	for (int r = 0; r < 3; r++) keyword("ABC", 0.30, 0.05);
	cwdec_nav(0); cwdec_nav(1);
	CK("re-entering NAV clears the ident", cwdec.ident[0] == 0);

	// 6. The speeds and the tone's tolerance, 6 dB under the noise in 4 kHz (0.15 rms against a uniform 0.52: 0.30 rms)
	static const int dots[] = { 200, 170, 120, 100, 90 };
	for (int i = 0; i < 5; i++) for (int t = -50; t <= 50; t += 50) {
		UNIT_MS = dots[i]; TONE = 1020 + t; cwdec_clear(); cwdec_nav(1);
		for (int r = 0; r < 5; r++) keyword("SVL", 0.21, 0.52);
		char n[60]; snprintf(n, sizeof n, "-6 dB, %d WPM, %d Hz", 1200 / UNIT_MS, 1020 + t);
		CK(n, !strcmp(cwdec.ident, "SVL"));
	}
	// 7. It ends when the station stops sending it
	emit(50000, 0, 0.05); CK("50 s later: still confirmed", cwdec.ident[0] != 0);
	emit(15000, 0, 0.05); CK("65 s later: not any more", cwdec.ident[0] == 0);

	printf(fails ? "\n%d FAILED\n" : "\nvorcw: all ok\n", fails);
	return fails ? 1 : 0;
}
