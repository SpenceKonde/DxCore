/*
  Copyright (c) 2018-2025 Spence Konde
  This library was written for DxCore

  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2.1 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General
  Public License along with this library; if not, write to the
  Free Software Foundation, Inc., 59 Temple Place, Suite 330,
  Boston, MA  02111-1307  USA

  </boilerplate>
*/

#ifndef CLOCKCTRL_H
#define CLOCKCTRL_H
#include <Arduino.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum X32K_OPT {
  X32K_LOWPWR_START31MS   = (CLKCTRL_CSUT_1K_gc  | CLKCTRL_LPMODE_bm),
  X32K_LOWPWR_START500MS  = (CLKCTRL_CSUT_16K_gc | CLKCTRL_LPMODE_bm),
  X32K_LOWPWR_START1S     = (CLKCTRL_CSUT_32K_gc | CLKCTRL_LPMODE_bm),
  X32K_LOWPWR_START2S     = (CLKCTRL_CSUT_64K_gc | CLKCTRL_LPMODE_bm),
  X32K_HIGHPWR_START31MS  = (CLKCTRL_CSUT_1K_gc),
  X32K_HIGHPWR_START500MS = (CLKCTRL_CSUT_16K_gc),
  X32K_HIGHPWR_START1S    = (CLKCTRL_CSUT_32K_gc),
  X32K_HIGHPWR_START2S    = (CLKCTRL_CSUT_64K_gc),
  X32K_EXTCLK             = (CLKCTRL_SEL_bm)
} X32K_OPT_t;

typedef enum X32K_ENABLE {
  X32K_DISABLED = (0x00),
  X32K_ENABLED  = (0x01),
  X32K_ALWAYSON = (0x81)
} X32K_ENABLE_t;


typedef enum AUTOTUNE_MODE {
  AUTOTUNE_NONE  = (0x00)
  AUTOTUNE_X32  = (0x01)
  #if defined(__AVR_DU__)
  AUTOTUNE_USB  = (0x02)
  #endif
  } AUTOTUNE_MODE_t;

}

#ifndef __cplusplus
void configXOSC32K(X32K_OPT_t settings, X32K_ENABLE_t enable);
#endif
// attempts to configure the external crystal or oscillator.
// see above for valid values of these two arguments. This handles the enable-locking of many of these bits.
// which means it may disable this clock source (CSUT is long enough that you may care. )

// void disableXOSC32K()
// disables the external 32.768 kHz oscillator
#define disableXOSC32K() _PROTECTED_WRITE(CLKCTRL.XOSC32KCTRLA, (CLKCTRL.XOSC32KCTRLA & 0xFE))

// since CLKCTRL.MCLKSTATUS & CLKCTRL_XOSC32KS_bm won't be true until something requests that clock source, you have to actually enable autotune in order to check the status...

#if !defined(__cplusplus)
uint8_t enableAutoTune(AUTOTUNE_MODE_t);
#elif defined(__AVR_DU__)
uint8_t enableAutoTune(AUTOTUNE_MODE_t = AUTOTUNE_USB);
#else
uint8_t enableAutoTune(AUTOTUNE_MODE_t = AUTOTUNE_X32);
#endif


// if configXOSC32K() was previously called, those settings will be retained, otherwise external oscillator is enabled with
// 2 second startup time and normal (not low power) crystal.
// Returns 1 if autotune was not successfully enabled - waited for CSUT + 0.5 seconds, and status still reported XOSC32K as not running/stable!
// Returns 255 (-1) if the current main clock source isn't the internal HF oscillator (presumably it's either external clock/crystal)
// under this circumstance, autotune will not impact the main clock - and the main clock, in fact, is likely more accurate than autotune would achieve.
// Returns 0 if autotune is successfully enabled within the time permitted by XOSC32KCTRLA's currently configured CSUT bits.

int8_t disableAutoTune();
// Returns 255 (-1) if autotune was not enabled.
// Returns 0 if autotune is successfully disabled.
// Any other value should be a can't-happen


inline void SoftwareReset() {
  _PROTECTED_WRITE(RSTCTRL.SWRR, 1);
}
// Reset immediately. The bootloader, if present, will run.

inline void ResetWithWDT() {
  _PROTECTED_WRITE(WDT.CTRLA, WDT_PERIOD_8CLK_gc); //enable the WDT, minimum timeout
  while (1); // spin until reset
}
// Reset after a very short delay. The bootloader, if present, will not run.

// C++ prototypes. C-definitions are grouped above by function.
#ifdef __cplusplus
}
void configXOSC32K(X32K_OPT_t = X32K_HIGHPWR_START2S, X32K_ENABLE_t = X32K_ENABLED);
#endif


#endif
