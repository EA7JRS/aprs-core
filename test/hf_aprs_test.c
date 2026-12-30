// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// aprs-core: the HF APRS channel plan and the dial<->centre math (hf_aprs.c), plus vectors/hf_aprs.tsv.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hf_aprs.h"

static int checks, fails;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static const hf_aprs_chan_t *by_band(const char *b)
{
	for (int i = 0; i < hf_aprs_nchan; i++) if (!strcmp(hf_aprs_chan[i].band, b)) return &hf_aprs_chan[i];
	return 0;
}

int main(int argc, char **argv)
{
	// the dial math
	CHECK(hf_aprs_dial_hz(10149300u, 1600, 1800, 1) == 10147600u, "30m dial 1600/1800");
	CHECK(hf_aprs_dial_hz(10149300u, 2100, 2300, 1) == 10147100u, "30m dial 2100/2300");
	CHECK(hf_aprs_centre_hz(10147600u, 1600, 1800, 1) == 10149300u, "30m centre from dial");
	CHECK(hf_aprs_dial_hz(10149300u, 1600, 1800, 0) == 10151000u, "30m LSB dial");

	// the channel table
	const hf_aprs_chan_t *c30 = by_band("30m");
	CHECK(c30 && c30->standard && c30->mode == HFA_USB && c30->baud == 300, "30m: standard USB 300 bd");
	CHECK(c30 && hf_aprs_dial_hz(c30->centre_hz, HFA_TONE_LOW, HFA_TONE_HIGH, 1) == 10147600u, "30m default dial");
	CHECK(by_band("20m") && by_band("20m")->standard, "20m standard");
	CHECK(by_band("40m") && hf_aprs_dial_hz(by_band("40m")->centre_hz, HFA_TONE_LOW, HFA_TONE_HIGH, 1) == 7047600u, "40m dial 7.0476");
	CHECK(by_band("20m") && hf_aprs_dial_hz(by_band("20m")->centre_hz, HFA_TONE_LOW, HFA_TONE_HIGH, 1) == 14099600u, "20m dial 14.0996");
	CHECK(by_band("17m") && !by_band("17m")->standard, "17m experimental");
	const hf_aprs_chan_t *fm = by_band("10m FM");
	CHECK(fm && fm->mode == HFA_FM && fm->baud == 1200, "10m FM: 1200 bd FM");
	CHECK(hf_aprs_nchan == 8, "8 channels");

	// the conformance vectors
	FILE *f = fopen(argc > 1 ? argv[1] : "vectors/hf_aprs.tsv", "r");
	if (!f) { printf("no vectors\n"); return 1; }
	char line[300]; int cases = 0;
	while (fgets(line, sizeof line, f)) {
		if (line[0] == '#' || line[0] == '\n') continue;
		line[strcspn(line, "\r\n")] = 0;
		char *col[5]; int nc = 0;
		for (char *s = line; s && nc < 5; ) { col[nc++] = s; s = strchr(s, '\t'); if (s) *s++ = 0; }
		CHECK(nc == 5, "columns: %d", nc);
		if (nc != 5) continue;
		uint32_t centre = (uint32_t)strtoul(col[0], 0, 10), dial = (uint32_t)strtoul(col[4], 0, 10);
		uint16_t lo = (uint16_t)atoi(col[1]), hi = (uint16_t)atoi(col[2]); int usb = atoi(col[3]);
		CHECK(hf_aprs_dial_hz(centre, lo, hi, usb) == dial, "dial %s %s/%s usb=%s -> %s", col[0], col[1], col[2], col[3], col[4]);
		CHECK(hf_aprs_centre_hz(dial, lo, hi, usb) == centre, "centre back from %s", col[4]);
		cases++;
	}
	fclose(f);
	printf("hf_aprs: %d checks, %d failed (%d vectors)\n", checks, fails, cases);
	return fails ? 1 : 0;
}
