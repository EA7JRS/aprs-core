// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// Damaged frames through the parser, and noise through the AX.25 / FX.25 / IL2P receivers. Built with the sanitizers
// (make seguro): any access out of bounds or overflow stops it. The fields that come out are checked for range.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aprs_fmt.h"
#include "ax25.h"

static const char *const seed[] = {
	"!4903.50N/07201.75W_220/004g005t077", "=/5L!!<*e7_7P[abc", "`(_fn\"Oj/>\"4V}hola=", ";LEADER   *092345z4903.50N/07201.75W>088/036",
	":EA7JRS   :hola{12}AB", ":EA7JRS   :ack12}AB", "T#005,199,000,255,073,123,01101001", "}A>B,C:!4903.50N/07201.75W-",
	"!4903.50N/07201.75W#PHG5132/A=001234!W42!|\"A&N|", "$GPRMC,063909,A,3349.4302,N,11700.3721,W,43.022,89.3,291099,13.6,E*52",
	")AID #2!4903.50N/07201.75WA", "!4903.50N/07201.75W-145.675MHz T088 -060 R25k",
};
static unsigned rnd = 1;
static unsigned r(void) { rnd = rnd * 1103515245u + 12345u; return rnd >> 8 & 0xFFFFFF; }
static int bad;
static void range(const aprs_pkt_t *p)
{
	int pos = p->lat != APRS_NOPOS;
	if ((pos && (p->lat < -9000100 || p->lat > 9000100 || p->lon < -18000100 || p->lon > 18000100)) || p->course < -1 || p->course > 360 ||
	    p->speed < -1 || p->phg_km < 0 || p->wx_press < -1 || p->type > AP_OTHER || p->mice >= MICE_N || strlen(p->text) > 67) bad++;
}
static void cb(const uint8_t *f, int len, int kind, int fixed, void *ctx) { (void)kind; (void)fixed; (void)ctx; aprs_pkt_t p; if (aprs_parse(f, len, &p)) range(&p); }
int main(int argc, char **argv)
{
	int n = argc > 1 ? atoi(argv[1]) : 100000;
	for (int i = 0; i < n; i++) {
		const char *s = seed[r() % (sizeof seed / sizeof seed[0])];
		int len = (int)strlen(s);
		if (r() % 4 == 0) len = 1 + (int)(r() % (unsigned)len);
		uint8_t *f = malloc((size_t)(16 + len));		// (the exact size: a byte read beyond it is caught)
		ax25_put_addr(f, r() & 1 ? "S32UVT" : "APRS", (int)(r() % 16), 0, 0); ax25_put_addr(f + 7, "EA7ZZZ", 1, 1, 0);
		f[14] = 0x03; f[15] = 0xF0; memcpy(f + 16, s, (size_t)len);
		for (unsigned k = r() % 5; k > 0; k--) f[16 + r() % (unsigned)len] = (uint8_t)r();
		aprs_pkt_t p; aprs_qsy_t q;
		if (aprs_parse(f, 16 + len, &p)) { range(&p); aprs_qsy(p.name, p.text, &q); }
		free(f);
	}
	static ax25_rx_t rx; static ax25_fec_t fx;
	ax25_rx_init(&rx, &fx, cb, 0);
	for (int i = 0; i < n * 10; i++) ax25_rx_bit(&rx, (int)(r() >> 5 & 1));
	printf("fuzz: %d frames, %d out of range\n", n, bad);
	return bad != 0;
}
