#ifndef INC_TRAFFIC_LIGHT_H_
#define INC_TRAFFIC_LIGHT_H_

#include <stdint.h>

typedef enum {
    TL_OFF = 0,
    TL_RED,
    TL_AMBER,
    TL_GREEN
} TrafficColor_t;

/* 2-bit module combinations (adjust after Step 3.2 hardware verification) */
#define TL_OFF_A    0
#define TL_OFF_B    0

#define TL_RED_A    1
#define TL_RED_B    1

#define TL_GREEN_A  1
#define TL_GREEN_B  0

#define TL_AMBER_A  0
#define TL_AMBER_B  1

void traffic_set(uint8_t road, TrafficColor_t color);
void traffic_set_both(TrafficColor_t road1, TrafficColor_t road2);

#endif /* INC_TRAFFIC_LIGHT_H_ */
