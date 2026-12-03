/* PicoDCC
  This is minimalist "command station" designed for geeks running small layouts like Inglenook or module station with theoretical standalone run.
  It can control up to 32 accessory and one locomotive.
  It have not any configuration possibility, it is expected, all configuration is done as part of compilation.
  See "Config section" bellow

  Positions 1 to 32 are dedicated for accessory outputs.
  position 33 (30 + 3) is dedicated for Direction switch (switch, not button) of controlled locomotive
  position 34 (30+4) is dedicated for function F0 (lights) of controlled locomotive (switch closed = lights on)
  position 35 (30+5) is dedicated for function F1 of controlled locomotive (switch closed = function active)
  position 36 (30+6) is dedicated for function F2 of controlled locomotive (switch closed = function active)
  
  This version:
  Each switch represent one turnout. 1=turnout 1, 2 = turnout 2, 3=turnout 3, ...
  Switch position represent turnout direction. Closed switch = straight, open switch = diverge
  In config area is defined, how many times state is transmitted to DCC.
  
  Table with turnout map:
  ┌───┬───┬───┬───┬───┬───┬───┐
  │   │  1│  2│  3│  4│  5│  6│
  ├───┼═══╪═══╪═══╪═══╪═══╪═══╡
  │  0║ 1 │ 2 │ 3 │ 4 │ 5 │ 6 │
  ├───╫───┼───┼───┼───┼───┼───┤
  │  6║ 7 │ 8 │ 9 │ 10│ 11│ 12│
  ├───╫───┼───┼───┼───┼───┼───┤
  │ 12║ 13│ 14│ 15│ 16│ 17│ 18│
  ├───╫───┼───┼───┼───┼───┼───┤
  │ 18║ 19│ 20│ 21│ 22│ 23│ 24│
  ├───╫───┼───┼───┼───┼───┼───┤
  │ 24║ 25│ 26│ 27│ 28│ 29│ 30│
  ├───╫───┼───┼───┼───┼───┼───┤
  │ 30║ 31│ 32│DIR│ F0│ F1│ F2│
  └───╨───┴───┴───┴───┴───┴───┘
  
  
*/

#include <Arduino.h>
#ifdef  TIM_MODULE_ENABLED
#include <HardwareTimer.h>                                                    // Include HardwareTimer for compatibility
HardwareTimer myTimer(TIM1);                                                  // define object, to present we occupy Timer 2
#else
 error, not defined yet
 //C:\Users\*\AppData\Local\Arduino15\packages\WCH\hardware\ch32v\*\variants\CH32V00x\CH32V003F4\variant_CH32V003F4.h
#endif

// Config section
// for this version we have 2 parameters to configure. Address of locomotive that is controlled and accessory offset.
// Recommended default address for locomotive is 3, as it is decoder default.
// Accessory offset is counted in "Roco" addressing. For "NMRA" / "Lenz" one, you must add +4; maximum offset is 223
// Number of transmit define, how many times change is transmitted to DCC.

#define FixedLocoAddr 3
#define AccessotyOffset 0
#define NumberOfTransmit 5


/*
Pin Definition:
PA1 - DCC out / XpressNet Rx/Tx
PA2 - potentiometer (analog input A0)

PC0 - OUT6
PC1 - OUT2
PC2 - IN1
PC3 - IN2
PC4 - IN3
PC5 - IN4
PC6 - IN5
PC7 - IN6

PD0 - OUT1
PD1 - SWDIO
PD2 - OUT3
PD3 - OUT4
PD4 - OUT5
PD5 - UART Tx
PD6 - UART Rx
PD0 - Reset

*/
#define RXTX_PIN PA1
#define DCC_PIN PA1
#define POT_IN_PIN PA2

typedef struct    // we are on 32 bit processor, it is effective to have one 32 bit data for packet
{
    union
    {
        uint32_t Packet;
        uint8_t  DCCbytes[4];
    };
} DATA32;

DATA32 DCCcurrent;    // data used in interrupt
uint8_t DCCcurrentPacketLength; // length of packet in interrupt
DATA32 DCCSend;       // data used in main
uint8_t DCCsendLength; // length of data to be send
uint8_t DCCcurrentPtr; // pointer to actual byte
uint8_t DCCPulsePol;  // only last bit represent pulse polarity, but declared as number to allow assign to port
uint8_t DCCIntState = 0;  // interrupt state machine
bool DCCbitZero;      // indicate, that bit have value zero
bool DCCbitZero2;    // same indicate for 2nd half
uint8_t DCCcurrentCount; // counter used in interrupt

uint8_t KeyCount[36]; // counter for debounce of each key
bool KeyStat[36];     // actual key status (true = pressed)
uint8_t TurnoutStat[32];  // This array represent each turnout status (0=silent, >1 means to be transmitter to DCC)

uint8_t DCCPacketState = 0;   // state machine for packet organizer
uint8_t DCCPacketCount = 0;   // loop for count of keys in keyboard array


// Initialize input / output pins
void InitPins()
{
    pinMode(PA1, OUTPUT);   // DCC out

    pinMode(PD0, OUTPUT);   // OUT1
    pinMode(PC1, OUTPUT);   // OUT2
    pinMode(PD2, OUTPUT);   // OUT3
    pinMode(PD3, OUTPUT);   // OUT4
    pinMode(PD4, OUTPUT);   // OUT5
    pinMode(PC0, OUTPUT);   // OUT6
    GPIOA->OUTDR = 0;       // set all outputs to zero
    GPIOC->OUTDR = 0;
    GPIOD->OUTDR = 1;       // first keyboard row

    pinMode(PC2, INPUT);    // IN1
    pinMode(PC3, INPUT);    // IN2
    pinMode(PC4, INPUT);    // IN3
    pinMode(PC5, INPUT);    // IN4
    pinMode(PC6, INPUT);    // IN5
    pinMode(PC7, INPUT);    // IN6

}

// Timer1 period: 58 us means one tick for bit value 1, two ticks for bit value 0
void TIM1_Init( void )
{
    //myTimer.setup(TIM1);
    myTimer.setOverflow(58, MICROSEC_FORMAT); // 58 microsecond reset rate used for DCC signal

    /*TIM_TimeBaseInitTypeDef timerConfig;
    timerConfig.TIM_Prescaler = 24 - 1;
    timerConfig.TIM_CounterMode = TIM_CounterMode_Up;
    timerConfig.TIM_Period = 58 - 1;
    timerConfig.TIM_ClockDivision = TIM_CKD_DIV1;
    timerConfig.TIM_RepetitionCounter = 0;

    TIM_TimeBaseInit(TIM1, &timerConfig);
*/
    myTimer.attachInterrupt(DCCinterrupt);     //Interrupt 
    myTimer.resume();

}

// Timer period: 0,5 ms
#define TIMER_PERIOD_US 500

void InitTimer2()
{
    // Enable TIM2 clock
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    // TIM2 time base
    TIM_TimeBaseInitTypeDef timerConfig;

    // Expected frequency TIM2 = 48 MHz
    // Prescaler: 48 MHz / 48 = 1 MHz
    // Period: 500 counts = 0,5 ms

    timerConfig.TIM_Prescaler = 48 - 1;
    timerConfig.TIM_CounterMode = TIM_CounterMode_Up;
    timerConfig.TIM_Period = 500 - 1;
    timerConfig.TIM_ClockDivision = TIM_CKD_DIV1;
    timerConfig.TIM_RepetitionCounter = 0;

    TIM_TimeBaseInit(TIM2, &timerConfig);

    // Reset counter and overflow flag
    TIM_SetCounter(TIM2, 0);
    TIM_ClearFlag(TIM2, TIM_FLAG_Update);

    // Start TIM2
    TIM_Cmd(TIM2, ENABLE);
}

void InitADCContinuous()
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    ADC_InitTypeDef ADC_InitStructure = {0};

    // Clock pro GPIOA a ADC
    RCC_APB2PeriphClockCmd(
        RCC_APB2Periph_GPIOA |
        RCC_APB2Periph_ADC1,
        ENABLE
    );

    // ADC clock = PCLK2 / 4
    // With PCLK2 = 48 MHz have 12 MHz
    RCC_ADCCLKConfig(RCC_PCLK2_Div4);

    // set PA2 as analog input
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // ADC config
    ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
    ADC_InitStructure.ADC_ScanConvMode = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;
    ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
    ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel = 1;

    ADC_Init(ADC1, &ADC_InitStructure);

/*    // PA2 = ADC channel 1
    // 15 ADC cycles = 1.25 us with 12 MHz -> for 7 bit resolution it is more than OK
    ADC_RegularChannelConfig(
        ADC1,
        ADC_Channel_1,
        1,          // ADC_REGULAR_RANK_1
        ADC_SampleTime_15Cycles
    );
*/
    // PA2 = ADC channel 1
    // 15 ADC cycles = 1.25 us with 12 MHz -> for 7 bit resolution it is more than OK
    ADC_InjectedSequencerLengthConfig(ADC1, 1);
    ADC_InjectedChannelConfig(ADC1, ADC_Channel_1, 1, ADC_SampleTime_15Cycles);
    ADC_ExternalTrigInjectedConvCmd(ADC1, DISABLE);

    // Start ADC
    ADC_Cmd(ADC1, ENABLE);

    // Calibration
    ADC_ResetCalibration(ADC1);
    while (ADC_GetResetCalibrationStatus(ADC1));

    ADC_StartCalibration(ADC1);
    while (ADC_GetCalibrationStatus(ADC1));

    // Enable continuous conversion
    ADC_SoftwareStartConvCmd(ADC1, ENABLE);
}

void setup()
{
    //digitalWrite(OUTPUT_PIN, LOW);

    InitPins();     // Setup pins for keyboard matrix
    InitADCContinuous();    // setup PA2 as analog input in continuous read mode
    InitTimer2();   // Enable timer 2 for keyboard matrix read
    TIM1_Init();    // Enable Timer 1 for DCC
    Serial.begin(115200);
}

uint8_t NewPortC = 0; // no data for port C
uint8_t NewPortD = 1; // 1st bit for port D
uint8_t OutCnt = 0;   // start counting

void DoKeyboard()
{
  uint16_t KeyLine = GPIOC->INDR;        // Read button status for actual line
  GPIOC->OUTDR = NewPortC;      // change line to new one
  GPIOD->OUTDR = NewPortD;      // ... on both ports
  
  uint16_t SwAddress = OutCnt * 6;   // Prepare address counter for switches
  uint16_t SwMask = 4;               // bit mask for PC2 -> 2^2
  
  for (int i = 0; i < 6; i++) {
    if (KeyLine & SwMask) {
      // released
      if (KeyCount[SwAddress]) {
        KeyCount[SwAddress]--;
        if ((KeyCount[SwAddress] == 6) && (KeyStat[SwAddress])) {   // 3x3 = 9 -> at minimum 20 ms released 
          Release(SwAddress);
          //Release(NewPortD);
          //Release(OutCnt);
          KeyStat[SwAddress] = false;
        }
      }
    } else {
      // pressed
      if (KeyCount[SwAddress] < 50) {
        KeyCount[SwAddress]++;
        if ((KeyCount[SwAddress] == 10) && (!KeyStat[SwAddress])) {   // 10x3 = 30 -> 30 ms pressed 
          Press(SwAddress);
          KeyStat[SwAddress] = true;
        }
      }
    }
    SwAddress++;            // next switch
    SwMask = SwMask << 1;   // next address
  }
  NewPortD = (NewPortD << 1) | 0x01; // new mask for output port
  NewPortC = NewPortD & 2;  // bit 1 is on PC1 
  if (NewPortD & 0x20) { NewPortC |= 1; } // bit 6 is on PC0
  OutCnt++;                 // new line
  if (OutCnt == 5) { NewPortD = 0xFE; }   // roll over
  if (OutCnt == 6) { OutCnt = 0; }   // roll over
  //Serial.println(TIM_GetCounter(TIM1));
  //Serial.println(ADC_Read7());
  //Serial.print(OutCnt,HEX);
  //Serial.print(' ');
  //Serial.println(NewPortD,HEX);  
}

void Press(uint16_t Address) {
  Serial.print("press: ");
  Serial.println(Address);
  if (Address<32) {
    TurnoutStat[Address] = NumberOfTransmit;  // repeat new state few times
  }  
}

void Release(uint16_t Address) {
  Serial.print("release: ");
  Serial.println(Address);
  if (Address<32) {
    TurnoutStat[Address] = NumberOfTransmit;  // repeat new state few times
  }  
}

void DCCinterrupt(void)     // interrupt routine used for DCC packet creation
{
  GPIOA->OUTDR = DCCPulsePol;   // pulse polarity can be used directly as DCC output is on bit 1
  if (DCCbitZero) {
    DCCbitZero = false;         // for bits with value 0 just skip one change
  } else {
    if (DCCPulsePol & 0x02) {
      // first half - calculate
      switch (DCCIntState) {
        case 0:
          // DCCUpdateCustomPacket
          if (DCCsendLength) {
            DCCcurrentPacketLength = DCCsendLength & 7; // should be 3 or 4 only
            DCCcurrent.Packet = DCCSend.Packet;
            DCCsendLength = 0;
          } else {
            // create NOP (FF 00 FF)
            DCCcurrentPacketLength = 3;
            DCCcurrent.DCCbytes[0] = 0xFF;
            DCCcurrent.DCCbytes[1] = 0x00;
            DCCcurrent.DCCbytes[2] = 0xFF;
          }
          DCCIntState++;
          DCCcurrentCount = 20;       // 20 bytes preamble
          DCCcurrentPtr = 0;          // pointer to first byte
          break;
        case 1:
          // DCCPreambleStep
          if (--DCCcurrentCount == 0) {DCCIntState++;} // just count preamble bits
          break;
        case 2:
          // DCCByteInitStep
          DCCcurrentCount = 8;    // 8 bits per byte
          DCCIntState++;          // next state
          DCCbitZero = true;      // this bit is zero
          DCCbitZero2 = true;    // both half
          break;
        case 3:
          // DCCByteBitStep
          if (0 == (DCCcurrent.DCCbytes[DCCcurrentPtr] & 0x80)) { // check next bit value
            DCCbitZero = true;      // this bit is zero
            DCCbitZero2 = true;    // both half
          }
          DCCcurrent.DCCbytes[DCCcurrentPtr] = DCCcurrent.DCCbytes[DCCcurrentPtr] << 1;
          DCCcurrentCount--;
          if (DCCcurrentCount == 0) {
            //DCCcurrentCount = 8;    // 8 bits per byte
            DCCcurrentPtr++;
            //DCCcurrentPacketLength--;
            if (DCCcurrentPtr < DCCcurrentPacketLength) {
              DCCIntState--;  // some bytes remain
            } else {
              DCCIntState = 0;  // all done
            }
          }
          break;
        /*case 4:
          // DCCEndPacket
          DCCIntState = 0;      // reset state, this one will transmit "1" at the end of packet
          break;*/
      }
    } else {
      // second half - re-cycle
      DCCbitZero = DCCbitZero2;  // Value for 2nd half
      DCCbitZero2 = false;       // Remove the flag
    }
    DCCPulsePol ^= 0xFF;
  }
}

// Read last value from ADC (7 bits)
static inline uint8_t ADC_Read7()
{
    return (uint8_t)(ADC1->RDATAR >> 3);    // in reality receive 10 bit value, but we do not need...
}

void SendNOP()
{
    DCCSend.DCCbytes[0] = 0xFF;   // NOP packet is FF 00 FF
    DCCSend.DCCbytes[1] = 0x00;
    DCCSend.DCCbytes[2] = 0xFF;
    DCCsendLength = 3;
}

void AddNewPacket()
{
  //Serial.println(DCCPacketState);
  // 0 - speed, 1 - nop, 2 - dirf, 3 - nop, 4 - turnouts + nop
        switch (DCCPacketState) {
        case 0:
          DCCSend.DCCbytes[0] = FixedLocoAddr;  // loco address
          DCCSend.DCCbytes[1] = 0x3F;           // 128 speed steps control
          DCCSend.DCCbytes[2] = ADC_Read7();    // read speed
          if (DCCSend.DCCbytes[2] == 1) {DCCSend.DCCbytes[2] = 0;}  // eliminate emergency stop
          if (KeyStat[32]) {DCCSend.DCCbytes[2] |= 0x80;} // add direction
          DCCSend.DCCbytes[3] = DCCSend.DCCbytes[0] ^ DCCSend.DCCbytes[1] ^ DCCSend.DCCbytes[2];
          DCCsendLength = 4;
          DCCPacketState++;
          break;
        case 1:
          SendNOP();
          DCCPacketState++;
          break;
        case 2:
          DCCSend.DCCbytes[0] = FixedLocoAddr;  // loco address
          DCCSend.DCCbytes[1] = 0x80;           // Function group one 100L4321
          if (KeyStat[33]) {DCCSend.DCCbytes[1] |= 0x10;} // add lights
          if (KeyStat[34]) {DCCSend.DCCbytes[1] |= 0x01;} // add F1
          if (KeyStat[35]) {DCCSend.DCCbytes[1] |= 0x02;} // add F2
          DCCSend.DCCbytes[2] = DCCSend.DCCbytes[0] ^ DCCSend.DCCbytes[1];
          DCCsendLength = 3;
          DCCPacketState++;
          break;
        case 3:
          SendNOP();
          DCCPacketState++;
          break;
        case 4:
          while ((DCCPacketCount < 32) && (!TurnoutStat[DCCPacketCount])) {   // check we have some changes in queue
            DCCPacketCount++;           // try to find pressed button
          } 
          if (DCCPacketCount < 32) {    // any pressed key available?
            // 10AAAAAA 1aaaDAAR EEEEEEEE  - accessory decoder packet (a = inverted A)
            //   765432  A98 10            - bit levels (A = 10)
            // we have levels only 0 to 3 + one bit for output pair
            uint16_t OutputNo = AccessotyOffset + DCCPacketCount;
            DCCSend.DCCbytes[0] = 0x80 | (OutputNo >> 2);   // 100000AA - up to 10AAAAAA
            (KeyStat[DCCPacketCount]) ? DCCSend.DCCbytes[1] = 0xF9 | ((OutputNo << 1) & 6) : DCCSend.DCCbytes[1] = 0xF8 | ((OutputNo << 1) & 6);   // 11111AAR
            DCCSend.DCCbytes[2] = DCCSend.DCCbytes[0] ^ DCCSend.DCCbytes[1];
            DCCsendLength = 3;
            TurnoutStat[DCCPacketCount]--;
            DCCPacketCount++;
          } else {
            SendNOP();
            DCCPacketCount = 0;         // reset counter
            //DCCPacketState++;           // next state
            DCCPacketState=0;
            break;
          }
        }
}

void loop()
{
    // Time for next step on keyboard ?
    if (TIM_GetFlagStatus(TIM2, TIM_FLAG_Update) == SET)    // time for new keyboard scan
    {
        // Remove timer flag
        TIM_ClearFlag(TIM2, TIM_FLAG_Update);
        // Process keyboard
        DoKeyboard();
    }
    if (!DCCsendLength)     // packet buffer is empty
    {
      // time to add new packet to queue
      AddNewPacket();
    }
}
