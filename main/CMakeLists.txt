idf_component_register(SRCS "layouts.cpp" "oled_main.cpp"
                       INCLUDE_DIRS "." "include"
                       REQUIRES  
                       u8g2 
                       u8g2-hal-esp-idf 
                       driver            # for i2c legacy standard
                       esp_driver_ledc   # for PWM/LED & Servo
                       esp_driver_gpio   # for DIOs
                       )

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
