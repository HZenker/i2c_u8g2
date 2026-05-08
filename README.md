### ESP-IDF version 5.5.3 
### generic program repository 
### demonstration of u8g2 library for single color OLED 
### additional : using C and C++ and RTTI elements for future code expansion ; using namespace std
### this is a boilerplate project
### The program is debuggable

| Supported Targets | ESP32 | ESP32-C2 | ESP32-C3 | ESP32-C5 | ESP32-C6 | ESP32-C61 | ESP32-H2 | ESP32-P4 | ESP32-S2 | ESP32-S3 |
| ----testeted with | --X-- | -------- | -------- | -------- | -------- | --------- | -------- | -------- | -------- | -------- |

tested wit ESP32 WROOM-32 dual core

# _LEDC NAME: 'i2c_u8g2' _

## Overview

This example demonstrates basic usage of u8g2 OLED display (SH1106) drivers over I2C works
The example works in C and C++
Under the folder components zwo u8g2 and u8g2-hal-esp-idf folders necessary for the functionality of monocrom oleds
See more about monochrome displays https://github.com/mkfrey/u8g2-hal-esp-idf and 
https://github.com/olikraus/u8g2/blob/master/cppsrc/MUIU8g2.h as well. 
The u8g2 is the ultimate wapon for all kinds I2C and SPI mono chrome displays, the additional feature becomes support for DIOs.
Installation: Be sure to follow the installation steps described step by step—that way, nothing can go wrong.
1. Create a directory called components in your main project directory.
2. Change into the components directory.
3. Run git clone https://github.com/mkfrey/u8g2-hal-esp-idf.git to bring in the latest copy of this library.
4. Run git clone https://github.com/olikraus/u8g2.git to bring in a the latest copy of u8g2 library.



The size is 128 x 64

## How to use example

The oled_main.cpp has the main task it is self explained.
To build such a project see all the CMakeList.txt and foolow this simple steps to use the u8g2 and the ...-hal:
Create a directory called 'components' in your main project directory.
Change into the components directory.
Run git clone https://github.com/mkfrey/u8g2-hal-esp-idf.git to bring in the latest copy of this library.
Run git clone https://github.com/olikraus/u8g2.git to bring in a the latest copy of u8g2 library.
Go into the main folder and open up CMakeList.txt to see the important command to 
idf_component_register(SRCS "oled_main.cpp"
                       INCLUDE_DIRS "." "include"
                       REQUIRES  
                       u8g2 
                       u8g2-hal-esp-idf 
                       driver            # for i2c legacy standard
                       esp_driver_ledc   # for PWM/LED & Servo
                       esp_driver_gpio   # for DIOs
                       )
register sources and the necessarry libraries - extensions. 
You should familiar with the installing of extensions like esp_driver-gpio.
Important under .vscode the three .json files.

### Hardware Required

To run this example, you should have an Espressif development board based on a chip listed in supported targets as well as a SSD1306 (I2C) display. 

#### Pin Assignment

**Note:** The following pin assignments are used by default (WROOM-32), you can change these in the `menuconfig` . 
And in the source code where the pin definition is, in this case:
// SDA - GPIO21
#define PIN_SDA GPIO_NUM_21
// SCL - GPIO22
#define PIN_SCL GPIO_NUM_22

|                  | SDA                  | SCL                 |
| ---------------- | -------------------- | ------------------- |
| ESP I2C Master   | I2C_MASTER_SDA       | I2C_MASTER_SCL      |
| SSD1306 display  | PIN_SDA GPIO_NUM_21  | PIN_SCL GPIO_NUM_22 |

For the actual default value of `I2C_MASTER_SDA` and `I2C_MASTER_SCL` see `Example Configuration` in `menuconfig`.

* A development board with any Espressif SoC (e.g., ESP32-DevKitC, ESP-WROVER-KIT, etc.) in this example WROOM-32
* A espressif JTAG debugger via openOCD
* the oled display 128x64 with 4 pins: GND VCC SCL SDA
* option1: a level shifter 3 <-> 5 VDC
* option2: power source for 5VDC, wires

After the U8G2 functions were tested in C, the program was ported to C++. In preparation for the next development step toward a heat recovery control system, functions for menu control and display of the adjustment angle were implemented. 
The layout class, derived from the struct MenuRange, is allocated in the main function as a shared_ptr along with other such classes, and its functions are made callable.

Initialization: display_init(), allocatorDiplayBuff(...)
To prevent the entire screen from being redrawn when only certain areas need to be moved or overwritten, the private class functions:
`readBackground(...)`, `writeBackground_back(...)`, are used, for example in the `showFlapAngle(...)` method
Menu control: `menu_entries(...)`, `menuItemSelect(...)`
Flap control:  `drawKartesian(...)`, `drawEllipticCurve(...)`, `showFlapAngle(...)` etc.
See also the pre implementation of `Bit-Packing` methods: get_pixel_raw(); captureAreaPacked(); pasteAreaPacked()- with a higher packing density than readBackground() and writeBackground_back()

Menu control and throttle control are designed to be operated by a rotary encoder.

