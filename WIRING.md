# E-ink Bitcoin Ticker – Where to Plug Everything

This project uses the **Inland 2.13" E-Ink LCD Display** from Micro Center (250×122, same as **Waveshare 2.13" e-Paper V3**). Below is how to connect it to a **generic ESP32 dev board** (e.g. ESP32-WROOM-32 DevKit).

## Display pinout (8-pin cable)

| E-Paper label | Function   | Connect to ESP32   |
|---------------|------------|---------------------|
| **VCC**       | 3.3 V      | **3V3**             |
| **GND**       | Ground     | **GND**             |
| **DIN**       | SPI data in (MOSI) | **GPIO 23** |
| **CLK**       | SPI clock  | **GPIO 18**         |
| **CS**        | Chip select | **GPIO 5**          |
| **DC**        | Data/command | **GPIO 2**        |
| **RST**       | Reset      | **GPIO 4**          |
| **BUSY**      | Busy output | **GPIO 15**        |

## Summary

- **Power:** VCC → 3.3 V, GND → GND (use 3.3 V only, not 5 V on the logic pins).
- **SPI:** DIN → GPIO 23 (MOSI), CLK → GPIO 18 (SCK). These are the default HSPI pins on ESP32.
- **Control:** CS → GPIO 5, DC → GPIO 2, RST → GPIO 4, BUSY → GPIO 15.

## If you use the Waveshare E-Paper ESP32 Driver Board

That board has the display and ESP32 on one PCB. Pins are fixed:

- DIN → P14 (GPIO 14)  
- SCLK → P13 (GPIO 13)  
- CS → P15 (GPIO 15)  
- DC → P27 (GPIO 27)  
- RST → P26 (GPIO 26)  
- BUSY → P25 (GPIO 25)  

To use this board with the current firmware, change the pin defines at the top of `main/epd_2in13_v3.c` to match the table above (e.g. set `EPD_RST_PIN = 26`, `EPD_DC_PIN = 27`, etc., and set `EPD_SPI_CLK_PIN` / `EPD_SPI_MOSI_PIN` to 13 and 14).

## After wiring

1. Build and flash: `idf.py build flash monitor`.
2. The display will connect to WiFi, fetch the live Bitcoin price from CoinPaprika every 5 seconds, and show **BTC $XXXXX.XX** on the e-ink.
