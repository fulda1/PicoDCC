# PicoTCO

Hardware notes for PicoTCO.

You solder main part + XpressNet part, you skip IC5, R1, R2, J1, X1 and **X4** _(I forget X4 soldered, but it make no sense, device is powered from XpressNet)_. C1 can be skipped as well<br/>

## Power
This version is powered directly from XpressNet. It means, you do not need external power, you not use terminal X4. You can skip capacitor C1, except you have some extra long XpressNet cables.

## RS485 driver
For XpressNet is crucial RS485...

## Buttons and switches connection
Buttons and switches are connected in matrix. It means, each one must contain diode (recommended is schottky diode like 1N4148). Cathode pointing to X2 anode through switch to X3. Each source code contains mapping table. most of them are straight forward. Same as labels on PCB. just for "button" version we have 2 buttons per turnout. Small calculation is needed then.

See connection example diagram:
![PicoTCO](/hardware/Connection_example.jpg "PicoTCO photo")
I guess diagram is self explanatory.
