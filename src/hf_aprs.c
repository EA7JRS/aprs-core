// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// aprs-core: HF APRS channel plan (hf_aprs.h).
#include "hf_aprs.h"

// RF centre frequencies (Hz). The USB dial for the default 1600/1800 tones is centre - 1700 Hz:
//   40m 7.0476  30m 10.1476  20m 14.0996  17m 18.1043  15m 21.1043  12m 24.9243  10m 28.1183 (MHz, USB dial)
// 30 m is the main HF APRS channel. 40/30/20 m are established (aprs.net.au European pairs); 17-10 m are experimental
// and sparsely used, kept here so every device agrees on one number. 10 m FM (29.250) is 1200 bd Bell 202, no offset.
const hf_aprs_chan_t hf_aprs_chan[] = {
	{ "40m",     7049300u, 300, HFA_USB, 1, "RPR/APRS mainly in Europe (dial 7.0476 USB with 1600/1800)" },
	{ "30m",    10149300u, 300, HFA_USB, 1, "Main HF APRS channel (dial 10.1476 USB with 1600/1800)" },
	{ "20m",    14101300u, 300, HFA_USB, 1, "Dial 14.0996 USB = 14.103 LSB (same RF signal)" },
	{ "17m",    18106000u, 300, HFA_USB, 0, "Experimental; keep <=500 Hz BW in 18.100-18.109 (IARU R1)" },
	{ "15m",    21106000u, 300, HFA_USB, 0, "Experimental; IARU R1 digital segment 21.070-21.110" },
	{ "12m",    24926000u, 300, HFA_USB, 0, "Experimental; keep <=500 Hz BW in 24.915-24.929 (IARU R1)" },
	{ "10m",    28120000u, 300, HFA_USB, 0, "Experimental; intercontinental links at solar peaks" },
	{ "10m FM", 29250000u, 1200, HFA_FM, 0, "1200 bd Bell 202 FM; mobiles during band openings" },
};
const int hf_aprs_nchan = (int)(sizeof hf_aprs_chan / sizeof hf_aprs_chan[0]);

static uint32_t mid(uint16_t lo, uint16_t hi) { return ((uint32_t)lo + (uint32_t)hi) / 2u; }

uint32_t hf_aprs_dial_hz(uint32_t centre_hz, uint16_t tone_low, uint16_t tone_high, int usb)
{
	uint32_t m = mid(tone_low, tone_high);
	return usb ? centre_hz - m : centre_hz + m;
}

uint32_t hf_aprs_centre_hz(uint32_t dial_hz, uint16_t tone_low, uint16_t tone_high, int usb)
{
	uint32_t m = mid(tone_low, tone_high);
	return usb ? dial_hz + m : dial_hz - m;
}
