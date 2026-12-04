#ifndef INC_DHT20_H_
#define INC_DHT20_H_

#include <stdint.h>

#define DHT20_I2C_ADDR (0x38U << 1)

void     dht20_init(void);
void     dht20_trigger_task(void);
int16_t  dht20_get_temp_x10(void);
uint16_t dht20_get_hum_x10(void);
uint8_t  dht20_is_valid(void);

#endif /* INC_DHT20_H_ */
