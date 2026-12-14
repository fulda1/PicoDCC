# PicoDCC
Hardware section - schematic and PCB board.
I'm using outdated CAD for my hardware, then only pdf and gerber are available for share.

Some notes about soldering and parts.

_Note:_ capacitors C10 to C15. Some users like them, I'm not big friend of capacitors with matrix keyboards. I did not solder them at all.

## Direct DCC version (PicoDCC)
You solder main part + DCC part, you skip IC4, R21, R22, R23 and J2. You can decide, you will use X1 or J1 as output. **Not** recommended to use both.
[Details about PicoDCC hardware](PicoDCC_hw.md)

## XpressNet version (PicoTCO)
You solder main part + XpressNet part, you skip IC5, R1, R2, J1, X1 and **X4** _(I forget X4 soldered, but it make no sense, device is powered from XpressNet)_.<br/>
_Note:_ about resistors R21, R22 and R23. They are used only when you have low quality MAX485 equivalent. I'm not soldering them as I'm using original one.
[Details about PicoTCO hardware](PicoTCO_hw.md)

Direct DCC version is called "PicoDCC", XpressNet version is called "PicoTCO"

PicoDCC soldered as DCC command station:
![PicoDCC](/hardware/PicoDCC.jpg "PicoDCC photo")

PicoTCO soldered as XpressNet throttle:
![PicoTCO](/hardware/PicoTCO.jpg "PicoTCO photo")
