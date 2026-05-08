/* u8g2- Example
-i2c_u8g2-
Monocrom OLED 128x64pix (SH1106) example for I2C display that shows how to initialize the 8ug2 library
drawing methods to draw lines, bitmaps and text on the display. 
It also shows how to use the button widget and how to use the built in fonts. 
It also shows how to use the use icons like a hourglass.
It also shows how to use C++ to make scrollable lists to select one of these items. 
It demonstrates how to use interactivity with the display.   

*/
#include <stdio.h>
#include <driver/gpio.h>
#include <driver/i2c_master.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <stdio.h>
#include <string.h>
#include "sdkconfig.h"
#include "driver/gpio.h"
extern "C" {
    #include <u8g2.h>
    #include "u8g2_esp32_hal.h"
}

#include "layouts.hpp"
#include "icons.hpp"

/*C++ standard libraries*/
#include <string>
#include <vector>
#include <iostream>
#include <sstream>          // important for stringstream
#include <iomanip>          // important for setprecision and fixed
#include <cmath>
using namespace std;

// SDA - GPIO21
#define PIN_SDA GPIO_NUM_21
// SCL - GPIO22
#define PIN_SCL GPIO_NUM_22

static const char* TAG = "sh1106";

const unsigned char ytb [] = {
  	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf8, 0xff, 0xff, 0x1f, 0x00, 0x00, 0xfe, 
	0xff, 0xff, 0x7f, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 
	0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0x80, 0xff, 0xff, 0xff, 0xff, 0x01, 0x80, 0xff, 0xff, 0xff, 
	0xff, 0x01, 0x80, 0xff, 0xff, 0xff, 0xff, 0x01, 0x80, 0xff, 0x8f, 0xff, 0xff, 0x01, 0x80, 0xff, 
	0x0f, 0xfe, 0xff, 0x01, 0x80, 0xff, 0x0f, 0xf8, 0xff, 0x01, 0x80, 0xff, 0x0f, 0xe0, 0xff, 0x01, 
	0x80, 0xff, 0x0f, 0xe0, 0xff, 0x01, 0x80, 0xff, 0x0f, 0xf8, 0xff, 0x01, 0x80, 0xff, 0x0f, 0xfe, 
	0xff, 0x01, 0x80, 0xff, 0x8f, 0xff, 0xff, 0x01, 0x80, 0xff, 0xff, 0xff, 0xff, 0x01, 0x80, 0xff, 
	0xff, 0xff, 0xff, 0x01, 0x00, 0xff, 0xff, 0xff, 0xff, 0x01, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 
	0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0xfe, 0xff, 0xff, 
	0x7f, 0x00, 0x00, 0xf0, 0xff, 0xff, 0x1f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

// Struktur für einen Punkt
typedef struct {
    float x;
    float y;
} Point;

// function to calculate a point on the ellipse
Point get_ellipse_point(float x0, float y0, float a, float b, float angle_rad) {
    Point p;
    p.x = std::round(x0 + a * std::cos(angle_rad));
    p.y = std::round(y0 + b * std::sin(angle_rad));
    return p;
}

void drawEllipticCurve(u8g2_t *u8g2, float Mx, float My, float a, float b,float angStart,float angEnd) 
{
    int32_t angStartInt = angStart;
    int32_t angEndInt   = angEnd;
    Point newPoint;
    Point oldPoint{0,0};
    if(angStartInt > angEndInt) {
        
        for(int32_t ci = angStartInt; ci >= angEndInt; ci -= 10) {
            newPoint = get_ellipse_point(Mx, My, a, b, ci* M_PI / 180.0); 
            if(ci == angStartInt) {
                u8g2_DrawLine(u8g2, Mx, My, newPoint.x, newPoint.y);
            }
            
            if(oldPoint.x != 0 && oldPoint.y != 0) {
                //u8g2_DrawLine(u8g2, oldPoint.x, oldPoint.y, newPoint.x, newPoint.y);
                u8g2_DrawPixel(u8g2, newPoint.x, newPoint.y);
                //cout << ci <<" Drawing Pixel: " << "(" << newPoint.x << ", " << newPoint.y << ")" << endl;
            }
            oldPoint = newPoint;
            u8g2_SendBuffer(u8g2);
        }
        u8g2_DrawLine(u8g2, Mx, My, newPoint.x, newPoint.y);        // last line to the end point
        
    } else {
        ;
    }
}

void drawKartesian(u8g2_t *u8g2, int xMax, int yMax)  
{
    u8g2_uint_t dWi = u8g2_GetDisplayWidth(u8g2);
    //uint16_t sizeBuff = u8g2_GetBufferSize(u8g2);
    u8g2_ClearBuffer(u8g2);
    u8g2_uint_t x1 = 40;
    u8g2_uint_t y1 = yMax / 2;
    u8g2_uint_t x2 = dWi-2; //xMax-1;
    u8g2_uint_t y2 = yMax / 2;
    u8g2_DrawLine(u8g2, x1, y1, x2, y2);
    //u8g2_SetFont(u8g2, u8g2_font_timR08_tr);
    //u8g2_SetFont(u8g2, u8g2_font_helvR08_tr);
    //u8g2_SetFont(u8g2, u8g2_font_timR08_tr);
    u8g2_SetFont(u8g2, u8g2_font_6x13_tr);
    u8g2_DrawStr(u8g2,x2-4, y2-2 ,"X");
    u8g2_SendBuffer(u8g2);
    x1 = xMax / 2;
    y1 = 1;
    x2 = xMax / 2;
    y2 = yMax - 1;
    u8g2_DrawLine(u8g2, x1, y1, x2, y2);
    u8g2_DrawStr(u8g2, x1, y1+7,"Y");
    
    x1 = xMax / 2;
    y1 = yMax / 2;
    u8g2_DrawStr(u8g2, x1-8, y1-3,"M");
    x1 = 4;
    y1 = 9;
    //u8g2_SetFontMode(u8g2, 0);
    //u8g2_SetDrawColor(u8g2, 1);
    //u8g2_SetFont(u8g2, u8g2_font_lubB08_te);
    //u8g2_SetFont(u8g2, u8g2_font_helvR08_tr);
    //u8g2_SetFont(u8g2, u8g2_font_timR08_tr);
    u8g2_SetFont(u8g2,u8g2_font_helvR08_tr);
    u8g2_DrawStr(u8g2, x1, y1,"Air flap angle");
    u8g2_SendBuffer(u8g2);
}

// Funktion zum Ausgeben des gespeicherten Arrays an neuer Position
void pasteArea(u8g2_t *u8g2, uint8_t *storage, u8g2_uint_t new_x, u8g2_uint_t new_y, u8g2_uint_t w, u8g2_uint_t h) {
    uint16_t index = 0;
    for (u8g2_uint_t j = 0; j < h; j++) {
        for (u8g2_uint_t i = 0; i < w; i++) {
            // Setzt die Farbe basierend auf dem Speicher
            u8g2_SetDrawColor(u8g2, storage[index++]);
            u8g2_DrawPixel(u8g2, new_x + i, new_y + j);
        }
    }
}

// Hilfsfunktion zum Lesen eines Pixels aus dem Buffer
uint8_t get_pixel_from_buffer(u8g2_t *u8g2, u8g2_uint_t x, u8g2_uint_t y) {
    // 1. Pointer auf den Buffer holen
    uint8_t *buffer = u8g2_GetBufferPtr(u8g2);
    
    // 2. Dimensionen des Displays (meist 128x64)
    // U8G2 teilt das Display in "Tiles" (8 Pixel hoch)
    // Jedes Byte im Buffer repräsentiert 8 vertikale Pixel
    
    uint16_t width = u8g2_GetDisplayWidth(u8g2);
    
    // Berechnung der Position im Buffer
    // y / 8 gibt die vertikale Tile-Reihe an
    // x ist die horizontale Position
    // (y & 7) gibt das Bit innerhalb des Bytes an (0-7)
    uint16_t byte_pos = (y / 8) * width + x;
    uint8_t bit_pos = y & 7;

    // Bit extrahieren
    return (buffer[byte_pos] >> bit_pos) & 1;
}

void moveArea(u8g2_t *u8g2, u8g2_uint_t src_x, u8g2_uint_t src_y, u8g2_uint_t dest_x, u8g2_uint_t dest_y) 
{
    const uint8_t size = 15;
    uint8_t tempBuffer[225]; // Speicher für 15x15 Pixel (1 Byte pro Pixel)

    // 1 Copy Area: Read pixels from the source area the fiel is 15 by 15 pixels, these are 225 pixels = 255 bytes
    for (uint8_t y = 0; y < size; y++) {
        for (uint8_t x = 0; x < size; x++) {
            tempBuffer[y * size + x] = get_pixel_from_buffer(u8g2, src_x + x, src_y + y);
        }
    }
    cout << "Copied Area: " << endl;
    
    // 2. Insert: Draw pixels at the new position
    for (uint8_t y = 0; y < size; y++) {
        for (uint8_t x = 0; x < size; x++) {
            u8g2_SetDrawColor(u8g2, tempBuffer[y * size + x]);
            u8g2_DrawPixel(u8g2, dest_x + x, dest_y + y);
        }
    }
}

uint16_t readBackground(u8g2_t *u8g2, uint8_t* buff, u8g2_uint_t src_x, u8g2_uint_t src_y,uint8_t size)
{
    //const uint8_t size = 15;
    //uint8_t tempBuffer[225]; // Speicher für 15x15 Pixel (1 Byte pro Pixel)

    // 1 Copy Area: Read pixels from the source area the field is 15 by 15 pixels, these are 225 pixels = 255 bytes
    for (uint8_t y = 0; y < size; y++) {
        for (uint8_t x = 0; x < size; x++) {
            buff[y * size + x] = get_pixel_from_buffer(u8g2, src_x + x, src_y + y);
        }
    }
    return std::pow(size, 2);
}

uint16_t writeBackground_back(u8g2_t *u8g2, uint8_t* buff, u8g2_uint_t dest_x, u8g2_uint_t dest_y,uint8_t size)
{
    //const uint8_t size = 15;
    // 1 Insert Area: Draw pixels at the new position
    //uint8_t uCol{0};
    for (uint8_t y = 0; y < size; y++) {
        for (uint8_t x = 0; x < size; x++) {
            //uCol = buff[y * size + x];
            u8g2_SetDrawColor(u8g2, buff[y * size + x]);
            u8g2_DrawPixel(u8g2, dest_x + x, dest_y + y);
        }
    }
    return std::pow(size, 2);
}

void showFlapAngle(u8g2_t *u8g2, int angle, float Mx, float My, float a, float b,\
                    bool& boldBuffEx, uint8_t* buff, Point& oldPoint) 
{
    uint8_t backBuffer[225]; 
    uint16_t sizeBuffer{0};
    uint8_t sizeDim{10};                // size of the area to read and write, this is 10x10 pixels = 100 bytes.
    
    // this point is the display coordinate of the actual angle in x,y-position
    Point anglePoint = get_ellipse_point(Mx, My, a, b, angle* M_PI / 180.0);
    uint16_t aPointY = std::round((anglePoint.y+8)+.5);
    if(aPointY > 63) {                  // if the point is outside of the display, set it to the maximum y value
        aPointY = 63;
    } 
    Point pFrame;                       // frame start position to save the Background ( 4 pixels left)
    pFrame.x = anglePoint.x-1;
    pFrame.y = aPointY-9;
    //the save the backgrount area before overwritten by left arrow in a frame
    if(boldBuffEx) {
        sizeBuffer = writeBackground_back(u8g2,buff, oldPoint.x, oldPoint.y,sizeDim);
    }
    sizeBuffer = readBackground(u8g2, backBuffer, pFrame.x, pFrame.y,sizeDim);
    
    //sizeBuffer = writeBackground_back(u8g2,buff, 10, 46,sizeDim);
    u8g2_SetFontPosBaseline(u8g2);
    u8g2_SetDrawColor(u8g2, 1);  // 1   , 2 is for XOR mode, 0 is for clear, 1 is for set, 3 is for toggle
    std::string s = "Cc";
    uint16_t w = 10;
    uint16_t h = 10;
    u8g2_SetFont(u8g2 ,u8g2_font_unifont_t_symbols);
    u8g2_DrawGlyph(u8g2, anglePoint.x, aPointY, 0x21d0);        // left arrow
    u8g2_DrawFrame(u8g2, anglePoint.x-1, aPointY-9, w, h);
    //u8g2_DrawLine(u8g2, anglePoint.x-4, aPointY-9, anglePoint.x + 6, aPointY-9);
    //cout << "Angle: " << angle << " Point: (" << anglePoint.x-3 << ", " << anglePoint.x + 6 << ")" << " aPointY: " << aPointY-10 << " sz " << sizeBuffer << endl;
    /* //control point  
    u8g2_DrawGlyph(u8g2, 10, 30, 0x21d0);  
    u8g2_DrawFrame(u8g2, 9, 30-9, w, h);*/

    // draw background black before the text output is realized
    u8g2_SetFont(u8g2 ,u8g2_font_helvR08_tr);
    std::stringstream sAngle;
    u8g2_SetDrawColor(u8g2,0);          // pixels inside box black
    u8g2_DrawBox(u8g2, 1, 15, 25, 10);  // Draw a box behind the text
    u8g2_SetDrawColor(u8g2,1);          // draw the angle value normally, 
    //u8g2.drawButtonUTF8(62, 20, U8G2_BTN_BW2, 0,  2,  2, "Btn" );
    sAngle << std::setw(4) << angle ;   //            // std::setfill('0') <<
    u8g2_DrawStr(u8g2, 1, 25, sAngle.str().c_str());
    /*u8g2_SetFont(u8g2 ,u8g2_font_Terminal_te);
    sAngle.clear();
    sAngle.str("");
    sAngle << "degree";
    u8g2_DrawStr(u8g2, 1, 35, sAngle.str().c_str());*/

    u8g2_SendBuffer(u8g2);
    boldBuffEx = true;
    oldPoint = pFrame;
    memcpy(buff, backBuffer, sizeBuffer);
}

int16_t MenuSelect(u8g2_t *u8g2,int16_t ipos)
{ 
    uint16_t selection{0};
    uint16_t w = 60;
    uint16_t h = 12;
    std::vector<std::string> optionsVec{"Option 1","Option 2","Option 3","Manual flap","Air flap","temp Menu","Menu UP"};
    string sTitle{"Air mode cataloque"};
    u8g2_ClearBuffer(u8g2);
    u8g2_SetFont(u8g2 ,u8g2_font_helvR08_tr);
    int16_t count{0};
    for_each(optionsVec.begin(), optionsVec.end(), [&](const std::string& option){
        u8g2_DrawStr(u8g2, 30, 15 + (count++ * 14), option.c_str());
        //u8g2_DrawBox(u8g2, 29, 14 + ((count-1) * 13), 45, 11);  // Draw a box behind the text
        u8g2_DrawFrame(u8g2,29, 5+((count-1) * 14), w, h);
        if(ipos == count - 1) {
            u8g2_SetFont(u8g2 ,u8g2_font_unifont_t_symbols);
            u8g2_DrawGlyph(u8g2, 15, 15 + (count-1) * 14, 0x21d2);        // right arrow
            selection = count - 1;
            u8g2_SetFont(u8g2 ,u8g2_font_helvR08_tr);
        }
        
        cout << "count: " << count <<  "  option: " << option << endl;
        //++count;
    });
    //uint8_t uiRet =  u8g2_UserInterfaceSelectionList(u8g2, sTitle.c_str(), 1, options);
    u8g2_SendBuffer(u8g2);
    return selection;
}


extern "C" void app_main(void)
{
    std::shared_ptr <layouts> Display(new layouts(PIN_SDA,PIN_SCL,0x78));
    auto display = Display.get();
    u8g2_t u8g2 = display->display_init();
    std::vector<std::string> menuItms{"Option 1","Option 2","Option 3","Manual flap","Air flap","temp Menu","Menu UP"};
    display->in_menuEntries(menuItms);
    for(int c = (menuItms.size() - 1); c >= 0; c--) {
        display->menuItemSelect(c);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
    int c = 2;
    display->menuItemSelect(c);
    vTaskDelay(pdMS_TO_TICKS(2000));
    display->allocatorDiplayBuff(11);
    int mx = 140;   
    int my = 64;
    display->drawKartesian(mx,my);
    float fA(28.0);
    float fB(28.0);
    display->drawEllipticCurve(mx/2.0,my/2.0,fA, fB, 190.0, -45.0);
    u8g2_SendBuffer(&u8g2); 
    vTaskDelay(pdMS_TO_TICKS(500));
    float faStartInt = 180;
    float faEndInt   = -40;
    for(int32_t ang = faStartInt; ang >= faEndInt; ang -= 20) 
    {
        display->showFlapAngle(ang, mx/2.0, my/2.0, 28.0, 28.0);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
    cout << "Finished first loop" << endl;
    for(int32_t ang = faEndInt; ang <= faStartInt + 20; ang += 10) 
    {
        display->showFlapAngle(ang, mx/2.0, my/2.0, 28.0, 28.0);
        vTaskDelay(pdMS_TO_TICKS(200));
    } 

    /*u8g2_esp32_hal_t u8g2_esp32_hal = U8G2_ESP32_HAL_DEFAULT;
    u8g2_esp32_hal.bus.i2c.sda = PIN_SDA;
    u8g2_esp32_hal.bus.i2c.scl = PIN_SCL;
    u8g2_esp32_hal_init(u8g2_esp32_hal);

    u8g2_t u8g2;        // this structure which will contain all the data for the display
    u8g2_Setup_sh1106_i2c_128x64_noname_f(&u8g2, U8G2_R0,
        u8g2_esp32_i2c_byte_cb,
        u8g2_esp32_gpio_and_delay_cb);  // These are I2C callback function for mapping 


    u8x8_SetI2CAddress(&u8g2.u8x8, 0x78);  // The address is left-shifted 1 bit
    ESP_LOGI(TAG, "u8g2_InitDisplay");
    u8g2_InitDisplay(&u8g2);  // send init sequence to the display, display is in sleep mode after this,
    */
    ESP_LOGI(TAG, "u8g2_SetPowerSave");
    u8g2_SetPowerSave(&u8g2, 0);  // wake up display
    ESP_LOGI(TAG, "u8g2_ClearBuffer");
    u8g2_ClearBuffer(&u8g2);

    u8g2_DrawXBM(&u8g2, 40, -5, 48,48, ytb);
    u8g2_SetFont(&u8g2 ,u8g2_font_helvR08_tr);
    //u8g2_DrawButtonUTF8(&u8g2, 64, 50, U8G2_BTN_SHADOW1|U8G2_BTN_HCENTER|U8G2_BTN_BW2, 56,  2,  2, "Subscribe to ltkdt" );

    u8g2_SendBuffer(&u8g2); // Send the buffer data to display
    vTaskDelay(pdMS_TO_TICKS(500));
    u8g2_ClearBuffer(&u8g2);
    /*
    u8g2_uint_t x1 = 1;
    u8g2_uint_t y1 = 1;
    u8g2_uint_t x2 = 100;
    u8g2_uint_t y2 = 50;
    u8g2_DrawLine(&u8g2, x1, y1, x2, y2);       //simple diagonal line Test
    u8g2_SendBuffer(&u8g2);
    vTaskDelay(pdMS_TO_TICKS(1000));
   */ 
/*
    //hourglas demonstration
    u8g2_ClearBuffer(&u8g2);
    u8g2_DrawXBM(&u8g2, 34, 2, 60, 60, hourglass_full);
    u8g2_SendBuffer(&u8g2);
    vTaskDelay(pdMS_TO_TICKS(100));

    u8g2_ClearBuffer(&u8g2);
	u8g2_DrawXBM(&u8g2, 34, 2, 60, 60, hourglass_half);
	u8g2_SendBuffer(&u8g2);
    vTaskDelay(pdMS_TO_TICKS(100));
    
    u8g2_ClearBuffer(&u8g2);
    u8g2_DrawXBM(&u8g2, 34, 2, 60, 60, hourglass_empty);
    u8g2_SendBuffer(&u8g2);
    vTaskDelay(pdMS_TO_TICKS(100));
    
    //fonts demonstration
    u8g2_ClearBuffer(&u8g2);
    u8g2_SetFont(&u8g2, u8g2_font_timR14_tf);
    u8g2_DrawStr(&u8g2, 2,17,"Line - 1 World!");
    u8g2_SetFont(&u8g2, u8g2_font_timR10_tf);
    u8g2_DrawStr(&u8g2, 2,30,"Line - 2 World!");
    u8g2_SetFont(&u8g2, u8g2_font_timR08_tr);
    u8g2_DrawStr(&u8g2, 2,39,"Line - 3 World!");  
    u8g2_SendBuffer(&u8g2);
    u8g2_SetFont(&u8g2, u8g2_font_ncenB08_tr);
    u8g2_DrawStr(&u8g2, 2,49,"Line - 4 Line"); 
    u8g2_SendBuffer(&u8g2);
    vTaskDelay(pdMS_TO_TICKS(1500));
    u8g2_ClearBuffer(&u8g2);
    u8g2_DrawCircle(&u8g2, 50, 30, 20, U8G2_DRAW_ALL);
    u8g2_SendBuffer(&u8g2);
    u8g2_DrawEllipse(&u8g2, 50, 30, 20, 10, U8G2_DRAW_ALL);
    u8g2_SendBuffer(&u8g2);
    // draw circle, can also draw 1/4 circles, example: U8G2_DRAW_UPPER_RIGHT
    u8g2_DrawDisc(&u8g2, 50, 30, 20, U8G2_DRAW_UPPER_LEFT);
    u8g2_DrawDisc(&u8g2, 50, 32, 20, U8G2_DRAW_UPPER_RIGHT);
    u8g2_SendBuffer(&u8g2);
    u8g2_DrawDisc(&u8g2, 60, 32, 20, U8G2_DRAW_ALL);
    u8g2_SendBuffer(&u8g2);
    u8g2_ClearBuffer(&u8g2);
    u8g2_SetFont(&u8g2 ,u8g2_font_unifont_t_symbols);
    // see https://github.com/olikraus/u8g2/wiki/u8g2reference#setdrawcolor
    u8g2_DrawGlyph(&u8g2, 5, 20, 0x2603);       //snowman
    u8g2_DrawGlyph(&u8g2, 25, 20, 0x2615);      //coffee cup
    u8g2_DrawGlyph(&u8g2, 45, 20, 0x2618);      //umbrella
    u8g2_DrawGlyph(&u8g2, 60, 20, 0x21d2);      //right arrow
    u8g2_DrawGlyph(&u8g2, 75, 20, 0x21d1);      //up arrow
    u8g2_DrawGlyph(&u8g2, 90, 20, 0x21d0);     //left arrow
    u8g2_SendBuffer(&u8g2);
    vTaskDelay(pdMS_TO_TICKS(1500));
    */
    u8g2_ClearBuffer(&u8g2);
    int Mx = 140;   
    int My = 64;
    drawKartesian(&u8g2, Mx, My) ;
    drawEllipticCurve(&u8g2, Mx/2.0, My/2.0, 28.0, 28.0, 190.0, -45.0);
    u8g2_SendBuffer(&u8g2); 
    /*test for moving an area on the display, the area is 15 by 15 pixels, these are 225 pixels = 255 bytes
    u8g2_uint_t src_x = 70;
    u8g2_uint_t src_y =  32;
    u8g2_uint_t dest_x = 80;
    u8g2_uint_t dest_y = 42;
    moveArea(&u8g2,src_x,src_y, dest_x, dest_y); u8g2_SendBuffer(&u8g2);*/

    bool boldBuffEx {false} ;
    uint8_t backBuffer[225];
    Point oldPoint;
    float angStartInt = 180;
    float angEndInt   = -40;
    for(int32_t ang = angStartInt; ang >= angEndInt; ang -= 20) 
    {
        showFlapAngle(&u8g2, ang, Mx/2.0, My/2.0, 28.0, 28.0, boldBuffEx, backBuffer, oldPoint);
        vTaskDelay(pdMS_TO_TICKS(200));
    }
    cout << "Finished first loop" << endl;
    for(int32_t ang = angEndInt; ang <= angStartInt + 20; ang += 10) 
    {
        showFlapAngle(&u8g2, ang, Mx/2.0, My/2.0, 28.0, 28.0, boldBuffEx, backBuffer, oldPoint);
        vTaskDelay(pdMS_TO_TICKS(200));
    } 
    /*
    MenuRange mR;
    std::vector<std::string> optionsVec{"Option 1","Option 2","Option 3","Manual flap","Air flap","temp Menu","Menu UP"};
    mRange menuR = mR.menu_inititalize( optionsVec.size() );  // the default is 4 for number of visible entries. 
    size_t en = menuR.menu_fill(optionsVec);
    for(int c = 0;c < menuR.optionsVec.size();++c) {
        menuR.setItemSelect(c);
    }

    for(int c = (menuR.optionsVec.size() - 1); c >= 0; c--) {
        menuR.setItemSelect(c);
    }

    int16_t ui {1};
    uint16_t sel = MenuSelect(&u8g2, ui);
    cout << "Selected option: " << sel << endl;
    vTaskDelay(pdMS_TO_TICKS(2000));
    sel = MenuSelect(&u8g2, 0);
    vTaskDelay(pdMS_TO_TICKS(2000));
    sel = MenuSelect(&u8g2, 4);
   // u8x8_t *u8x8 = u8g2_GetU8x8(&u8g2);
    */
    vTaskDelete(NULL);
}
