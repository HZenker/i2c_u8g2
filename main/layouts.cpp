/* layouts.cpp
    class 
    layout has procedures to show layouts and test for a monochrome OLED display.
*/

#include "u8g2.h"
#include "layouts.hpp"

using namespace std;

layouts::layouts(u8g2_t u8g2)    
{
    //constructor
}       

layouts::layouts(const uint16_t& pinSda, const uint16_t& pinScl,const uint16_t& adrOLED) 
                : m_PinSDA(pinSda), m_PinSCL(pinScl), m_OLEDadr(adrOLED),m_bOLdBuffer(false),
                  m_dispBuffer(nullptr),m_oldPoint{0.0,0.0}
{}

layouts::~layouts(void) noexcept
{
    //destructor
}

layouts& layouts::operator= (const layouts& other)  // delete copy assignment operator       
{
    if (this != &other) {
        // No need to copy anything since the copy assignment operator is deleted
    }
    return *this;
}

layouts& layouts::operator = (layouts&& other) // delete move assignment operator
{
    if (this != &other) {
        // No need to move anything since the move assignment operator is deleted
    }
    return *this;
}

size_t  layouts::allocatorDiplayBuff(const uint8_t u_size) noexcept
{
    std::allocator<uint8_t> alloc;
    //uint8_t* backBuffer = alloc.allocate(121);
    size_t size = std::pow(u_size,2);
    m_dispBuffer = alloc.allocate(size);
    return size;
}

u8g2_t layouts::display_init() noexcept
{
    //u8g2_esp32_hal_t u8g2_esp32_hal = U8G2_ESP32_HAL_DEFAULT;
    m_u8g2_hal =  U8G2_ESP32_HAL_DEFAULT;
    m_u8g2_hal.bus.i2c.sda = (gpio_num_t)m_PinSDA;
    m_u8g2_hal.bus.i2c.scl = (gpio_num_t)m_PinSCL;
    u8g2_esp32_hal_init(m_u8g2_hal);

    u8g2_Setup_sh1106_i2c_128x64_noname_f(&m_u8g2, U8G2_R0,
        u8g2_esp32_i2c_byte_cb,
        u8g2_esp32_gpio_and_delay_cb);          // These are I2C callback function for mapping 

    u8x8_SetI2CAddress(&m_u8g2.u8x8, 0x78);       // The address is left-shifted 1 bit
    //ESP_LOGI(TAG, "u8g2_InitDisplay");
    std::cout << "display_init" << std::endl;
    u8g2_InitDisplay(&m_u8g2);                    // send init sequence to the display, display is in sleep mode after this,
    u8g2_SetPowerSave(&m_u8g2, 0);  // wake up display
    return m_u8g2;
}

size_t layouts::in_menuEntries(const std::vector<std::string>& sv) noexcept
{
    menu_inititalize(sv.size());  // tell size and number of visible menu items on display
    return menu_fill(sv);         // use move operation to transfer menu items
}

int16_t layouts::menuItemSelect(const int16_t& nsel)
{
    string sTitle{"Menu"};
    u8g2_ClearBuffer(&m_u8g2);
    u8g2_SetFont(&m_u8g2,u8g2_font_helvR08_tr);
    //u8g2_SetFontDirection(&m_u8g2,0);
    u8g2_DrawStr(&m_u8g2,1,8,sTitle.c_str()); 
    u8g2_SendBuffer(&m_u8g2);
    //u8g2_SetFontDirection(&m_u8g2,0);
    if(nsel >= menuItems) {
        throw std::out_of_range("Selected menu item is out of range.");
        return 41;
    }
    if((vRangE == vRangB) || (vRangE < vRangB) )
        return 43;

        // store selection
    //setItemSelect(nsel);
    select = nsel;   
    r_select = select - vRangB;
    if((select > vRangE) && (select < menuItems)) {
        vRangE = select; // new end of range is the selected item
        vRangB = select - scope_vis + 1; // shift range up
        r_select = select - vRangB;
    } else if(select < vRangB) {
        vRangB = select; // new begin of range is the selected item
        vRangE = select + scope_vis - 1; // shift range down
        r_select = select - vRangB;
    }

    std::cout << "sel: " << std::setw(4) << select << " r_sel: " << std::setw(4) << r_select << \
        "  begin: " << std::setw(4) << vRangB << " end " << std::setw(4) << vRangE << std::endl;
   
    vector<string>::iterator start_Iter;
    vector<string>::iterator stop_Iter;
    vector<string>::iterator iter;
    
    start_Iter = optionsVec.begin() + vRangB;
    stop_Iter  = optionsVec.begin() + vRangE;
    cout << "first-e: " << *start_Iter << "  last-e: " << *stop_Iter << "\n";
    uint16_t w = 60;
    uint16_t h = 12;
    uint16_t count{0};
    for(int16_t ne = vRangB;ne <= vRangE;++ne)
    {
         std::string sItem = optionsVec[ne];
         cout << "item: " << ne << " - " << sItem << "\n";
         u8g2_DrawStr(&m_u8g2, 50, 15 + (count++ * 14), sItem.c_str());
         u8g2_DrawFrame(&m_u8g2,49, 5+((count-1) * 14), w, h);
         if(r_select == count - 1) {
            u8g2_SetFont(&m_u8g2 ,u8g2_font_unifont_t_symbols);
            u8g2_DrawGlyph(&m_u8g2, 30, 15 + (count-1) * 14, 0x21e8);        // 0x21d2 right arrow
            if(vRangB > 0) {
                u8g2_DrawGlyph(&m_u8g2, 121, 12, 0x21e7);
            }
            if(vRangE < (menuItems - 1)) {
                u8g2_DrawGlyph(&m_u8g2, 121, 55, 0x21e9);
            }
            u8g2_SetFont(&m_u8g2 ,u8g2_font_helvR08_tr);
        }
        u8g2_SendBuffer(&m_u8g2);
    }
    u8g2_SendBuffer(&m_u8g2);
    std::string spB = optionsVec[vRangB];
    std::string spE = optionsVec[vRangE];
    cout << "first-e: " << spB << "  last-e: " << spE << "\n";
    return nsel;
}

void layouts::drawKartesian(int xMax, int yMax) noexcept
{
    u8g2_uint_t dWi = u8g2_GetDisplayWidth(&m_u8g2);
    uint16_t sizeBuff = u8g2_GetBufferSize(&m_u8g2);
    u8g2_ClearBuffer(&m_u8g2);
    u8g2_uint_t x1 = 40;
    u8g2_uint_t y1 = yMax / 2;
    u8g2_uint_t x2 = dWi-2; //xMax-1;
    u8g2_uint_t y2 = yMax / 2;
    u8g2_DrawLine(&m_u8g2, x1, y1, x2, y2);
    //u8g2_SetFont(u8g2, u8g2_font_timR08_tr);
    //u8g2_SetFont(u8g2, u8g2_font_helvR08_tr);
    //u8g2_SetFont(u8g2, u8g2_font_timR08_tr);
    u8g2_SetFont(&m_u8g2, u8g2_font_6x13_tr);
    u8g2_DrawStr(&m_u8g2,x2-4, y2-2 ,"X");
    u8g2_SendBuffer(&m_u8g2);
    x1 = xMax / 2;
    y1 = 1;
    x2 = xMax / 2;
    y2 = yMax - 1;
    u8g2_DrawLine(&m_u8g2, x1, y1, x2, y2);
    u8g2_DrawStr(&m_u8g2, x1, y1+7,"Y");
    
    x1 = xMax / 2;
    y1 = yMax / 2;
    u8g2_DrawStr(&m_u8g2, x1-8, y1-3,"M");
    x1 = 4;
    y1 = 9;
    //u8g2_SetFontMode(u8g2, 0);
    //u8g2_SetDrawColor(u8g2, 1);
    //u8g2_SetFont(u8g2, u8g2_font_lubB08_te);
    //u8g2_SetFont(u8g2, u8g2_font_helvR08_tr);
    //u8g2_SetFont(u8g2, u8g2_font_timR08_tr);
    u8g2_SetFont(&m_u8g2,u8g2_font_helvR08_tr);
    u8g2_DrawStr(&m_u8g2, x1, y1,"Air flap angle");
    u8g2_SendBuffer(&m_u8g2);
}

void layouts::drawEllipticCurve(const float Mx,const float My,const float a,const float b,const float angStart,const float angEnd) noexcept
{
    int32_t angStartInt = angStart;
    int32_t angEndInt   = angEnd;
    fPoint newPoint;
    fPoint oldPoint{0,0};
    if(angStartInt > angEndInt) {
        
        for(int32_t ci = angStartInt; ci >= angEndInt; ci -= 10) {
            newPoint = get_ellipse_point(Mx, My, a, b, ci * std::numbers::pi_v<float> / 180.0); 
            if(ci == angStartInt) {
                u8g2_DrawLine(&m_u8g2, Mx, My, newPoint.x, newPoint.y);
            }
            
            if(oldPoint.x != 0 && oldPoint.y != 0) {
                //u8g2_DrawLine(u8g2, oldPoint.x, oldPoint.y, newPoint.x, newPoint.y);
                u8g2_DrawPixel(&m_u8g2, newPoint.x, newPoint.y);
                //cout << ci <<" Drawing Pixel: " << "(" << newPoint.x << ", " << newPoint.y << ")" << endl;
            }
            oldPoint = newPoint;
            u8g2_SendBuffer(&m_u8g2);
        }
        u8g2_DrawLine(&m_u8g2, Mx, My, newPoint.x, newPoint.y);        // last line to the end point
        
    } else {
        ;
    }
}

/**
 * @brief show angle of trottle control / heat recovery recirculation system
 *          in a loop, this funcion redraw the old position an draws the new position
 * int      angle actual angle of the trottle
 * float    Mx  center of the throttle valve 
 * float    My  center of the throttle valve
 * float    a  elliptical circle function here a = b
 * float    b  elliptical circle function here a = b
 * bool         boldBuffer  b-old-buffer exist = true / not exist = false reference is refreshed inside this function
 * uint8_t*     buff        pointer to a predefines dbuffer to hold a rectangle of pixels from the screen
 * fPoint&      oldPoint    reference to the point before the angle has the new value   
 */
void layouts::showFlapAngle(int angle, float Mx, float My, float a, float b) noexcept
{
    //uint8_t backBuffer[225];   //15 by 15 buffer 
    std::allocator<uint8_t> alloc;
    uint8_t* backBuffer = alloc.allocate(121);  // 11^2

    uint16_t sizeBuffer{0};
    uint8_t sizeDim{10};                // size of the area to read and write, this is 10x10 pixels = 100 bytes.
    
    // this point is the display coordinate of the actual angle in x,y-position
    fPoint anglePoint = get_ellipse_point(Mx, My, a, b, angle* M_PI / 180.0);
    uint16_t aPointY = std::round((anglePoint.y+8)+.5);
    if(aPointY > 63) {                  // if the point is outside of the display, set it to the maximum y value
        aPointY = 63;
    } 
    fPoint pFrame;                       // frame start position to save the Background ( 4 pixels left)
    pFrame.x = anglePoint.x-1;
    pFrame.y = aPointY-9;
    // save the backgrount area before overwritten by left arrow in a frame
    if(m_bOLdBuffer) {
        sizeBuffer = writeBackground_back(m_dispBuffer, m_oldPoint.x, m_oldPoint.y,sizeDim);
    }
    sizeBuffer = readBackground(backBuffer, pFrame.x, pFrame.y,sizeDim);
    
    //sizeBuffer = writeBackground_back(u8g2,buff, 10, 46,sizeDim);
    u8g2_SetFontPosBaseline(&m_u8g2);
    u8g2_SetDrawColor(&m_u8g2, 1);  // 1   , 2 is for XOR mode, 0 is for clear, 1 is for set, 3 is for toggle
    std::string s = "Cc";
    uint16_t w = 10;
    uint16_t h = 10;
    u8g2_SetFont(&m_u8g2,u8g2_font_unifont_t_symbols);
    u8g2_DrawGlyph(&m_u8g2, anglePoint.x, aPointY, 0x21d0);        // left arrow
    u8g2_DrawFrame(&m_u8g2, anglePoint.x-1, aPointY-9, w, h);

    //u8g2_DrawLine(u8g2, anglePoint.x-4, aPointY-9, anglePoint.x + 6, aPointY-9);
    //cout << "Angle: " << angle << " Point: (" << anglePoint.x-3 << ", " << anglePoint.x + 6 << ")" << " aPointY: " << aPointY-10 << " sz " << sizeBuffer << endl;
    /* //control point  
    u8g2_DrawGlyph(u8g2, 10, 30, 0x21d0);  
    u8g2_DrawFrame(u8g2, 9, 30-9, w, h);*/

    // draw background black before the text output is realized
    u8g2_SetFont(&m_u8g2 ,u8g2_font_helvR08_tr);
    std::stringstream sAngle;
    u8g2_SetDrawColor(&m_u8g2,0);          // pixels inside box black
    u8g2_DrawBox(&m_u8g2, 1, 15, 25, 10);  // Draw a box behind the text
    u8g2_SetDrawColor(&m_u8g2,1);          // draw the angle value normally, 
    //u8g2.drawButtonUTF8(62, 20, U8G2_BTN_BW2, 0,  2,  2, "Btn" );
    sAngle << std::setw(4) << angle ;   //            // std::setfill('0') <<
    u8g2_DrawStr(&m_u8g2, 1, 25, sAngle.str().c_str());
    
    u8g2_SendBuffer(&m_u8g2);
    m_bOLdBuffer = true;
    m_oldPoint = pFrame;
    std::memcpy(m_dispBuffer, backBuffer, sizeBuffer);
}

uint16_t layouts::readBackground(uint8_t* buff, u8g2_uint_t src_x, u8g2_uint_t src_y,uint8_t size)
{
    //const uint8_t size = 15;
    //uint8_t tempBuffer[225]; // memory for 15x15 pixel (1 Byte / Pixel)

    // 1 Copy Area: Read pixels from the source area the field is 15 by 15 pixels, these are 225 pixels = 255 bytes
    for (uint8_t y = 0; y < size; y++) {
        for (uint8_t x = 0; x < size; x++) {
            buff[y * size + x] = get_pixel_from_buffer(&m_u8g2, src_x + x, src_y + y);
        }
    }
    return std::pow(size, 2);
}

uint16_t layouts::writeBackground_back(uint8_t* buff, u8g2_uint_t dest_x, u8g2_uint_t dest_y,uint8_t size)
{
    //const uint8_t size = 15;
    // 1 Insert Area: Draw pixels at the new position
    //uint8_t uCol{0};
    for (uint8_t y = 0; y < size; y++) {
        for (uint8_t x = 0; x < size; x++) {
            u8g2_SetDrawColor(&m_u8g2, buff[y * size + x]);
            u8g2_DrawPixel(&m_u8g2, dest_x + x, dest_y + y);
        }
    }
    return std::pow(size, 2);
}