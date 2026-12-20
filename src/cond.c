#include "cond.h"
#include "ru_text.h"
#include "ui.h"
#include "theme.h"
#include "hal.h"
#include "adc.h"
#include "cal.h"
#include "cfg.h"
#include "fmt.h"
#include "sup.h"
#include "dbgscr.h"

static char XD v1[8], v2[8];                          /* the numbers of the screen, in volts */
static uint16_t XD t1, t2;                            /* the self-test's last two readings */
static uint8_t XD shown, tick;                        /* the condition on the display (0 = none); the quarter second its number was drawn in */

void cond_test_readings(uint16_t first, uint16_t second) { t1 = first; t2 = second; }

static void numbers(uint8_t c)
{
    switch (c) {
    case SF_VCC_HIGH: case STOP_VCC: fmt_v2(v1, dbg_vcc_mv(adc_get(ADC_BANDGAP))); break;
    case STOP_VIN:                   fmt_vin(v1, cal_vin_mv(adc_get(ADC_VIN))); break;
    case SF_RAIL_OVER:               fmt_v2(v1, cal_port_mv(adc_raw(ADC_RAIL))); break;
    case SF_TEST: case C_TESTING:    fmt_v2(v1, cal_port_mv(t1)); fmt_v2(v2, cal_port_mv(t2)); break;
    default:                         fmt_v2(v1, cal_port_mv(adc_get(ADC_RAIL))); break;
    }
}

static void draw(uint8_t c)
{
    numbers(c);
    switch (c) {
    case SF_VCC_HIGH:  ui_message(R_BAD, RU_VCC_HIGH, RU_OVER_5, v1, 0); break;
    case SF_RAIL_OVER: ui_message(R_BAD, RU_RAIL_HIGH, RU_ADC_FULL, v1, 0); break;
    case SF_NO_RAIL:   ui_message(R_BAD, RU_NO_RAIL, RU_NO_RAIL_REBOOT, v1, 0); break;
    case SF_TEST:      ui_message(R_BAD, RU_RAIL_TEST_FAIL, RU_REBOOT, v1, v2); break;
    case STOP_VIN:     ui_message(R_WAIT, RU_INPUT_LOW, settings.usb_off ? RU_USE_XT60 : RU_CHECK_SUPPLY, v1, 0); break;
    case STOP_VCC:     ui_message(R_WAIT, RU_VCC_LOW, RU_OTHER_SUPPLY, v1, 0); break;
    case STOP_RAIL:    ui_message(R_WAIT, RU_RAIL_RANGE, RU_WAIT_RECOVER, v1, 0); break;
    case C_TESTING:    ui_message(R_WAIT, RU_RAIL_TEST, RU_RETRY_TEST, v1, v2); break;
    }
}

void cond_show(uint8_t c)
{
    uint8_t q = (uint8_t)(hal_ms() >> 8);
    if (shown != c) { draw(c); shown = c; }
    else if (c != C_TESTING && c != SF_TEST && q != tick) { tick = q; numbers(c); ui_message_big(v1); }     /* two numbers: they do not move */
}

void cond_forget(void) { shown = 0; }
uint8_t cond_shown(void) { return shown != 0; }
