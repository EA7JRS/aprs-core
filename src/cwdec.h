// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// Morse decoder: 16-bit samples at 8 kHz in, text out. Integer arithmetic, no C library.
#pragma once
#include <stdint.h>
typedef struct {
	char text[40];		// what was heard, the newest at the end
	uint16_t wpm;
	char ident[5];		// cwdec_nav: the VOR / ILS ident heard more than once (2-4 letters), "" while there is none
	uint32_t seq;		// changes when anything new is heard
} cwdec_t;
extern cwdec_t cwdec;
void cwdec_clear(void);
void cwdec_pitch(int hz);	// the tone, 300 to 1000 Hz by 50; 5 to 40 WPM
void cwdec_nav(int on);		// a VOR / ILS ident (ICAO Annex 10: 1020 +-50 Hz, slow, repeated): call it again for a new frequency
void cwdec_samples(const int16_t *x, int n);
