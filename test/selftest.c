// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// aprs-core · SelfTest de conformidad del parser APRS (autoridad del ecosistema).
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "aprs_fmt.h"

static int checks = 0, fails = 0;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int enc_addr(uint8_t *o, const char *call) {
	const char *d = strchr(call, '-');
	int n = d ? (int)(d - call) : (int)strlen(call);
	if (n > 6) n = 6;
	for (int i = 0; i < 6; i++) o[i] = (uint8_t)((i < n ? call[i] : ' ') << 1);
	o[6] = (uint8_t)(0x60 | ((d ? atoi(d + 1) : 0) & 0x0F) << 1);
	return 7;
}
static int frame(uint8_t *f, const char *dst, const char *src, const char *info) {
	int k = 0;
	k += enc_addr(f + k, dst);
	k += enc_addr(f + k, src);
	f[k - 1] |= 0x01;
	f[k++] = 0x03; f[k++] = 0xF0;
	int il = (int)strlen(info);
	memcpy(f + k, info, il); k += il;
	return k;
}
static int parse(const char *dst, const char *src, const char *info, aprs_pkt_t *p) {
	uint8_t f[340];
	int n = frame(f, dst, src, info);
	return aprs_parse(f, n, p);
}

int main(void) {
	aprs_pkt_t p;

	// Mic-E estándar: S32UVT -> Returning (bits 100)
	CHECK(parse("S32UVT", "EA7ZZZ-9", "`(_fn\"Oj/", &p) && p.type == AP_MICE && p.mice == MICE_M3
	      && !strcmp(aprs_mice_names[p.mice], "Returning") && !p.emergency, "mice std: %d '%s'", p.mice, aprs_mice_names[p.mice < 9 ? p.mice : 0]);
	CHECK(p.lat > 3342600 && p.lat < 3342800 && p.lon < -11212000 && p.lon > -11214000, "mice pos: %d %d", p.lat, p.lon);

	// Mic-E emergencia: 332UVT -> código 000, misma latitud
	CHECK(parse("332UVT", "EA7ZZZ-9", "`(_fn\"Oj/", &p) && p.type == AP_MICE && p.mice == MICE_EMERG
	      && p.emergency && !strcmp(aprs_mice_names[p.mice], "Emergency"), "mice emerg: %d emg %d", p.mice, p.emergency);

	// !DAO! afina la posición (49 03.50 N + 0.004' = 49.0584)
	CHECK(parse("APRS", "EA7ZZZ", "!4903.50N/07201.75W-!W42!", &p) && p.lat > 4905830 && p.lat < 4905850,
	      "dao lat: %d", p.lat);

	// Telemetría base-91: "A=123 (seq), &N=500 (a1)
	CHECK(parse("APRS", "EA7ZZZ", "!4903.50N/07201.75W-|\"A&N|", &p) && p.telem >= 1 && p.tl_seq == 123 && p.tl_a[0] == 500,
	      "tele: n=%d seq=%d a0=%d", p.telem, p.tl_seq, p.tl_a[0]);

	// PHG (data extension) fuera del comentario. (PHGR de 5 dígitos SIN separador: cuestión de conformidad abierta, ver vectors/README.md)
	CHECK(parse("APRS", "EA7ZZZ", "=3352.00S/15112.00E#PHG5132Digi", &p) && !strcmp(p.text, "Digi"), "phg text: '%s'", p.text);

	// Altitud /A= en pies -> metros
	CHECK(parse("APRS", "EA7ZZZ", "!4903.50N/07201.75W-/A=001234Base", &p) && p.alt == 376 && !strcmp(p.text, "Base"),
	      "alt: %d '%s'", p.alt, p.text);

	// Objeto vivo
	CHECK(parse("APRS", "EA7ZZZ", ";LEADER   *092345z4903.50N/07201.75W>088/036", &p) && p.type == AP_OBJECT
	      && !strcmp(p.name, "LEADER") && !p.killed, "obj: %d '%s' k%d", p.type, p.name, p.killed);

	printf("%d comprobaciones, %d fallos\n", checks, fails);
	return fails ? 1 : 0;
}
