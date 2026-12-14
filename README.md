# PicoDCC
Minimalistic throttle fith minimalistic DCC command station or XpressNet interface

It is configured in software, software is compiled and managed as Arduino code using [CH32 core](https://github.com/openwch/arduino_core_ch32).

Two variants of hardware exist:
* Direct DCC - acting as basic DCC command station with minimalistic booster, it can be extended by another booster like Fremo Spax (recommended)
* XpressNet - acting as XpressNet throttle and need regular XpressNet command station

For each is exist 3 variants of software
* Buttons - two push buttons for each turnout. State is transmitted as long as button is pressed.
* Toggle - one button for one turnout. Each press change between straight and diverge. State is transmitted as long as button is pressed.
* Switch - one switch per turnout. Closed switch mean straight position, open switch mean diverge direction. State is transmitted for time period defined in code

_Note:_ XpressNet version not finished yet. Just "button" version as beta.

Direct DCC version is called "PicoDCC", XpressNet version is called "PicoTCO"

Example, how to connect PicoDCC to track. For more details see [hardware](https://github.com/fulda1/PicoDCC/tree/main/hardware) section
![PicoTCO](/hardware/Connection_example.jpg "PicoTCO photo")

PicoDCC soldered as DCC command station:
![PicoDCC](/hardware/PicoDCC.jpg "PicoDCC photo")

PicoTCO soldered as XpressNet throttle:
![PicoTCO](/hardware/PicoTCO.jpg "PicoTCO photo")
