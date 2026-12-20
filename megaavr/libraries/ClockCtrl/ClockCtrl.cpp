void configXOSC32K(const X32K_OPT_t settings, const X32K_ENABLE_t enable) {
  #if (_AVR_PINCOUNT < 28 && CLOCK_SOURCE > 0)
    badCall("You cannot use an external low frequency crystal if system clock is from an external high frequency crystal without at least 28 pins.");
    badCall("How were you planning to wire the hardware? You can't have two crystals on PA0 and PA1, but this part doesn't have PF0/PF1.")
  #else
    uint8_t newval = settings | enable;
    // if any of the bits are "enable protected" we need to turn off the external crystal/clock.
    if ((CLKCTRL.XOSC32KCTRLA ^ newval) & (CLKCTRL_SEL_bm | CLKCTRL_CSUT_gm)) {
      _PROTECTED_WRITE(CLKCTRL.XOSC32KCTRLA, CLKCTRL.XOSC32KCTRLA & 0xFE); // disable external crystal
      while (CLKCTRL.MCLKSTATUS & CLKCTRL_XOSC32KS_bm); // unclear if this is immediately cleared or not...
    }
    _PROTECTED_WRITE(CLKCTRL.XOSC32KCTRLA, newval);
  #endif
}

#if (!defined(__AVR_DU__))
uint8_t enableAutoTune() {
  if ((CLKCTRL.MCLKCTRLA & 0x0F) != 0) {
    return 0xFF;
  }
  if (CLKCTRL.XOSC32KCTRLA & 0x01) {
    _PROTECTED_WRITE(CLKCTRL.XOSC32KCTRLA, X32K_HIGHPWR_START2S | X32K_ENABLED);
  }
  _PROTECTED_WRITE(CLKCTRL.OSCHFCTRLA, CLKCTRL.OSCHFCTRLA | 0x01);
  uint8_t csut = (CLKCTRL.XOSC32KCTRLA & CLKCTRL_CSUT_gm) >> 4;
  uint16_t verifytime = 500 + ((csut == 3) ? 2000 : (500 * csut));
  #if defined(MILLIS_USE_TIMERNONE)
    while (verifytime && (!(CLKCTRL.MCLKSTATUS & CLKCTRL_XOSC32KS_bm))) {
      delay(1);
      verifytime--;
    }
    if (verifytime) {
      return 0;
    }
  #else
    uint32_t startedAt = millis();
    while ((millis() - startedAt < verifytime) && (!(CLKCTRL.MCLKSTATUS & CLKCTRL_XOSC32KS_bm)));
    if (CLKCTRL.MCLKSTATUS & CLKCTRL_XOSC32KS_bm) {
      return 0;
    }
  #endif
  _PROTECTED_WRITE(CLKCTRL.OSCHFCTRLA, CLKCTRL.OSCHFCTRLA & 0xFE);// turn it back off - crystal not working
  return 1;
}


// uint8_t disableAutoTune()
// Returns 255 (-1) if autotune was not enabled.
// Returns 0 if autotune is successfully disabled.
int8_t disableAutoTune() {
  if (CLKCTRL.OSCHFCTRLA & 0x01) {
    _PROTECTED_WRITE(CLKCTRL.OSCHFCTRLA, CLKCTRL.OSCHFCTRLA & 0xFE);
    return 0x00;
  } else {
    return 0xFF;
  }
}
