
#include <stdio.h>
#include <esp_log.h>
#include <string.h>
#include "screenSSD_1106.hpp"

static const char *TAG = "SCREEN_SSD1106";

// Constructor
screenSSD_1106::screenSSD_1106(gpio_num_t scl_pin, gpio_num_t sda_pin,
                               i2c_port_t port, uint8_t address) : scl_pin_(scl_pin),
                                                                   sda_pin_(sda_pin),
                                                                   i2c_port_(port),
                                                                   i2c_address_(address),
                                                                   initialized_(false)
{
    memset(ssd1106_buffer, 0, SSD1106_BUFFER_SIZE);
}

// Destructor
screenSSD_1106::~screenSSD_1106()
{
    // Apagar display al destruir
    writeCommand(SSD1106_DISPLAYOFF);
}

esp_err_t screenSSD_1106::writeCommand(uint8_t command)
{
    uint8_t buffer[2] = {0x00, command};
    return i2c_master_write_to_device(I2C_MASTER_NUM, SSD1106_I2C_ADDR,
                                      buffer, sizeof(buffer),
                                      pdMS_TO_TICKS(1000));
}

// Limpiar pantalla
void screenSSD_1106::clear(void)
{
    memset(ssd1106_buffer, 0, SSD1106_BUFFER_SIZE);
}

// Función para escribir datos al SSD1106
esp_err_t screenSSD_1106::write_data(const uint8_t *data, size_t length)
{
    uint8_t buffer[length + 1];
    buffer[0] = 0x40;
    memcpy(&buffer[1], data, length);
    return i2c_master_write_to_device(I2C_MASTER_NUM, SSD1106_I2C_ADDR,
                                      buffer, sizeof(buffer),
                                      pdMS_TO_TICKS(1000));
}

// Actualizar pantalla completa
esp_err_t screenSSD_1106::update(void)
{
    esp_err_t ret;

    for (uint8_t page = 0; page < 8; page++)
    {
        ret = writeCommand(SSD1106_SETPAGEADDR | page);
        if (ret != ESP_OK)
            return ret;

        ret = writeCommand(SSD1106_SETLOWCOLUMN | 0x00);
        if (ret != ESP_OK)
            return ret;

        ret = writeCommand(SSD1106_SETHIGHCOLUMN | 0x00);
        if (ret != ESP_OK)
            return ret;

        ret = write_data(&ssd1106_buffer[page * SSD1106_WIDTH],
                         SSD1106_WIDTH);
        if (ret != ESP_OK)
            return ret;
    }

    return ESP_OK;
}

// Dibujar un pixel
void screenSSD_1106::draw_pixel(uint8_t x, uint8_t y, uint8_t color)
{
    if (x >= SSD1106_WIDTH || y >= SSD1106_HEIGHT)
        return;

    uint16_t index = x + (y / 8) * SSD1106_WIDTH;

    if (color)
    {
        ssd1106_buffer[index] |= (1 << (y % 8));
    }
    else
    {
        ssd1106_buffer[index] &= ~(1 << (y % 8));
    }
}

// Dibujar un número con decimales
void screenSSD_1106::draw_number(uint8_t x, uint8_t y, float number, uint8_t decimals)
{
    char buffer[16];

    if (decimals == 0)
    {
        snprintf(buffer, sizeof(buffer), "%d", (int)number);
    }
    else if (decimals == 1)
    {
        snprintf(buffer, sizeof(buffer), "%.1f", number);
    }
    else
    {
        snprintf(buffer, sizeof(buffer), "%.2f", number);
    }

    // Usa tu función para dibujar texto
    draw_text(x, y, buffer);
}

void screenSSD_1106::draw_text(uint8_t x, uint8_t y, const char *text)
{
    uint8_t pos_x = x; // Track current horizontal position

    // Loop through each character until the null terminator
    while (*text != '\0')
    {
        // Call your character drawing function for the current character
        draw_char(pos_x, y, *text);

        // Move to the next position. '6' is typical for a 5-pixel-wide char + 1-pixel spacing.
        pos_x += 6;

        // Advance to the next character in the string
        text++;
    }
}

// Dibujar un carácter completo (incluye minúsculas, números, mayúsculas y símbolos)
void screenSSD_1106::draw_char(uint8_t x, uint8_t y, char c)
{
    // Fuente 5x8 extendida (ASCII 32-126 + símbolos personalizados 128-135 para marcos)
    static const uint8_t font5x8[][5] = {
        // ASCII 32-126
        {0x00, 0x00, 0x00, 0x00, 0x00}, // 32: Espacio
        {0x00, 0x00, 0x5F, 0x00, 0x00}, // 33: !
        {0x00, 0x03, 0x00, 0x03, 0x00}, // 34: "
        {0x14, 0x7F, 0x14, 0x7F, 0x14}, // 35: #
        {0x24, 0x2A, 0x7F, 0x2A, 0x12}, // 36: $
        {0x23, 0x13, 0x08, 0x64, 0x62}, // 37: %
        {0x36, 0x49, 0x55, 0x22, 0x50}, // 38: &
        {0x00, 0x05, 0x03, 0x00, 0x00}, // 39: '
        {0x00, 0x1C, 0x22, 0x41, 0x00}, // 40: (
        {0x00, 0x41, 0x22, 0x1C, 0x00}, // 41: )
        {0x08, 0x2A, 0x1C, 0x2A, 0x08}, // 42: *
        {0x08, 0x08, 0x3E, 0x08, 0x08}, // 43: +
        {0x00, 0x50, 0x30, 0x00, 0x00}, // 44: ,
        {0x08, 0x08, 0x08, 0x08, 0x08}, // 45: -
        {0x00, 0x60, 0x60, 0x00, 0x00}, // 46: .
        {0x20, 0x10, 0x08, 0x04, 0x02}, // 47: /

        // Números 0-9 (48-57)
        {0x3E, 0x51, 0x49, 0x45, 0x3E}, // 48: 0
        {0x00, 0x42, 0x7F, 0x40, 0x00}, // 49: 1
        {0x42, 0x61, 0x51, 0x49, 0x46}, // 50: 2
        {0x21, 0x41, 0x45, 0x4B, 0x31}, // 51: 3
        {0x18, 0x14, 0x12, 0x7F, 0x10}, // 52: 4
        {0x27, 0x45, 0x45, 0x45, 0x39}, // 53: 5
        {0x3C, 0x4A, 0x49, 0x49, 0x30}, // 54: 6
        {0x01, 0x71, 0x09, 0x05, 0x03}, // 55: 7
        {0x36, 0x49, 0x49, 0x49, 0x36}, // 56: 8
        {0x06, 0x49, 0x49, 0x29, 0x1E}, // 57: 9

        {0x00, 0x36, 0x36, 0x00, 0x00}, // 58: :
        {0x00, 0x56, 0x36, 0x00, 0x00}, // 59: ;
        {0x00, 0x08, 0x14, 0x22, 0x41}, // 60: <
        {0x14, 0x14, 0x14, 0x14, 0x14}, // 61: =
        {0x41, 0x22, 0x14, 0x08, 0x00}, // 62: >
        {0x02, 0x01, 0x51, 0x09, 0x06}, // 63: ?
        {0x32, 0x49, 0x79, 0x41, 0x3E}, // 64: @

        // Letras mayúsculas A-Z (65-90)
        {0x7E, 0x11, 0x11, 0x11, 0x7E}, // 65: A
        {0x7F, 0x49, 0x49, 0x49, 0x36}, // 66: B
        {0x3E, 0x41, 0x41, 0x41, 0x22}, // 67: C
        {0x7F, 0x41, 0x41, 0x22, 0x1C}, // 68: D
        {0x7F, 0x49, 0x49, 0x49, 0x41}, // 69: E
        {0x7F, 0x09, 0x09, 0x09, 0x01}, // 70: F
        {0x3E, 0x41, 0x49, 0x49, 0x7A}, // 71: G
        {0x7F, 0x08, 0x08, 0x08, 0x7F}, // 72: H
        {0x00, 0x41, 0x7F, 0x41, 0x00}, // 73: I
        {0x20, 0x40, 0x41, 0x3F, 0x01}, // 74: J
        {0x7F, 0x08, 0x14, 0x22, 0x41}, // 75: K
        {0x7F, 0x40, 0x40, 0x40, 0x40}, // 76: L
        {0x7F, 0x02, 0x0C, 0x02, 0x7F}, // 77: M
        {0x7F, 0x04, 0x08, 0x10, 0x7F}, // 78: N
        {0x3E, 0x41, 0x41, 0x41, 0x3E}, // 79: O
        {0x7F, 0x09, 0x09, 0x09, 0x06}, // 80: P
        {0x3E, 0x41, 0x51, 0x21, 0x5E}, // 81: Q
        {0x7F, 0x09, 0x19, 0x29, 0x46}, // 82: R
        {0x46, 0x49, 0x49, 0x49, 0x31}, // 83: S
        {0x01, 0x01, 0x7F, 0x01, 0x01}, // 84: T
        {0x3F, 0x40, 0x40, 0x40, 0x3F}, // 85: U
        {0x1F, 0x20, 0x40, 0x20, 0x1F}, // 86: V
        {0x7F, 0x20, 0x18, 0x20, 0x7F}, // 87: W
        {0x63, 0x14, 0x08, 0x14, 0x63}, // 88: X
        {0x07, 0x08, 0x70, 0x08, 0x07}, // 89: Y
        {0x61, 0x51, 0x49, 0x45, 0x43}, // 90: Z

        {0x00, 0x7F, 0x41, 0x41, 0x00}, // 91: [
        {0x02, 0x04, 0x08, 0x10, 0x20}, // 92: backslash
        {0x00, 0x41, 0x41, 0x7F, 0x00}, // 93: ]
        {0x04, 0x02, 0x01, 0x02, 0x04}, // 94: ^
        {0x40, 0x40, 0x40, 0x40, 0x40}, // 95: _
        {0x00, 0x01, 0x02, 0x04, 0x00}, // 96: `

        // Letras minúsculas a-z (97-122)
        {0x20, 0x54, 0x54, 0x54, 0x78}, // 97: a
        {0x7F, 0x48, 0x44, 0x44, 0x38}, // 98: b
        {0x38, 0x44, 0x44, 0x44, 0x20}, // 99: c
        {0x38, 0x44, 0x44, 0x48, 0x7F}, // 100: d
        {0x38, 0x54, 0x54, 0x54, 0x18}, // 101: e
        {0x08, 0x7E, 0x09, 0x01, 0x02}, // 102: f
        {0x0C, 0x52, 0x52, 0x52, 0x3E}, // 103: g
        {0x7F, 0x08, 0x04, 0x04, 0x78}, // 104: h
        {0x00, 0x44, 0x7D, 0x40, 0x00}, // 105: i
        {0x20, 0x40, 0x44, 0x3D, 0x00}, // 106: j
        {0x7F, 0x10, 0x28, 0x44, 0x00}, // 107: k
        {0x00, 0x41, 0x7F, 0x40, 0x00}, // 108: l
        {0x7C, 0x04, 0x18, 0x04, 0x78}, // 109: m
        {0x7C, 0x08, 0x04, 0x04, 0x78}, // 110: n
        {0x38, 0x44, 0x44, 0x44, 0x38}, // 111: o
        {0x7C, 0x14, 0x14, 0x14, 0x08}, // 112: p
        {0x08, 0x14, 0x14, 0x18, 0x7C}, // 113: q
        {0x7C, 0x08, 0x04, 0x04, 0x08}, // 114: r
        {0x48, 0x54, 0x54, 0x54, 0x20}, // 115: s
        {0x04, 0x3F, 0x44, 0x40, 0x20}, // 116: t
        {0x3C, 0x40, 0x40, 0x20, 0x7C}, // 117: u
        {0x1C, 0x20, 0x40, 0x20, 0x1C}, // 118: v
        {0x3C, 0x40, 0x30, 0x40, 0x3C}, // 119: w
        {0x44, 0x28, 0x10, 0x28, 0x44}, // 120: x
        {0x0C, 0x50, 0x50, 0x50, 0x3C}, // 121: y
        {0x44, 0x64, 0x54, 0x4C, 0x44}, // 122: z

        {0x00, 0x08, 0x36, 0x41, 0x00}, // 123: {
        {0x00, 0x00, 0x7F, 0x00, 0x00}, // 124: |
        {0x00, 0x41, 0x36, 0x08, 0x00}, // 125: }
        {0x08, 0x04, 0x08, 0x10, 0x08}, // 126: ~

        // Símbolos personalizados para marcos (128-135)
        {0xFF, 0x80, 0x80, 0x80, 0x80}, // 128: ┌ (esquina superior izquierda)
        {0x80, 0x80, 0x80, 0x80, 0xFF}, // 129: ┐ (esquina superior derecha)
        {0xFF, 0x01, 0x01, 0x01, 0x01}, // 130: └ (esquina inferior izquierda)
        {0x01, 0x01, 0x01, 0x01, 0xFF}, // 131: ┘ (esquina inferior derecha)
        {0xFF, 0x00, 0x00, 0x00, 0x00}, // 132: │ (línea vertical izquierda)
        {0x00, 0x00, 0x00, 0x00, 0xFF}, // 133: │ (línea vertical derecha)
        {0xFF, 0xFF, 0xFF, 0xFF, 0xFF}, // 134: ─ (línea horizontal)
        {0x81, 0x42, 0x24, 0x18, 0x18}  // 135: ✻ (símbolo decorativo)
    };

    int index = 0; // Por defecto: espacio

    // Determinar el índice en la fuente
    if (c >= 32 && c <= 126)
    {
        // Caracteres ASCII estándar
        index = c - 32;
    }
    else if (c >= 128 && c <= 135)
    {
        // Símbolos personalizados para marcos
        index = c - 32; // 128-135 están después de 126
    }
    else if (c >= 'a' && c <= 'z')
    {
        // Si recibimos minúscula directamente (no debería pasar con ASCII)
        index = c - 'a' + 65; // a=97 en ASCII -> índice 65 en array
    }

    // Verificar límites del array
    if (index < 0 || index >= (int)(sizeof(font5x8) / sizeof(font5x8[0])))
    {
        index = 0; // Espacio si índice inválido
    }

    const uint8_t *char_data = font5x8[index];

    // Dibujar el carácter pixel por pixel
    for (uint8_t col = 0; col < 5; col++)
    {
        uint8_t col_data = char_data[col];
        for (uint8_t row = 0; row < 8; row++)
        {
            if (col_data & (1 << row))
            {
                draw_pixel(x + col, y + row, 1);
            }
        }
    }
}

// Dibujar una cadena de texto
void screenSSD_1106::draw_string(uint8_t x, uint8_t y, const char *str)
{
    uint8_t pos_x = x;
    uint8_t char_count = 0;

    if (str == NULL)
    {
        ESP_LOGE(TAG, "Cadena NULL en draw_string");
        return;
    }

    ESP_LOGI(TAG, "Dibujando cadena: '%s' en posición (%d, %d)", str, x, y);

    while (*str)
    {
        ESP_LOGI(TAG, "Carácter [%d]: '%c' (ASCII: %d)",
                 char_count, *str, (uint8_t)*str);

        draw_char(pos_x, y, *str);
        pos_x += 6; // Ancho del carácter (5px) + 1px de espacio
        str++;
        char_count++;
    }

    ESP_LOGI(TAG, "Total caracteres dibujados: %d", char_count);
}

// Inicializar I2C
esp_err_t screenSSD_1106::initI2C_()
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = sda_pin_,
        .scl_io_num = scl_pin_,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master = {
            .clk_speed = I2C_FREQ},
        .clk_flags = 0};

    esp_err_t ret = i2c_param_config(i2c_port_, &conf);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Error configurando I2C: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = i2c_driver_install(i2c_port_, conf.mode, 0, 0, 0);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "Error instalando driver I2C: %s", esp_err_to_name(ret));
    }

    return ret;
}

// Inicializar display
esp_err_t screenSSD_1106::init()
{
    esp_err_t ret = initI2C_();
    if (ret != ESP_OK)
    {
        return ret;
    }

    // Secuencia de inicialización
    uint8_t init_sequence[][2] = {
        {DISPLAY_OFF, 0},
        {SET_DISPLAY_CLOCK_DIV, 0x80},
        {SET_MULTIPLEX, 0x3F},
        {SET_DISPLAY_OFFSET, 0x00},
        {SET_START_LINE | 0x00, 0},
        {CHARGE_PUMP, 0x14},
        {MEMORY_MODE, 0x00},
        {SEGMENT_REMAP | 0x01, 0},
        {COM_SCAN_DEC, 0},
        {SET_COM_PINS, 0x12},
        {SET_CONTRAST, 0xCF},
        {SET_PRECHARGE, 0xF1},
        {SET_VCOM_DETECT, 0x40},
        {DISPLAY_ALL_ON_RESUME, 0},
        {NORMAL_DISPLAY, 0},
        {DISPLAY_ON, 0}};

    for (auto &cmd : init_sequence)
    {
        ret = writeCommand(cmd[0]);
        if (ret != ESP_OK)
            return ret;
        if (cmd[1] != 0)
        {
            ret = writeCommand(cmd[1]);
            if (ret != ESP_OK)
                return ret;
        }
    }

    clear();
    ret = update();

    if (ret == ESP_OK)
    {
        initialized_ = true;
        ESP_LOGI(TAG, "Pantalla SSD1106 inicializada correctamente");
    }

    return ret;
}