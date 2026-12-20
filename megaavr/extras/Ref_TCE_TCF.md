# AVR EB-series timers

## Scope
This document is relevant to the novel timer features introduced on the AVR EB-series parts. These peripherals are the Type F High Speed 24-bit timer/counter (TCF), the Type E High Res 16-bit timer/counter (TCE) with Waveform EXtension (WEX). Both of these interact with new PLL, a more substantial one than the DA/DB/DD had. Both timers interact with it in different ways - the TCF can operate normally from the PLL, running at up to 80 MHz, while the TCE can use the the high-speed clock from the PLL for HI-RES.

This document first gives a brief overview of the capabilities, and describe which options are automatically configured at startup by DxCore.

## Overview and practical use

### The PLL
The PLL is part of CLKCTRL.

The purpose of the PLL, which is not made as obvious as it should is twofold:
1. Provide a highspeed clock for the TCF and CCL
2. Provide a clock of 4 times the system clock, synchronous to the system clock, for TCE HIRES.



## The TCE Proper
As I'll explain in his section, WEX is not very useful to us - though it would appear that it's presence emboldens TCE, as the AVR LA-series, appears slated to get a 3-channel WEX-less TCE.





## Details:

The PLL is in fact fairly simple:

There are, in total, 9 register bits that control the PLL behavior.

(7 non-reserved bits in PLLCTRLA 1 in PLLCTRLB, and the PDIV4 bit in MCLKCTRKLB)

Of those bits, 2 are fixed (if bit 6 is a 1, or bit 1 is a 0, the PLL is off.

PLLCTRLA = 0bx0xxx-1x
PLLCTRLB = 0b-------x

Additionally, RUNSTBY is an old standby, we all know what that does.

That leaves us with 64 possibilities left.

Wait, let's look at PLLCTRLB's 1 bit. What does it do? It divides the PLL output frequency by two on the tap sent to asynchronous peripherals (that's TCF and the CCL). And that is, exactly, what it does. It's surprising, because it doesn't effect anything else, but it's simple. We can set that aside, it doesn't introduce new coomplexitites for the other bits.

And, we'll also leave aside external sources, because that's advanced stuff, you're just gonna be reading the datasheet anyway.

4 bits - 0b-00xx01x
2 bits: Divide by one of 4 options (1, 2, 4, 6) output must by 2.5-5.5 MHz
1 bit: multiply by 8 or 16
1 bit: PDIVB option for clock.

But wait, when using an internal clock source, we're starting with 16 or 20 MHz, with /1 or /2 division, that's out of spec!

Now that PLLCTRLA register looks like : 0b-001x01x

Thinking back to the two bullet-point list of what the PLL is for, and looking at the speed menu (shown below), we decide that the wacky speeds offered by the /6 divider aren't going to be fun, and we know that we need something 4 times the main system clock if we want to use HIRES. Obviously if I'm setting up the PLL for the core, I'm gonna make it so hires could work. And when we simply engage the PDIVB prescaler and switch to the PLL so configured, we arrive at a chip running at one of the 4 most popular speeds: 8, 16, 10, or 20 MHz!

**with internal clock, there are only four valid PLLCTRLA configurations!** (multiplied by 2 if you count runstandby)
| CTRLA| Div | Mult | 16 MHz     | 20 MHz     |CPU CLK 16 | CPU CLK 20 | Supported as clock option on DeCore
|------|----|-------|------------|------------|-----------|------------|------------
| 0x12 | /4 |   x8  |  32    MHz |  40    MHz |  8    MHz |  10    MHz | Yes
| 0x13 | /4 |  x16  |  64    MHz |  80    MHz | 16    MHz |  20    MHz | Yes
| 0x1A | /6 |   x8  |  21.33 MHz |  26.67 MHz |  5.33 MHz |   6.67 MHz | No - doing this effectively would require major changes to millis/timekeeping for little if any convincing benefit. See note for more invalider configuration.
| 0x1B | /6 |  x16  |  42.67 MHz |  53.33 MHz | 10.67 MHz |  13.33 MHz | No - doing this effectively would require major changes to millis/timekeeping for little if any convincing benefit.

**Invalid with internal clock source are:**

| CTRLA| Div | Mult | 16 MHz     | 20 MHz     |CPU CLK 16 | CPU CLK 20 | Supported as clock option on DeCore
|------|----|-------|------------|------------|-----------|------------|------------
| 0x0A | /2 |   x8  |   64   MHz |  80    MHz | 16    MHz |  10    MHz | No - refer to input frequency requirement for PLL. Dividing by two is well out of spec, and there's no compelling reason for this, when you could just do 0x13 which IS in spec!
| 0x0A | /2 |  x16  |  128   MHz | 160    MHz | 32    MHz |  20    MHz | No - This is way the hell beyond spec. Obviously I tried it - the chips didn';'t run at 32 MHz, surprising nobody.
| 0x02 | /1 |   x8  |  128   MHz | 160    MHz | 32    MHz |  40    MHz | No - Again, way, way beyond what they hardware can handle.
| 0x03 | /1 |  x16  |  256   MHz | 320    MHz | 64    MHz |  80    MHz | Nope, we can't get these to run at 80 meg.

**Invalid generally -




Configuration 1 ((WEX0.CTLA & 0x0F) == 0), supported by DxCore

| Pin | Option 1   |  Option 2  |
|-----|------------|------------|'
| WO0 | Normal pin |    PWM A   |
| WO1 | Normal pin |    PWM B   |
| WO2 | Normal pin |    PWM C   |
| WO3 | Normal pin |    PWM D   |
| WO4 | Normal pin |     -      |
| WO5 | Normal pin |     -      |
| WO6 | Normal pin |     -      |
| WO7 | Normal pin |     -      |

Configuration 2 ((WEX0.CTLA & 0x0F) != 0), unsupported by DxCore. You must manage the timer and WEX yourself and call takeOverTCE0() to do with DxCore:

| Pin | Option 1   |  Option 2  |
|-----|------------|------------|'
| WO0 | Normal pin |    PWM A   |
| WO1 | Normal pin |   *PWM A*  |
| WO2 | Normal pin |    PWM B   |
| WO3 | Normal pin |   *PWM B*  |
| WO4 | Normal pin |    PWM C   |
| WO5 | Normal pin |   *PWM C*  |
| WO6 | Normal pin |    PWM D   |
| WO7 | Normal pin |   *PWM D*  |

Analysis of configuration 2, obviously intended for BLDC motors:

1. We note that it is trivial to invert pin output (in no less than three places!). Thus the chart above is equivalent to:

| Pin | Option 1   |  Option 2  |
|-----|------------|------------|'
| WO0 | Normal pin |    PWM A   |
| WO1 | Normal pin |    PWM A   |
| WO2 | Normal pin |    PWM B   |
| WO3 | Normal pin |    PWM B   |
| WO4 | Normal pin |    PWM C   |
| WO5 | Normal pin |    PWM C   |
| WO6 | Normal pin |    PWM D   |
| WO7 | Normal pin |    PWM D   |

4 channels, each to one or both of two pins.





*For the lunatic fringe*

You wanted 8 PWMs out of TCE? You have 8 independently invertable outputs, you have programmable deadtime insertion.



### Whaaaa?! Can't I overclock something with it somehow?! It's called a PLL! That's 'Perpetual Liberation from Limits'!

No, like, honestly, you really can't in any way that is plausibly not a dumb idea.

You can set PLLCTRL to 1A and PDIVB to 0, thus using the undivided PLL as the system clock. I'm not going to be an enabler by writing the 21.33 MHz or 26.67 MHz timekeeping functions.

21.33 MHz could likely be turned down to 21.

26.67 MHz could likely be tuned down to 24 or 25 on most chips if you hate running within spec




     :00:00 : 00       00 :       00:00 : B0:00:06:00
     :03:00 : 00:10:00:00 : 00:32:00:00 : 00:00:00:00
00:00:00:00 : 00:00:00:00 : 00:00:00:00 : 00:00:00:00
00:00:00:00 : 00:00:00:00 : 00:00:00:00 : 00:00:00:00

