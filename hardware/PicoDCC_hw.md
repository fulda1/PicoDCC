# PicoDCC

Hardware notes for PicoDCC.

You solder main part + DCC part, you skip IC4, R21, R22, R23 and J2. You can decide, you will use X1 or J1 as output. **Not** recommended to use both.

## Power
For power see limits defined by IC5 / TC4428 (or alternatives like IR4428, IXDF604, MAX3328, MCP1408, etc.). Majority of them have maximum voltage 12V. As supply voltage is used directly to power this chip, power source cannot deliver more than 12V. Based on quality of power source, you must use proper capacity of C1 capacitor. For modern good quality power sources this capacitor can be skipped at all, for low quality power sources you must use good capacitor with high capacity.
Same chip limit maximum output current. You can see, here is protection based on serial resistors R1 and R2 only. This is enough for wired connections, but not for train running on rails. It is strongly recommended to add one more fuse or PPTC (polyswitch). Read carefully datasheet of your IC5. They have big spread in maximum allowed current. My one allow up to 1.5A. Based on your maximum current, you must calculate value of R1 and R2. Used formula is power voltage divided by maximum current divided by two. In my example power voltage is 12V, maximum requested current is 0.5A. R1(R2) = (12 / 0.5) / 2 = 24 / 2 = 12 Ω.

## Buttons and switches connection
Buttons and switches are connected in matrix. It means, each one must contain diode (recommended is schottky diode like 1N4148). Cathode pointing to X2 anode through switch to X3. Each source code contains mapping table. most of them are straight forward. Same as labels on PCB. just for "button" version we have 2 buttons per turnout. Small calculation is needed then.

See connection example diagram:
![PicoTCO](/hardware/Connection_example.jpg "PicoTCO photo")
I guess diagram is self explanatory.
