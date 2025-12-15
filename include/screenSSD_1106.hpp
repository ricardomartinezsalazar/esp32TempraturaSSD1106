#ifndef SCREENSSD_1106
#define SCREENSSD_1106

#include <esp_err.h>
#include <stdio.h>
#include <driver/i2c.h>

// Dirección I2C del SSD1106
#define SSD1106_I2C_ADDR 0x3C // Dirección por defecto

// Tamaño de la pantalla
#define SSD1106_WIDTH 128
#define SSD1106_HEIGHT 64
#define SSD1106_BUFFER_SIZE (SSD1106_WIDTH * SSD1106_HEIGHT / 8)

// Comandos SSD1106
#define SSD1106_SETLOWCOLUMN 0x00
#define SSD1106_SETHIGHCOLUMN 0x10
#define SSD1106_MEMORYMODE 0x20
#define SSD1106_SETSTARTLINE 0x40
#define SSD1106_SETCONTRAST 0x81
#define SSD1106_SEGREMAP 0xA0
#define SSD1106_DISPLAYALLON_RESUME 0xA4
#define SSD1106_DISPLAYALLON 0xA5
#define SSD1106_NORMALDISPLAY 0xA6
#define SSD1106_INVERTDISPLAY 0xA7
#define SSD1106_SETMULTIPLEX 0xA8
#define SSD1106_DISPLAYOFF 0xAE
#define SSD1106_DISPLAYON 0xAF
#define SSD1106_SETPAGEADDR 0xB0
#define SSD1106_COMSCANINC 0xC0
#define SSD1106_COMSCANDEC 0xC8
#define SSD1106_SETDISPLAYOFFSET 0xD3
#define SSD1106_SETDISPLAYCLOCKDIV 0xD5
#define SSD1106_SETPRECHARGE 0xD9
#define SSD1106_SETCOMPINS 0xDA
#define SSD1106_SETVCOMDETECT 0xDB
#define SSD1106_SETSTARTUPLINE 0xDC
#define SSD1106_CHARGEPUMP 0x8D

// Constantes para los símbolos de marco
#define FRAME_UL 128  // ┌ Esquina superior izquierda
#define FRAME_UR 129  // ┐ Esquina superior derecha
#define FRAME_LL 130  // └ Esquina inferior izquierda
#define FRAME_LR 131  // ┘ Esquina inferior derecha
#define FRAME_VL 132  // │ Línea vertical izquierda
#define FRAME_VR 133  // │ Línea vertical derecha
#define FRAME_H 134   // ─ Línea horizontal
#define FRAME_DEC 135 // ✻ Símbolo decorativo

// Configuración I2C
#define I2C_MASTER_SCL_IO 22 // GPIO para SCL
#define I2C_MASTER_SDA_IO 21 // GPIO para SDA
#define I2C_MASTER_NUM I2C_NUM_0
#define I2C_MASTER_FREQ_HZ 400000 // 400kHz
#define I2C_MASTER_TX_BUF_DISABLE 0
#define I2C_MASTER_RX_BUF_DISABLE 0

class screenSSD_1106
{
private:
    uint8_t ssd1106_buffer[SSD1106_BUFFER_SIZE];

    gpio_num_t scl_pin_;
    gpio_num_t sda_pin_;
    i2c_port_t i2c_port_;
    uint8_t i2c_address_;
    bool initialized_;

     // Comandos SSD1106 (privados)
    enum Command : uint8_t {
        SET_LOW_COLUMN = 0x00,
        SET_HIGH_COLUMN = 0x10,
        MEMORY_MODE = 0x20,
        SET_START_LINE = 0x40,
        SET_CONTRAST = 0x81,
        CHARGE_PUMP = 0x8D,
        SEGMENT_REMAP = 0xA0,
        DISPLAY_ALL_ON_RESUME = 0xA4,
        DISPLAY_ALL_ON = 0xA5,
        NORMAL_DISPLAY = 0xA6,
        INVERT_DISPLAY = 0xA7,
        SET_MULTIPLEX = 0xA8,
        DISPLAY_OFF = 0xAE,
        DISPLAY_ON = 0xAF,
        SET_PAGE_ADDR = 0xB0,
        COM_SCAN_INC = 0xC0,
        COM_SCAN_DEC = 0xC8,
        SET_DISPLAY_OFFSET = 0xD3,
        SET_DISPLAY_CLOCK_DIV = 0xD5,
        SET_PRECHARGE = 0xD9,
        SET_COM_PINS = 0xDA,
        SET_VCOM_DETECT = 0xDB
    };

public:
    // Constantes Publicas
    static constexpr uint8_t I2C_ADDR = 0x3C;
    // Configuración I2C
    static constexpr gpio_num_t SCL_PIN = GPIO_NUM_22;
    static constexpr gpio_num_t SDA_PIN = GPIO_NUM_21;
    static constexpr i2c_port_t I2C_PORT = I2C_NUM_0;
    static constexpr uint32_t I2C_FREQ = 400000;

    // Constructor
    screenSSD_1106(gpio_num_t scl_pin = SCL_PIN,
                   gpio_num_t sda_pin = SDA_PIN,
                   i2c_port_t port = I2C_PORT,
                   uint8_t address = I2C_ADDR);

    ~screenSSD_1106();

    esp_err_t init(void);
    esp_err_t writeCommand(uint8_t command);
    void clear(void);

    esp_err_t write_data(const uint8_t *data, size_t length);
    esp_err_t update(void);
    void draw_pixel(uint8_t x, uint8_t y, uint8_t color);
    void draw_number(uint8_t x, uint8_t y, float number, uint8_t decimals);
    void draw_char(uint8_t x, uint8_t y, char c);
    void draw_text(uint8_t x, uint8_t y, const char *text);
    void draw_string(uint8_t x, uint8_t y, const char *str);
    esp_err_t initI2C_();


    /***********************
         por definir
    ***********************/

    void draw_button(uint8_t x, uint8_t y, uint8_t width, const char *label);
    void draw_split_panel(uint8_t x, uint8_t y, uint8_t width, uint8_t height);
    void draw_vertical_separator(uint8_t x, uint8_t y, uint8_t height);
    void draw_horizontal_separator(uint8_t x, uint8_t y, uint8_t length);
    void draw_frame_with_title(uint8_t x, uint8_t y, uint8_t width, uint8_t height, const char *title);
    void draw_frame(uint8_t x, uint8_t y, uint8_t width, uint8_t height);
    void i2c_scanner(void);
};

#endif