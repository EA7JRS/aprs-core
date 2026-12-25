// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// The Morse decoder (cwdec.c) at every pitch of Settings > CW pitch (300 to 1000 Hz, by 50): each needs its tones in
// coef's table, or the decoder listens somewhere else. "CQ EA7JRS" at 20 WPM, clean.
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include "cwdec.h"
static double ph; static int hz;
static void emit(int dots, int on)
{
	int16_t b[480];		// 60 ms: a dot at 20 WPM
	while (dots--) { for (int i = 0; i < 480; i++) { ph += 2 * M_PI * hz / 8000; b[i] = (int16_t)(on ? 8000 * sin(ph) : 0); } cwdec_samples(b, 480); }
}
int main(void)
{
	int fails = 0;
	for (hz = 300; hz <= 1000; hz += 50) {
		cwdec_clear(); cwdec_pitch(hz); emit(10, 0);
		for (const char *p = "-.-. --.- / . .- --... .--- .-. ... /"; *p; p++)
			if (*p == ' ') emit(2, 0); else if (*p == '/') emit(4, 0); else { emit(*p == '-' ? 3 : 1, 1); emit(1, 0); }
		int ok = strstr(cwdec.text, "CQ EA7JRS") != 0;
		printf("%s   CW pitch %d Hz: \"%s\"\n", ok ? "ok" : "FAIL", hz, cwdec.text); fails += !ok;
	}
	printf("cwpitch_test: %d failed\n", fails);
	return fails != 0;
}
