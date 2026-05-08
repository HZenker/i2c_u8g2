/* layouts.hpp
    class layout has procedures to show layouts and test for a monochrome OLED display.
*/
#ifndef _LAYOUTS_HPP_
#define _LAYOUTS_HPP_

extern "C" {
    #include <u8g2.h> 
    #include "u8g2_esp32_hal.h"
}
#include <iostream>
#include <exception>
#include <memory>
#include <thread>
#include <mutex>
#include <cstring>
#include <vector>
#include <iomanip>
#include <numbers>
#include <cmath>
#include <condition_variable>

// one point on OLED display
typedef struct {
    float x;
    float y;
} fPoint;

/**
 * @brief floating Menu structur, 
 *        using mutable members to allow modification even in const contexts,
 *        a menu has more entries not visible as the OLED can show. 
 *       under this circumstances if the select counter moved the visible range over the number of entries.
 */
typedef struct MenuRange {
    mutable uint16_t select;        // current menu item selected.
    mutable uint16_t r_select;      // selected pos inside the range/visible menu entries
    mutable uint16_t vRangB;        // Value menu range begin.
    mutable uint16_t vRangE;        // Value menu range end.
    mutable uint16_t menuItems;     // Number of menu items.
    uint8_t scope_vis;             // Number of items that can be shown on the OLED at once (visible scope).
    mutable std::vector<std::string> optionsVec{};  // Vector to hold menu options as strings.

    MenuRange& menu_inititalize(const uint16_t& itemCount, const uint8_t& vis = 4) 
    {
        if(itemCount == 0) {
            throw std::invalid_argument("Menu must have at least one item.");
        }
        menuItems = itemCount;
        select = 0;       // default to first item
        r_select = 0;     // default to first item
        vRangB = 0;       // default range begin
        vRangE = vis - 1; // default range end
        scope_vis = vis;
        return *this;
    }

    void setItemSelect(const uint16_t& sel) {
        if(sel >= menuItems) {
            throw std::out_of_range("Selected menu item is out of range.");
            return;
        }
           // store selection
        select = sel;   
        r_select = select - vRangB;
        if((sel > vRangE) && (sel < menuItems)) {
            vRangE = sel; // new end of range is the selected item
            vRangB = sel - scope_vis + 1; // shift range up
            r_select = sel - vRangB;
        } else if(sel < vRangB) {
            vRangB = sel; // new begin of range is the selected item
            vRangE = sel + scope_vis - 1; // shift range down
            r_select = select - vRangB;
        }
        std::cout << "sel: " << std::setw(4) << sel << "  " << std::setw(4) << r_select << \
            "  begin: " << std::setw(4) << vRangB << " end " << std::setw(4) << vRangE << std::endl;
    }

    void setMenuRange(const uint16_t& rangeBegin, const uint16_t& rangeEnd) {
        if(rangeBegin >= rangeEnd) {
            throw std::invalid_argument("Range begin must be less than range end.");
        }
        vRangB = rangeBegin;
        vRangE = rangeEnd;
    }
    
    size_t menu_fill(const std::vector<std::string>& options) {
        optionsVec = std::move(options);
        return optionsVec.size();
    }
} mRange;

class layouts : public mRange
{
    public:
        layouts(u8g2_t u8g2);
        layouts(const uint16_t& pinSda, const uint16_t& pinScl,const uint16_t& adrOLED);
        ~layouts(void) noexcept;
        layouts& operator= (const layouts& other) ; // delete copy assignment operator 
        layouts& operator= (layouts&& other); // delete move assignment operator
    
        //void show_ytb(u8g2_t *u8g2);
        using MenuRange::setItemSelect;
        void setItemSelect(const uint16_t& sel) {
            setItemSelect(sel);
        }  

        using mRange::setMenuRange;
        void setMenuRange(const uint16_t& rangeBegin, const uint16_t& rangeEnd) {
            setMenuRange(rangeBegin, rangeEnd);
        }
        
        u8g2_t  display_init() noexcept;
        size_t  in_menuEntries(const std::vector<std::string>& sv) noexcept;
        int16_t menuItemSelect(const int16_t& nsel);
        void    drawKartesian(int xMax, int yMax) noexcept;
        void    drawEllipticCurve(const float Mx,const float My,const float a,const float b,const float angStart,const float angEnd) noexcept;
        void    showFlapAngle(int angle, float Mx, float My, float a, float b) noexcept;
        size_t  allocatorDiplayBuff(const uint8_t u_size) noexcept;

    private:
        // function to calculate a point on the ellipse
        constexpr fPoint get_ellipse_point(float x0, float y0, float a, float b, float angle_rad) noexcept {
            fPoint p;
            p.x = std::round(x0 + a * std::cos(angle_rad));
            p.y = std::round(y0 + b * std::sin(angle_rad));
            return p;
        }

        // helper function to read one pixel aut of the Buffer
        constexpr uint8_t get_pixel_from_buffer(u8g2_t *u8g2, u8g2_uint_t x, u8g2_uint_t y) {
            // 1. get a Pointer to the Buffer
            uint8_t *buffer = u8g2_GetBufferPtr(u8g2);
            
            // 2. Dimensions of the display (usually 128x64)
            // U8G2 divides the display into "tiles" (8 pixels high)
            // Each byte in the buffer represents 8 vertical pixels
            
            uint16_t width = u8g2_GetDisplayWidth(u8g2);
            
            // Calculation of the position in the buffer
            // y / 8 indicates the vertical tile row
            // x is the horizontal position
            // (y & 7) indicates the bit within the byte (0-7)
            uint16_t byte_pos = (y / 8) * width + x;
            uint8_t bit_pos = y & 7;

            // extract the bit
            return (buffer[byte_pos] >> bit_pos) & 1;
        }

        //-------------------------------------- Bit-Packing ---------------------------------------------------//
        //---- New features for better RAM utilization in monochrome single-byte-per-pixel OLED displays -------//

        // Function to read a pixel from the display RAM (as before)
        uint8_t get_pixel_raw(u8g2_t *u8g2, u8g2_uint_t x, u8g2_uint_t y) {
            uint8_t *buffer = u8g2_GetBufferPtr(u8g2);
            uint16_t width = u8g2_GetDisplayWidth(u8g2);
            return (buffer[(y / 8) * width + x] >> (y & 7)) & 1;
        }

        // New features for improved RAM utilization in monochrome single-byte-per-pixel OLED displays
        void captureAreaPacked(u8g2_t *u8g2, uint8_t *dest, u8g2_uint_t x, u8g2_uint_t y) {
            uint16_t bitIndex = 0;
            // clean up the buffer
            for(int i = 0; i < 30; i++) dest[i] = 0;

            for (uint8_t i = 0; i < 15; i++) {      // Zeile
                for (uint8_t j = 0; j < 15; j++) {  // Spalte
                    if (get_pixel_raw(u8g2, x + j, y + i)) {
                        // set the corresponding bit in the destination array
                        dest[bitIndex / 8] |= (1 << (bitIndex % 8));
                    }
                    bitIndex++;
                }
            }
        }

        // Output of the optimally packed buffer from captureAreaPacked(...)
        void pasteAreaPacked(u8g2_t *u8g2, uint8_t *src, u8g2_uint_t x, u8g2_uint_t y) {
            uint16_t bitIndex = 0;
            for (uint8_t i = 0; i < 15; i++) {
                for (uint8_t j = 0; j < 15; j++) {
                    // Extract the bit
                    uint8_t pixelOn = (src[bitIndex / 8] >> (bitIndex % 8)) & 1;
                    u8g2_SetDrawColor(u8g2, pixelOn);
                    u8g2_DrawPixel(u8g2, x + j, y + i);
                    bitIndex++;
                }
            }
        }
        //------------------------------------------------------------------------------------------------------//

        uint16_t readBackground(uint8_t* buff, u8g2_uint_t src_x, u8g2_uint_t src_y,uint8_t size);
        uint16_t writeBackground_back(uint8_t* buff, u8g2_uint_t dest_x, u8g2_uint_t dest_y,uint8_t size);

        u8g2_esp32_hal_t m_u8g2_hal;
        u8g2_t           m_u8g2;        // this structure which will contain all the data for the display
        uint16_t         m_PinSDA;
        uint16_t         m_PinSCL;
        uint16_t         m_OLEDadr;
        bool             m_bOLdBuffer;      // the old buffer is used with data; start conditionon false; function showFlapAngle()
        uint8_t*         m_dispBuffer;      // constructor nullptr; after using first time in func showFlapAngle() the buffer hold data before overdrawing 
        fPoint           m_oldPoint;        // start point of the m_dispBuffer a part of showFlapAngle()
};

#endif // _LAYOUTS_HPP_
    