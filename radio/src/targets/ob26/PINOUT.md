# FK743M2-IIT6 core board pinout

The core board plugs into two 2x28 headers, **P2** and **P3**. Hold the board with the USB-C end at the top. Each row has two pins.

**Pin numbers:** row *n* has pins `2n-1` (left column) and `2n` (right column). Example: P3 row 23 is pins 45 (PA4) and 46 (PA6). The numbers in `README.md` ("P3-45") use this scheme.

```
                 [ USB ]
     P2                          P3
 row  left   right          left        right
  1   GND    GND            GND         GND
  2   GND    GND            3.3V        3.3V
  3   5V     5V             PA14/SWCLK  PA10
  4   RST    BOOT0          PA13/SWDIO  PA9
  5   PA12   PA11           PD12        PB6
  6   PI0    PI1            PE2         PD13
  7   PH14   PH15           PD11        PB2
  8   PC6    PH13           PF6         PF7
  9   PG6    PC7            PF8         PF9
 10   PC8    PG7            PC0         PC1
 11   PA8    PC9            PC2         PC3
 12   PD2    PC12           PB13        PB15
 13   PG12   PD6            PB14        PB12
 14   PI2    PG14           PH12        PH8
 15   PC10   PI3            PH11        PH10
 16   PC11   PA15           PH9         PH7
 17   PD4    PD3            PB11        PH6
 18   PD7    PD5            PI4         PB10
 19   PG10   PG9            PI5         PI6
 20   PB3    PG11           PI7         PB1
 21   PB5    PB4            PB0         PC5
 22   PB8    PB7            PA7         PC4
 23   PC13   PB9            PA4         PA6
 24   PE6    PE5            PA3         PA5
 25   PE4    PE3            PA1         PA2
 26   PF10   PG13           PI8         PA0
 27   PI9    PI10           PI11        PG3
 28   VBT    PH4            VREF        GND
```

## Where to measure

| What | Pin | Row, column |
|------|-----|-------------|
| Battery sense, PA4 (expect battery voltage x 0.6875, e.g. 3.8 V reads about 2.6 V) | **P3 pin 45** | row 23, left |
| Nearest ground | P3 pin 56 (bottom right), or P3/P2 pins 1 and 2 (USB end) | |
| 3.3 V | P3 pins 3 and 4 | row 2 |
| 5 V (boost output) | P2 pins 5 and 6 | row 3 |
| I2C1 SCL / SDA (RTC) | PB8 = P2 pin 43, PB9 = P2 pin 46 | row 22 left, row 23 right |

P2 pin 45 (PC13) is the TELE button. Do not confuse it with P3 pin 45 (PA4).
