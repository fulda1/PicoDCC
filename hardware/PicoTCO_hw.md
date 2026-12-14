# PicoTCO

Hardware notes for PicoTCO.

You solder main part + XpressNet part, you skip IC5, R1, R2, J1, X1 and **X4** _(I forget X4 soldered, but it make no sense, device is powered from XpressNet)_. C1 can be skipped as well<br/>

## Power
This version is powered directly from XpressNet. It means, you do not need external power, you not use terminal X4. You can skip capacitor C1, except you have some extra long XpressNet cables.

## RS485 driver
For XpressNet is crucial RS485. Some cheap alternatives to MAX485 are not stable enough, when they are on disconnected line. For this case you can add resistors R22 and R23. For cases you have original MAX485, you do not need them. Once you have long line and you fear about bouncing on wire end, you can add R21 as terminator. I newer saw problems like this then I never used them.

## Buttons and switches connection
Buttons and switches are connected in matrix. It means, each one must contain diode (recommended is schottky diode like 1N4148). Cathode pointing to X2 anode through switch to X3. Each source code contains mapping table. most of them are straight forward. Same as labels on PCB. just for "button" version we have 2 buttons per turnout. Small calculation is needed then.

Connection example diagram can be found in [PicoDCC hardware](PicoDCC_hw.md) section.
