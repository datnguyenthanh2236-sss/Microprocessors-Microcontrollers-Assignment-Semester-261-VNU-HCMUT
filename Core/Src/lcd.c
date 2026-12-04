#include "lcd.h"
#include "global.h"
#include "dht20.h"
#include "main.h"
#include <stdio.h>
#include <string.h>

extern I2C_HandleTypeDef hi2c1;

#define LCD_BACKLIGHT 0x08U
#define LCD_ENABLE    0x04U
#define LCD_RS        0x01U
#define LCD_DEGREE_CH ((char)0xDF)

static uint8_t lcd_addr  = (0x27U << 1);
static uint8_t lcd_ready = 0;
static char    line_cache[2][17] = {"", ""};

static void lcd_write_byte(uint8_t val, uint8_t rs_bit) {
    if (!lcd_ready) return;
    uint8_t high = (uint8_t)((val & 0xF0U) | LCD_BACKLIGHT | rs_bit);
    uint8_t low  = (uint8_t)(((val << 4) & 0xF0U) | LCD_BACKLIGHT | rs_bit);
    uint8_t data[4] = {
        (uint8_t)(high | LCD_ENABLE), high,
        (uint8_t)(low  | LCD_ENABLE), low
    };
    HAL_I2C_Master_Transmit(&hi2c1, lcd_addr, data, 4, 20);
}

static void lcd_send_cmd(uint8_t cmd)  { lcd_write_byte(cmd, 0); }
static void lcd_send_data(uint8_t dat) { lcd_write_byte(dat, LCD_RS); }

static void lcd_send_nibble_init(uint8_t nibble) {
    uint8_t d = (uint8_t)((nibble & 0xF0U) | LCD_BACKLIGHT);
    uint8_t seq[2] = {(uint8_t)(d | LCD_ENABLE), d};
    HAL_I2C_Master_Transmit(&hi2c1, lcd_addr, seq, 2, 20);
}

static uint8_t lcd_detect_address(void) {
    const uint8_t common[] = {0x27, 0x3F, 0x21, 0x20};
    for (uint8_t i = 0; i < sizeof(common); i++) {
        if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(common[i] << 1), 1, 10) == HAL_OK) {
            return (uint8_t)(common[i] << 1);
        }
    }
    for (uint8_t a = 1; a < 127; a++) {
        if (a == 0x38) continue;
        if (HAL_I2C_IsDeviceReady(&hi2c1, (uint16_t)(a << 1), 1, 5) == HAL_OK) {
            return (uint8_t)(a << 1);
        }
    }
    return 0;
}

void lcd_init(void) {
    uint8_t found = lcd_detect_address();
    if (found == 0) {
        lcd_ready = 0;
        return;
    }
    lcd_addr = found;
    lcd_ready = 1;

    HAL_Delay(50);
    lcd_send_nibble_init(0x30); HAL_Delay(5);
    lcd_send_nibble_init(0x30); HAL_Delay(1);
    lcd_send_nibble_init(0x30); HAL_Delay(1);
    lcd_send_nibble_init(0x20); HAL_Delay(1);

    lcd_send_cmd(0x28);
    lcd_send_cmd(0x0C);
    lcd_send_cmd(0x06);
    lcd_send_cmd(0x01);
    HAL_Delay(3);

    line_cache[0][0] = '\0';
    line_cache[1][0] = '\0';
}

void lcd_print_line(uint8_t row, const char *text) {
    if (!lcd_ready || row > 1) return;
    char buf[17];
    snprintf(buf, sizeof(buf), "%-16.16s", text);

    if (strncmp(line_cache[row], buf, 16) == 0) {
        return;
    }
    memcpy(line_cache[row], buf, 17);

    lcd_send_cmd(row == 0 ? 0x80 : 0xC0);
    for (uint8_t i = 0; i < 16; i++) {
        lcd_send_data((uint8_t)buf[i]);
    }
}

uint8_t lcd_get_detected_addr(void) {
    return (uint8_t)(lcd_addr >> 1);
}

static void format_env_line(char *out, size_t len) {
    if (!dht20_is_valid()) {
        snprintf(out, len, "T:--.-%c%c H:--.-%%",
                 LCD_DEGREE_CH, env_unit_f ? 'F' : 'C');
        return;
    }

    int16_t  t = dht20_get_temp_x10();
    uint16_t h = dht20_get_hum_x10();
    if (env_unit_f) {
        t = (int16_t)((t * 9) / 5 + 320);
    }

    int16_t t_abs = (t < 0) ? (int16_t)(-t) : t;
    snprintf(out, len, "T:%s%d.%d%c%c H:%u.%u%%",
             (t < 0) ? "-" : "",
             (int)(t_abs / 10), (int)(t_abs % 10),
             LCD_DEGREE_CH, env_unit_f ? 'F' : 'C',
             (unsigned)(h / 10), (unsigned)(h % 10));
}

void lcd_update_task(void) {
    char l0[17];
    char l1[17];

    switch (status) {
        case AUTO_RED1_GREEN2:
            snprintf(l0, sizeof(l0), "AUTO R1:%02u G2:%02u", (unsigned)cnt_road1, (unsigned)cnt_road2);
            if (line2_show_cfg) {
                snprintf(l1, sizeof(l1), "R:%02u Y:%02u G:%02u", (unsigned)time_red, (unsigned)time_yellow, (unsigned)time_green);
            } else {
                format_env_line(l1, sizeof(l1));
            }
            break;

        case AUTO_RED1_YELLOW2:
            snprintf(l0, sizeof(l0), "AUTO R1:%02u Y2:%02u", (unsigned)cnt_road1, (unsigned)cnt_road2);
            if (line2_show_cfg) {
                snprintf(l1, sizeof(l1), "R:%02u Y:%02u G:%02u", (unsigned)time_red, (unsigned)time_yellow, (unsigned)time_green);
            } else {
                format_env_line(l1, sizeof(l1));
            }
            break;

        case AUTO_GREEN1_RED2:
            snprintf(l0, sizeof(l0), "AUTO G1:%02u R2:%02u", (unsigned)cnt_road1, (unsigned)cnt_road2);
            if (line2_show_cfg) {
                snprintf(l1, sizeof(l1), "R:%02u Y:%02u G:%02u", (unsigned)time_red, (unsigned)time_yellow, (unsigned)time_green);
            } else {
                format_env_line(l1, sizeof(l1));
            }
            break;

        case AUTO_YELLOW1_RED2:
            snprintf(l0, sizeof(l0), "AUTO Y1:%02u R2:%02u", (unsigned)cnt_road1, (unsigned)cnt_road2);
            if (line2_show_cfg) {
                snprintf(l1, sizeof(l1), "R:%02u Y:%02u G:%02u", (unsigned)time_red, (unsigned)time_yellow, (unsigned)time_green);
            } else {
                format_env_line(l1, sizeof(l1));
            }
            break;

        case TUNE_RED:
        case TUNE_YELLOW:
        case TUNE_GREEN:
            if (status == TUNE_RED) {
                snprintf(l0, sizeof(l0), "M2 RED   : %02us", (unsigned)temp_red);
            } else if (status == TUNE_YELLOW) {
                snprintf(l0, sizeof(l0), "M3 YELLOW: %02us", (unsigned)temp_yellow);
            } else {
                snprintf(l0, sizeof(l0), "M4 GREEN : %02us", (unsigned)temp_green);
            }

            if (tune_msg == TUNE_MSG_SAVED) {
                snprintf(l1, sizeof(l1), "SAVED OK!");
            } else if (tune_msg == TUNE_MSG_ERROR) {
                snprintf(l1, sizeof(l1), "ERR: R != G+Y");
            } else {
                snprintf(l1, sizeof(l1), "R:%02u Y:%02u G:%02u",
                         (unsigned)temp_red, (unsigned)temp_yellow, (unsigned)temp_green);
            }
            break;

        case MAN_RED1_GREEN2:
            snprintf(l0, sizeof(l0), "M5 MAN: R1 - G2");
            format_env_line(l1, sizeof(l1));
            break;
        case MAN_RED1_YELLOW2:
            snprintf(l0, sizeof(l0), "M5 MAN: R1 - Y2");
            format_env_line(l1, sizeof(l1));
            break;
        case MAN_GREEN1_RED2:
            snprintf(l0, sizeof(l0), "M5 MAN: G1 - R2");
            format_env_line(l1, sizeof(l1));
            break;
        case MAN_YELLOW1_RED2:
            snprintf(l0, sizeof(l0), "M5 MAN: Y1 - R2");
            format_env_line(l1, sizeof(l1));
            break;
        case MAN_ALL_RED:
            snprintf(l0, sizeof(l0), "M5 MAN: ALL RED");
            format_env_line(l1, sizeof(l1));
            break;

        default:
            snprintf(l0, sizeof(l0), "TRAFFIC LIGHT");
            format_env_line(l1, sizeof(l1));
            break;
    }

    lcd_print_line(0, l0);
    lcd_print_line(1, l1);
}
