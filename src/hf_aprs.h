// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// aprs-core: HF APRS channel plan and the dial<->centre<->tones relationship, shared by every device so the numbers
// are identical across the ecosystem. On HF, APRS is AX.25 at 300 baud over SSB (USB) with 200 Hz shift AFSK; the
// transceiver DIAL (suppressed carrier) sits below the RF centre by the midpoint of the tone pair:
//   dial = centre - (tone_low + tone_high) / 2        (USB)
//   dial = centre + (tone_low + tone_high) / 2        (LSB)
// so the RF centre is fixed per band and the dial shifts with the TNC tones (1600/1800 -> mid 1700; 2100/2300 -> 2200).
// Sources: aprs.net.au/hf (European pairs), aprs.org; 30 m 10.1476 MHz USB (1600/1800) is the main HF APRS channel.
#pragma once
#include <stdint.h>

enum { HFA_USB, HFA_FM };	// USB: 300 bd AFSK on SSB; FM: 1200 bd Bell 202 (10 m FM only)

typedef struct {
	const char *band;	// "30m"
	uint32_t centre_hz;	// RF centre (FSK midpoint) for USB; the carrier for FM
	uint16_t baud;		// 300 (HF SSB) or 1200 (10 m FM)
	uint8_t mode;		// HFA_USB or HFA_FM
	uint8_t standard;	// 1 established HF APRS channel, 0 experimental / sparse
	const char *note;
} hf_aprs_chan_t;

extern const hf_aprs_chan_t hf_aprs_chan[];
extern const int hf_aprs_nchan;

// default HF APRS tone pair (Hz): Bell-202-style 200 Hz shift as DireWolf / SoundModem use on HF
#define HFA_TONE_LOW  1600
#define HFA_TONE_HIGH 1800

// dial (suppressed carrier) from the RF centre and the tone pair; usb != 0 for USB (the HF APRS norm), 0 for LSB.
uint32_t hf_aprs_dial_hz(uint32_t centre_hz, uint16_t tone_low, uint16_t tone_high, int usb);
// the inverse: the RF centre from a dial reading and the tone pair.
uint32_t hf_aprs_centre_hz(uint32_t dial_hz, uint16_t tone_low, uint16_t tone_high, int usb);
