#include "fsm_manual.h"
#include "global.h"
#include "button.h"
#include "traffic_light.h"

void fsm_manual_run(void) {
    if (status == MAN_INIT) {
        clearAllButtonFlags();
        traffic_set_both(TL_RED, TL_GREEN);
        status = MAN_RED1_GREEN2;
        return;
    }

    if (status < MAN_RED1_GREEN2 || status > MAN_ALL_RED) {
        return;
    }

    if (isButtonPressed(BTN_MODE) || isButtonPressed(BTN_CONF)) {
        status = AUTO_INIT;
        return;
    }

    if (isButtonPressed(BTN_DEC)) {
        traffic_set_both(TL_RED, TL_RED);
        status = MAN_ALL_RED;
        return;
    }

    if (isButtonPressed(BTN_INC)) {
        switch (status) {
            case MAN_RED1_GREEN2:
                traffic_set_both(TL_RED, TL_AMBER);
                status = MAN_RED1_YELLOW2;
                break;
            case MAN_RED1_YELLOW2:
                traffic_set_both(TL_GREEN, TL_RED);
                status = MAN_GREEN1_RED2;
                break;
            case MAN_GREEN1_RED2:
                traffic_set_both(TL_AMBER, TL_RED);
                status = MAN_YELLOW1_RED2;
                break;
            case MAN_YELLOW1_RED2:
            case MAN_ALL_RED:
            default:
                traffic_set_both(TL_RED, TL_GREEN);
                status = MAN_RED1_GREEN2;
                break;
        }
    }
}
