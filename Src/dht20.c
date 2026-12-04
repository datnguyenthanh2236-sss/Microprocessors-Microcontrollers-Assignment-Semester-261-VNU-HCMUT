#include "dht20.h"
#include "scheduler.h"
#include "main.h"

extern I2C_HandleTypeDef hi2c1;

static int16_t  temp_x10   = 0;
static uint16_t hum_x10    = 0;
static uint8_t  data_valid = 0;
static uint8_t  measuring  = 0;

static void dht20_reset_reg(uint8_t reg) {
    uint8_t cmd[3] = {reg, 0x00, 0x00};
    uint8_t buf[3] = {0};

    HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, cmd, 3, 20);
    HAL_Delay(5);
    HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, buf, 3, 20);
    HAL_Delay(10);

    cmd[0] = (uint8_t)(0xB0U | reg);
    cmd[1] = buf[1];
    cmd[2] = buf[2];
    HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, cmd, 3, 20);
}

void dht20_init(void) {
    HAL_Delay(100);
    uint8_t status_cmd = 0x71;
    uint8_t status_byte = 0;

    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, &status_cmd, 1, 20) != HAL_OK) {
        return;
    }
    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, &status_byte, 1, 20) != HAL_OK) {
        return;
    }
    if ((status_byte & 0x18U) != 0x18U) {
        dht20_reset_reg(0x1B);
        dht20_reset_reg(0x1C);
        dht20_reset_reg(0x1E);
    }
}

static void dht20_read_oneshot(void) {
    uint8_t buf[7] = {0};
    measuring = 0;

    if (HAL_I2C_Master_Receive(&hi2c1, DHT20_I2C_ADDR, buf, 7, 20) != HAL_OK) {
        return;
    }
    if (buf[0] & 0x80U) {
        return;
    }

    uint32_t raw_hum  = ((uint32_t)buf[1] << 12) | ((uint32_t)buf[2] << 4) | (buf[3] >> 4);
    uint32_t raw_temp = ((uint32_t)(buf[3] & 0x0FU) << 16) | ((uint32_t)buf[4] << 8) | buf[5];

    hum_x10    = (uint16_t)((raw_hum * 1000U) >> 20);
    temp_x10   = (int16_t)(((int32_t)((raw_temp * 2000U) >> 20)) - 500);
    data_valid = 1;
}

void dht20_trigger_task(void) {
    if (measuring) return;

    uint8_t cmd[3] = {0xAC, 0x33, 0x00};
    if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_I2C_ADDR, cmd, 3, 20) == HAL_OK) {
        measuring = 1;
        SCH_Add_Task(dht20_read_oneshot, (100U / SCH_TICK_MS), 0);
    }
}

int16_t  dht20_get_temp_x10(void) { return temp_x10; }
uint16_t dht20_get_hum_x10(void)  { return hum_x10; }
uint8_t  dht20_is_valid(void)     { return data_valid; }
