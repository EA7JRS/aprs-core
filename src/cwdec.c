// SPDX-License-Identifier: GPL-3.0-or-later
// Modifications Copyright (C) 2026 Manuel - EA7JRS
// The Morse decoder of WAVE-X+ (its src/analog.c, from WaveX DM-32) as a module of its own: the same code, with its
// state apart from the DTMF and MDC decoders'. A change here goes to analog.c, and the other way round.
#include "cwdec.h"
#include "mini.h"

cwdec_t cwdec;

// ---- Goertzel (Q14 coefficients: 2 cos(2 pi f / 8000)) ----
static int16_t coef(uint16_t f)
{
	static const struct { uint16_t f; int16_t c; } t[] = {
		{ 697, 27980 }, { 770, 26956 }, { 852, 25701 }, { 941, 24219 }, { 1209, 19073 }, { 1336, 16325 }, { 1477, 13085 }, { 1633, 9315 }, { 1200, 19261 }, { 1800, 5126 }, { 500, 30274 }, { 600, 29197 }, { 700, 27939 }, { 800, 26510 }, { 900, 24917 }, { 1000, 23170 }, { 1020, 22804 }, { 1050, 22243 },
		{ 200, 32366 }, { 300, 31864 }, { 400, 31166 }, { 1100, 21281 }, { 1300, 17121 },	// EA7JRS: so the CW decoder bins can follow the CW pitch (300..1000 Hz)
		{ 970, 23710 }, { 995, 23261 }, { 1045, 22337 }, { 1070, 21862 },	// EA7JRS: around the 1020 Hz VOR / ILS ident
		{ 250, 32138 }, { 350, 31538 }, { 450, 30743 }, { 550, 29758 }, { 650, 28590 }, { 750, 27246 }, { 850, 25733 }, { 950, 24062 }, { 1150, 20286 }, { 1250, 18205 },	// EA7JRS: and the CW pitches that end in 50
	};
	for (unsigned i = 0; i < sizeof t / sizeof t[0]; i++) if (t[i].f == f) return t[i].c;
	return 0;
}
typedef struct { int32_t s1, s2; int16_t c; } gz_t;
static inline void gz_step(gz_t *g, int32_t x) { int32_t s = x + (int32_t)(((int64_t)g->c * g->s1) >> 14) - g->s2; g->s2 = g->s1; g->s1 = s; }
static int64_t gz_pow(gz_t *g)
{
	int64_t a = g->s1, b = g->s2;
	int64_t p = a * a + b * b - ((a * b * g->c) >> 14);
	g->s1 = g->s2 = 0;
	return p < 0 ? 0 : p;
}

// ---- Morse ----
// 6 Goertzel bins (500..1000 Hz, 10 ms blocks): tonality against both total block energy and out-of-tone bins rejects
// broadband noise, QRN clicks and out-of-band tones immediately; dual-threshold hysteresis + 20 ms debounce prevents
// edge chatter; Q3 dot tracker (1/8 block) adapts cleanly across 5..40 WPM and QSB fading.
#define CW_MIN_POW 150000LL	// absolute floor (rejects digital silence and low idle hum)
#define CW_MIN_FLR 20000LL
static gz_t cw_g[6];
static uint8_t cw_ready;
static int64_t cw_e;		// block energy over 80 samples (10 ms)
static int cw_len, cw_off;
static uint8_t cw_n, cw_on, cw_pend, cw_spaced, cw_ns;	// (EA7JRS: bytes: the RAM left for the stack is counted, tools/stack_depth.sh)
static int16_t cw_dot_x8 = 48;	// dot length in 1/8 of a 10 ms block (48 = 60 ms = 20 WPM)
static int64_t cw_floor = CW_MIN_FLR, cw_peak = CW_MIN_POW;
static char cw_sym[8];
static const char *const morse = "ETIANMSURWDKGOHVF?L?PJBXCYZQ??54?3???2??+????16=/?????7???8?90";	// tree order
// EA7JRS: NAV (VOR / ILS) ident: a 1020 +-50 Hz tone (ICAO Annex 10) keying the same 2-4 letters over and over, slowly.
// So in NAV the bins sit 25 Hz apart round 1020 Hz and add up 20 ms instead of 10 (the tone stands out twice as much from
// the noise), the speed starts at 10 WPM (right from the first letter between 5 and 14) and the ident is taken as
// confirmed when the same word is in the text again. The text itself is the memory: no RAM of its own
static uint8_t cw_nav;
static uint16_t nav_age;	// 20 ms blocks since the confirmed ident was last heard
#define NAV_DOT 100		// 9.6 WPM
#define NAV_HI 9		// the tone's share of the sound: over this it is on, under NAV_LO off
#define NAV_LO 6
#define NAV_KEEP 3000		// 60 s without it: not confirmed any more (a station off the air for work sends no ident)
static void nav_word(void)	// a word has ended: is it in the text from before?
{
	const char *t = cwdec.text; int n = (int)strlen(t), l = 0, seen = 0, real = 0;
	while (l < n && t[n - 1 - l] != ' ') { char c = t[n - 1 - l]; if (c < 'A' || c > 'Z') return; if (c != 'E' && c != 'T') real = 1; l++; }
	if (l < 2 || l > 4 || !real) return;	// (E and T alone are what voice and noise make)
	const char *w = t + n - l;
	for (int i = 0; i + l < n - l; i++)
		if ((i == 0 || t[i - 1] == ' ') && t[i + l] == ' ' && !memcmp(t + i, w, (size_t)l)) seen++;
	if (seen < (l == 2 ? 2 : 1)) return;	// two letters come out of noise more easily: three times
	memcpy(cwdec.ident, w, (size_t)l); cwdec.ident[l] = 0;
	nav_age = 0; cwdec.seq++;
}
static void cw_reset(void)
{
	cw_on = cw_len = cw_off = cw_pend = cw_spaced = cw_ns = 0;
	cw_dot_x8 = cw_nav ? NAV_DOT : 48;
	cw_floor = CW_MIN_FLR;
	cw_peak = CW_MIN_POW;
	for (int i = 0; i < 6; i++) cw_g[i].s1 = cw_g[i].s2 = 0;
	cw_n = 0; cw_e = 0;
}
static void cw_letter(void)
{
	if (!cw_ns) return;
	int idx = 1;
	for (int i = 0; i < cw_ns; i++) idx = idx * 2 + (cw_sym[i] == '-');
	char ch = idx - 2 < 62 && idx >= 2 ? morse[idx - 2] : '?';
	cw_ns = 0;
	int n = (int)strlen(cwdec.text);
	if (n >= (int)sizeof cwdec.text - 1) { memmove(cwdec.text, cwdec.text + 1, (size_t)n); n--; }
	cwdec.text[n] = ch; cwdec.text[n + 1] = 0;
	cwdec.seq++;
}
static void cw_space(void)
{
	int n = (int)strlen(cwdec.text);
	if (!n || cwdec.text[n - 1] == ' ') return;
	if (cw_nav) nav_word();
	if (n >= (int)sizeof cwdec.text - 1) { memmove(cwdec.text, cwdec.text + 1, (size_t)n); n--; }
	cwdec.text[n] = ' '; cwdec.text[n + 1] = 0;
}
static void cw_block(void)	// every 80 samples (10 ms); in NAV every 160 (20 ms)
{
	int64_t p[6], best = 0;
	int bi = 0, st = cw_nav ? 2 : 1;	// st: this block's length in 10 ms
	for (int i = 0; i < 6; i++) {
		p[i] = gz_pow(&cw_g[i]);
		if (p[i] > best) { best = p[i]; bi = i; }
	}
	int64_t e = cw_e; cw_e = 0;
	// Sum peak bin with its strongest neighbor (handles tones midway between 100 Hz bins, e.g. 650 Hz)
	int64_t nb = 0;
	if (bi > 0 && p[bi - 1] > nb) nb = p[bi - 1];
	if (bi < 5 && p[bi + 1] > nb) nb = p[bi + 1];
	int64_t sig = best + nb;
	// Out-of-tone background from bins >= 200 Hz away from peak
	int64_t bg_sum = 0; int bg_cnt = bi < 5;
	for (int i = 0; i < 6; i++) if (i < bi - 1 || i > bi + 1) { bg_sum += p[i]; bg_cnt++; }
	int64_t bg = bg_cnt ? bg_sum / bg_cnt : 0;
	// Pure in-band tone gives sig ~ 32..40 * e; broadband noise gives ~ 2..4 * e; out-of-band tone gives < 1 * e
	int tonal_hi = sig > e * 10 && best > bg * 6;
	int tonal_lo = sig <= e * 5 || best <= bg * 2;
	if (cw_nav) {	// (EA7JRS: over 20 ms the tone gives up to 80 * e, and the noise what it gave)
		tonal_hi = sig > e * NAV_HI; tonal_lo = sig <= e * NAV_LO;
		if (nav_age < NAV_KEEP) nav_age++;
		else if (cwdec.ident[0]) { cwdec.ident[0] = 0; cwdec.seq++; }
	}
	if (tonal_hi && sig > cw_peak) cw_peak = sig;
	else if (cw_peak > CW_MIN_POW) cw_peak -= cw_peak / 48;
	if (sig < cw_floor) {
		cw_floor -= (cw_floor - sig) / 16 + 1;
		if (cw_floor < CW_MIN_FLR) cw_floor = CW_MIN_FLR;
	} else if (!cw_on || cw_len > 100) {
		cw_floor += (sig - cw_floor) / 128 + 1;
	}
	int hi = tonal_hi && sig > CW_MIN_POW && sig > cw_floor * 3 && sig * 48 > cw_peak;
	int lo = tonal_lo || sig <= (CW_MIN_POW / 2) || sig <= cw_floor * 2 || sig * 96 <= cw_peak;
	int raw_on = cw_on ? !lo : hi;
	if (raw_on != cw_on) {
		if (++cw_pend >= 2) {			// symmetric 20 ms debounce: drops 10 ms clicks and dropouts
			cw_pend = 0;
			if (raw_on) {
				int gap = cw_off > st ? cw_off - st : 0;
				if (cw_ns && gap * 32 >= 9 * cw_dot_x8) cw_letter();			// >= 2.25 dots
				if (!cw_spaced && gap * 8 >= 5 * cw_dot_x8) { cw_space(); cw_spaced = 1; }	// >= 5.0 dots
				cw_on = 1; cw_len = 2 * st; cw_off = 0; cw_spaced = 0;
			} else {
				int mark = cw_len > st ? cw_len - st : 0;
				if (mark >= 2) {
					if (mark * 8 <= 2 * cw_dot_x8) {
						if (cw_ns < 7) cw_sym[cw_ns++] = '.';
						cw_dot_x8 = (cw_dot_x8 * 3 + mark * 8) / 4;
					} else if (mark * 8 <= 8 * cw_dot_x8) {
						if (cw_ns < 7) cw_sym[cw_ns++] = '-';
						if (mark * 8 <= 6 * cw_dot_x8)
							cw_dot_x8 = (cw_dot_x8 * 3 + (mark * 8 + 1) / 3) / 4;
					} else {
						cw_ns = 0;		// long steady carrier: not a Morse character
					}
					if (cw_dot_x8 < 24) cw_dot_x8 = 24;	// max ~40 WPM (30 ms dot)
					if (cw_dot_x8 > 192) cw_dot_x8 = 192;	// min ~5 WPM (240 ms dot)
					if (cw_nav && cw_dot_x8 < 56) cw_dot_x8 = 56;	// EA7JRS: no ident is faster than ~17 WPM
					cwdec.wpm = (uint16_t)(960 / cw_dot_x8);
				}
				cw_on = 0; cw_len = 0; cw_off = 2 * st;
			}
			return;
		}
	} else cw_pend = 0;
	if (cw_on) {
		cw_len += st;
	} else {
		cw_off += st;
		if (cw_ns && cw_off * 8 >= 3 * cw_dot_x8) cw_letter();				// >= 3.0 dots
		if (!cw_spaced && cw_off * 8 >= 6 * cw_dot_x8) { cw_space(); cw_spaced = 1; }	// >= 6.0 dots
	}
}

static uint16_t cw_center = 700;	// EA7JRS: the CW decoder's centre tone (follows Settings > CW pitch)
static void cw_bins(void)	// EA7JRS: the 6 bins: 100 Hz apart, pitch-200..pitch+300; in NAV round 1020 Hz (every one has to be in coef's table)
{
	static const int16_t off[6] = { -200, -100, 0, 100, 200, 300 }, nav[6] = { 970, 995, 1020, 1045, 1070, 1300 };
	for (int i = 0; i < 6; i++) { int f = cw_nav ? nav[i] : cw_center + off[i]; if (f < 200) f = 200; else if (f > 1300) f = 1300; cw_g[i].c = coef((uint16_t)f); }
}
void cwdec_pitch(int hz)		// EA7JRS: centre the CW decoder on the pitch
{
	if (hz < 300) hz = 300; else if (hz > 1000) hz = 1000;
	cw_center = (uint16_t)hz;
	if (cw_ready) cw_bins();	// (else cwdec_samples sets them the first time it runs)
}
void cwdec_nav(int on)		// EA7JRS: NAV ident on / off; on again for each frequency, so one beacon's ident never stays for the next
{
	cw_nav = on != 0;
	cwdec.text[0] = 0; cwdec.ident[0] = 0; cwdec.seq++;
	cw_reset();
	if (cw_ready) cw_bins();
}
void cwdec_clear(void) { memset(&cwdec, 0, sizeof cwdec); cw_reset(); }
void cwdec_samples(const int16_t *x, int n)
{
	if (!cw_ready) { cw_ready = 1; cw_bins(); }
	for (int i = 0; i < n; i++) {
		int32_t v = x[i] >> 2;
		for (int k = 0; k < 6; k++) gz_step(&cw_g[k], v);
		cw_e += (int64_t)v * v;
		if (++cw_n >= (cw_nav ? 160 : 80)) { cw_block(); cw_n = 0; }
	}
}
