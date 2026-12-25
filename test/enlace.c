// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Manuel - EA7JRS
// Not run: linked with every module and no C library, so that a file a radio would miss is missed here first.
#include "adsp.h"
#include "aprs_fmt.h"
#include "aprs_rules.h"
#include "ax25.h"
#include "cwdec.h"
#include "cwkeyer.h"
#include "geo.h"
#include "rs8.h"
void *const todo[] = { adsp_run, aprs_parse, aprs_info_pos, aprs_qsy, aprs_passcode, aprs_call_check, aprs_path_check, ax25_rx_bit, ax25_tx_bits, cwkeyer_tick, cwdec_samples, cwdec_nav, geo_locator, geo_bearing,
		       wmm_declination, geo_sun_alt, encode_rs_8, decode_rs_8 };
