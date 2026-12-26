// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// aprs-core: vectors/aprs.tsv through the parser, and what is written read back (positions in the three formats, IL2P).
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aprs_fmt.h"
#include "ax25.h"

static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static const char *const types[] = { "none", "pos", "mice", "object", "item", "status", "msg", "ack", "rej", "bulletin", "wx", "telem", "query", "other" };

static int frame(const char *dst, const char *info, uint8_t *f)
{
	int n = 0;
	ax25_put_addr(f, dst, 0, 0, 0); ax25_put_addr(f + 7, "EA7ZZZ", 0, 1, 0);
	f[14] = 0x03; f[15] = 0xF0;
	for (const char *s = info; *s; ) {
		unsigned v;
		if (s[0] == '\\' && s[1] == 'x' && sscanf(s + 2, "%2x", &v) == 1) { f[16 + n++] = (uint8_t)v; s += 4; }
		else f[16 + n++] = (uint8_t)*s++;
	}
	return 16 + n;
}
static void text(char *o, const char *s) { while (*s) { *o++ = *s == ' ' ? '_' : *s; s++; } *o = 0; }
// a number as the vector has it: value, whether there is one, the tolerance
static int number(const char *want, double v, int have, double tol)
{
	if (!strcmp(want, "-")) return !have;
	return have && fabs(atof(want) - v) <= tol + 1e-9;
}
static int one(const char *k, const char *want, const aprs_pkt_t *p)
{
	char t[80]; const char *got = 0;
	if (!strcmp(k, "type")) got = types[p->type];
	else if (!strcmp(k, "mice")) got = p->mice < MICE_N ? aprs_mice_names[p->mice] : "?";
	else if (!strcmp(k, "src")) got = p->src;
	else if (!strcmp(k, "to")) got = p->to;
	else if (!strcmp(k, "id")) got = p->id;
	else if (!strcmp(k, "ackid")) got = p->ackid;
	else if (!strcmp(k, "name")) got = p->name;
	else if (!strcmp(k, "text")) got = p->text;
	else if (!strcmp(k, "sym")) { t[0] = p->sym_t; t[1] = p->sym_c; t[2] = 0; return !strcmp(t, want); }
	if (got) { text(t, got); return !strcmp(t, want); }
	if (!strcmp(k, "lat")) return number(want, p->lat / 1e5, p->lat != APRS_NOPOS, 0.00002);
	if (!strcmp(k, "lon")) return number(want, p->lon / 1e5, p->lon != APRS_NOPOS, 0.00002);
	if (!strcmp(k, "course")) return number(want, p->course, p->course >= 0, 0);
	if (!strcmp(k, "speed")) return number(want, p->speed, p->speed != -1, 1);
	if (!strcmp(k, "alt")) return number(want, p->alt, p->alt != APRS_NOALT, 1);
	if (!strcmp(k, "amb")) return number(want, p->amb, 1, 0);
	if (!strcmp(k, "killed")) return number(want, p->killed, 1, 0);
	if (!strcmp(k, "msgcap")) return number(want, p->msg_cap, 1, 0);
	if (!strcmp(k, "emergency")) return number(want, p->emergency, 1, 0);
	if (!strcmp(k, "wdir")) return number(want, p->wx_dir, p->wx_dir >= 0, 0);
	if (!strcmp(k, "wind")) return number(want, p->wx_wind, p->wx_wind >= 0, 1);
	if (!strcmp(k, "gust")) return number(want, p->wx_gust, p->wx_gust >= 0, 1);
	if (!strcmp(k, "hum")) return number(want, p->wx_hum, p->wx_hum >= 0, 0);
	if (!strcmp(k, "temp")) return number(want, p->wx_temp / 10.0, p->wx_temp != APRS_NOTEMP, 0.1);
	if (!strcmp(k, "press")) return number(want, p->wx_press / 10.0, p->wx_press >= 0, 0.1);
	if (!strcmp(k, "rain")) return number(want, p->wx_rain / 10.0, p->wx_rain >= 0, 0.1);
	if (!strcmp(k, "phgkm")) return number(want, p->phg_km, p->phg_km > 0, 1);
	if (!strcmp(k, "tseq")) return number(want, p->tl_seq, p->telem > 0, 0);
	if (!strcmp(k, "ta1")) return number(want, p->tl_a[0], p->telem > 0, 0);
	return -1;
}
static void vectors(const char *path)
{
	FILE *f = fopen(path, "r");
	CHECK(f, "%s", path);
	if (!f) return;
	char line[1024]; int cases = 0;
	while (fgets(line, sizeof line, f)) {
		if (line[0] == '#' || line[0] == '\n') continue;
		line[strcspn(line, "\n")] = 0;
		char *c[4]; int nc = 0;
		for (char *s = line; s && nc < 4; ) { c[nc++] = s; s = strchr(s, '\t'); if (s) *s++ = 0; }
		CHECK(nc == 4, "%s: %d columns", c[0], nc);
		if (nc != 4) continue;
		uint8_t fr[600]; aprs_pkt_t p;
		CHECK(aprs_parse(fr, frame(c[1], c[2], fr), &p), "%s: no frame", c[0]);
		cases++;
		for (char *s = strtok(c[3], " "); s; s = strtok(0, " ")) {
			char *e = strchr(s, '='); if (!e) { CHECK(0, "%s: %s", c[0], s); continue; }
			*e = 0;
			int r = one(s, e + 1, &p);
			CHECK(r == 1, "%s: %s is not %s%s (type %s, text '%s')", c[0], s, e + 1, r < 0 ? " (unknown key)" : "", types[p.type], p.text);
		}
	}
	fclose(f);
	printf("%s: %d cases\n", path, cases);
}

static void back(int fmt, int32_t lat, int32_t lon, int dao, int amb, aprs_pkt_t *p)
{
	aprs_pos_t q = { lat, lon, -1, -1, APRS_NOALT, '/', '>', 0, (uint8_t)dao, 0, "", (uint8_t)amb };
	char info[100], dst[8] = "APRS"; uint8_t f[200];
	int n = aprs_info_pos(&q, fmt, info, sizeof info, dst);
	ax25_put_addr(f, dst, 0, 0, 0); ax25_put_addr(f + 7, "EA7ZZZ", 0, 1, 0); f[14] = 0x03; f[15] = 0xF0;
	memcpy(f + 16, info, (size_t)n);
	aprs_parse(f, 16 + n, p);
}
static void positions(void)
{
	static const double half[4] = { 0.005 / 60, 0.00001, 0.005 / 60, 0.0005 / 60 };	// plain, compressed, Mic-E, plain with DAO
	unsigned r = 1; int moved = 0, far = 0;
	for (int i = 0; i < 40000; i++) {
		r = r * 1103515245u + 12345u; int32_t la = (int32_t)(r % 18000001u) - 9000000;
		r = r * 1103515245u + 12345u; int32_t lo = (int32_t)(r % 36000001u) - 18000000;
		if (i < 4) { la = i & 1 ? 9000000 : -9000000; lo = i & 2 ? 18000000 : -18000000; }
		for (int m = 0; m < 4; m++) {
			aprs_pkt_t a, b; int fmt = m == 3 ? FMT_PLAIN : m, edge = m == FMT_MICE && (lo > 17999000 || lo < -17999000);
			back(fmt, la, lo, m == 3, 0, &a);
			if (abs(a.lat - la) > half[m] * 1e5 + 2 || (!edge && abs(a.lon - lo) > half[m] * 1e5 + 2)) far++;
			back(fmt, a.lat, a.lon, m == 3, 0, &b);
			if (m < 3 ? b.lat != a.lat || b.lon != a.lon : abs(b.lat - a.lat) > 2 || abs(b.lon - a.lon) > 2) moved++;
		}
	}
	CHECK(!far, "positions off by more than half a step: %d", far);
	CHECK(!moved, "positions that move when written again: %d", moved);
	aprs_pkt_t p;
	back(FMT_PLAIN, 3699999, -599999, 0, 0, &p); CHECK(p.lat == 3700000 && p.lon == -600000, "59.999 minutes carry to the degree: %d %d", p.lat, p.lon);
	back(FMT_PLAIN, 3653999, -629999, 1, 2, &p); CHECK(p.amb == 2 && p.lat == 3653333 && !p.text[0], "ambiguity: cut, and no DAO: %d", p.lat);
}
static void il2p(void)	// type 1: the CRC is right for the frame the receiver rebuilds, whatever C bits the caller left
{
	for (int c = 0; c < 4; c++) {
		uint8_t f[200], g[200], o[260], h[IL2P_HDR], out[340]; int fx = 0;
		int n = ax25_from_tnc2("EA7JRS-9>APLJRT:!3631.80N/00617.00W>hola", f, sizeof f);
		if (c & 1) f[6] |= 0x80;
		if (c & 2) f[13] |= 0x80;
		int m = il2p_encode(f, n, o, sizeof o);
		CHECK(m && il2p_header(o, h) == 0, "IL2P header");
		int sz = il2p_payload_size(h);
		int l = il2p_decode(h, o + IL2P_HDR_ALL, o + IL2P_HDR_ALL + sz, out, sizeof out, &fx);
		memcpy(g, f, (size_t)n); ax25_normalize(g, n);
		CHECK(l == n && !memcmp(out, g, (size_t)n), "IL2P frame, C bits %d", c);
		// one byte wrong in the payload: the Reed-Solomon code puts it right, and then the CRC has to agree
		o[IL2P_HDR_ALL + 3] ^= 0x55; fx = 0;
		CHECK(il2p_decode(h, o + IL2P_HDR_ALL, o + IL2P_HDR_ALL + sz, out, sizeof out, &fx) == n, "IL2P with an error, C bits %d", c);
	}
}
// IL2P goes out with 16 parity bytes a block (FEC level 1, "max FEC"); both levels are read
static void il2p_levels(void)
{
	static const uint8_t l0a[45] = {	// EA7JRS-9>APLJRT:!3631.80N/00617.00W>hola at level 0, as every equipment sent it until December 2026
		0x68, 0xC8, 0x80, 0x28, 0xE8, 0xCC, 0xCF, 0x35, 0x1C, 0x26, 0x45, 0x45, 0xF4, 0xB7, 0xAF, 0x2C, 0x63, 0x34, 0xE7, 0x31, 0xAC, 0x2C, 0xE8, 0xB1,
		0x61, 0x99, 0x6A, 0x21, 0x32, 0x86, 0x0D, 0xE8, 0x40, 0x70, 0x06, 0x0B, 0xD7, 0xF8, 0x1C, 0xE7, 0x7F, 0x0E, 0x7F, 0x7F, 0x5A };
	static const uint8_t l0b[52] = {	// EA7JRS-9>APLJRT,WIDE1-1:>level 0 (a type 0 header: the whole frame is the payload)
		0x0F, 0x70, 0xB3, 0x6F, 0x43, 0x98, 0x48, 0x26, 0xFC, 0x3D, 0x4A, 0x8D, 0x9F, 0xD2, 0x5D, 0x85, 0x31, 0x11, 0x0C, 0xEC, 0x1F, 0x96, 0x23, 0xA9,
		0x28, 0x88, 0x66, 0xFA, 0xA5, 0xA6, 0x23, 0xA3, 0x6D, 0x04, 0x8A, 0x8E, 0xAE, 0x43, 0x2D, 0x28, 0x76, 0x2F, 0x8A, 0x09, 0xBF, 0x1E, 0xF4, 0xF3,
		0x25, 0x47, 0x7F, 0x0E };
	static const char *const txt[2] = { "EA7JRS-9>APLJRT:!3631.80N/00617.00W>hola", "EA7JRS-9>APLJRT,WIDE1-1:>level 0" };
	for (int k = 0; k < 2; k++) {
		uint8_t f[200], o[300], e[300], h[IL2P_HDR], out[340]; int fx = 0;
		uint8_t raw[200];
		int n = ax25_from_tnc2(txt[k], f, sizeof f), pay = k ? n : n - 16;
		memcpy(raw, f, (size_t)n);	// (a type 0 header carries the frame as it was given; type 1 rebuilds it)
		ax25_normalize(f, n);
		// level 0, as it was sent: still read
		const uint8_t *old = k ? l0b : l0a; int no = k ? (int)sizeof l0b : (int)sizeof l0a;
		memcpy(e, old, (size_t)no);
		CHECK(il2p_header(e, h) == 0 && il2p_payload_size(h) == no - IL2P_HDR_ALL - IL2P_CRC, "IL2P level 0 header, frame %d", k);
		int sz = il2p_payload_size(h);
		CHECK(il2p_decode(h, e + IL2P_HDR_ALL, e + IL2P_HDR_ALL + sz, out, sizeof out, &fx) == n && !memcmp(out, k ? raw : f, (size_t)n) && !fx, "IL2P level 0 read, frame %d", k);
		// what goes out now: level 1, 16 parity bytes
		int m = il2p_encode(f, n, o, sizeof o);
		CHECK(m == IL2P_HDR_ALL + pay + 16 + IL2P_CRC && il2p_header(o, h) == 0 && il2p_payload_size(h) == pay + 16, "IL2P level 1 size %d, frame %d", m, k);
		sz = il2p_payload_size(h);
		for (int bad = 8; bad <= 9; bad++) {		// 8 bytes wrong are put right; 9 are not, and nothing comes out
			memcpy(e, o, (size_t)m);
			for (int i = 0; i < bad; i++) e[IL2P_HDR_ALL + 2 + 3 * i] ^= (uint8_t)(0x11 * (i + 1));
			fx = 0;
			int l = il2p_decode(h, e + IL2P_HDR_ALL, e + IL2P_HDR_ALL + sz, out, sizeof out, &fx);
			if (bad == 8) CHECK(l == n && !memcmp(out, f, (size_t)n) && fx == 8, "IL2P level 1, 8 bytes wrong: read (%d, %d put right), frame %d", l, fx, k);
			else CHECK(l == 0, "IL2P level 1, 9 bytes wrong: not read (%d), frame %d", l, k);
		}
	}
	// the longest that fits ax25.c's 300-byte transmit body: 249 bytes of payload (two blocks from 240 on)
	uint8_t big[300], o[300];
	int n = ax25_from_tnc2("EA7JRS-9>APLJRT:>", big, sizeof big);
	for (int i = n; i < 300; i++) big[i] = (uint8_t)('A' + i % 26);
	CHECK(il2p_encode(big, 16 + 239, o, sizeof o) == IL2P_HDR_ALL + 239 + 16 + IL2P_CRC, "IL2P level 1, one block of 239");
	CHECK(il2p_encode(big, 16 + 249, o, sizeof o) == IL2P_HDR_ALL + 249 + 32 + IL2P_CRC, "IL2P level 1, 249 bytes in two blocks");
	CHECK(il2p_encode(big, 16 + 250, o, sizeof o) == 0 && ax25_tx_kind(big, 16 + 250, FEC_IL2P) == FEC_AX25 && ax25_tx_kind(big, 16 + 249, FEC_IL2P) == FEC_IL2P, "IL2P level 1, 250 bytes: too long, goes as AX.25");
}

// The bit fixer goes by the demodulator's doubt (ax25_rx_bitq): a wrong tone is put right where it was unsure (one, or
// two of them) and nowhere else. A receiver of bare bits (ax25_rx_bit) tries every bit: one tone wrong, wherever it is
static uint8_t got_f[400]; static int got_n, got_len, got_fixed;
static void on_frame(const uint8_t *f, int len, int kind, int fixed, void *ctx) { (void)kind; (void)ctx; memcpy(got_f, f, (size_t)len); got_len = len; got_fixed = fixed; got_n++; }
static int bit_at(const uint8_t *b, int i) { return (b[i >> 3] >> (7 - (i & 7))) & 1; }
static int through(const uint8_t *f, int len, const int *bad, int nbad, const int *weak, int nweak, int mode)	// mode: 0 with quality, 1 the same with no fixing, 2 bare bits
{
	static uint8_t bits[2000]; static ax25_rx_t rx; static ax25_fec_t fx;
	int nb = ax25_tx_bits(f, len, FEC_AX25, 8, bits, sizeof bits);
	for (int k = 0; k < nbad; k++) bits[bad[k] >> 3] ^= (uint8_t)(0x80 >> (bad[k] & 7));
	ax25_rx_init(&rx, &fx, on_frame, 0);
	rx.nofix = mode == 1;
	got_n = 0; got_len = 0; got_fixed = 0;
	for (int i = 0; i < nb + 64; i++) {
		int q = 255, tone = i < nb ? bit_at(bits, i) : i & 1;
		for (int k = 0; k < nweak; k++) if (weak[k] == i) q = 20;
		if (mode == 2) ax25_rx_bit(&rx, tone); else ax25_rx_bitq(&rx, tone, q);
	}
	return got_n;
}
static void fixer(void)
{
	uint8_t f[200];
	int n = ax25_from_tnc2("EA7JRS-9>APLJRT,WIDE1-1:>test", f, sizeof f);
	ax25_normalize(f, n);
	const int a = 150, b = 230, far[2] = { 100, 300 }, both[2] = { a, b };
	CHECK(through(f, n, 0, 0, 0, 0, 0) == 1 && !got_fixed && got_len == n && !memcmp(got_f, f, (size_t)n), "with quality, clean");
	CHECK(through(f, n, &a, 1, &a, 1, 0) == 1 && got_fixed && !memcmp(got_f, f, (size_t)n), "an unsure tone wrong: put right");
	CHECK(through(f, n, &a, 1, far, 2, 0) == 0, "a sure tone wrong: left alone (%d)", got_n);
	CHECK(through(f, n, both, 2, both, 2, 0) == 1 && got_fixed && !memcmp(got_f, f, (size_t)n), "two unsure tones wrong: put right");
	CHECK(through(f, n, both, 2, &a, 1, 0) == 0, "two tones wrong, one of them sure: left alone (%d)", got_n);
	CHECK(through(f, n, &a, 1, &a, 1, 1) == 0, "no fixing asked (FSK): left alone (%d)", got_n);
	CHECK(through(f, n, &a, 1, 0, 0, 2) == 1 && got_fixed && !memcmp(got_f, f, (size_t)n), "bare bits, one tone wrong: put right");
	CHECK(through(f, n, both, 2, 0, 0, 2) == 0, "bare bits, two tones wrong: left alone (%d)", got_n);
}
int main(int argc, char **argv)
{
	vectors(argc > 1 ? argv[1] : "vectors/aprs.tsv");
	positions();
	il2p();
	il2p_levels();
	fixer();
	printf("vectors_test: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
