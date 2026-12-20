#include "dbgscr.h"
#include "ru_text.h"
#include "cal.h"
#include "fmt.h"
#include "rowbuf.h"
#include "limits.h"
#include "cfg.h"
#include "sup.h"
#include "ports.h"

static const char *state_name(uint8_t s)
{
    switch (s) {
    case 0: return RU_IDLE;   case 1: return RU_PROBE; case 2: return RU_CHARGE; case 3: return RU_REST;
    case 4: return RU_DONE;   case 5: return RU_DISCHARGE; case 6: return RU_FAULT; default: return RU_WAIT;
    }
}

uint16_t dbg_vcc_mv(uint16_t bandgap)
{
    return bandgap ? (uint16_t)((1190UL * 4096UL + bandgap / 2) / bandgap) : 0;
}

dbg_view_t XD dbg_view;
static char XD rowbuf[DBG_COLS + 1];

const char *dbg_text(uint8_t page, uint8_t row)
{
    uint8_t k;
    rb_begin(rowbuf);

    if (row == 0) { rb_num(page, 0); rb_str("/"); rb_num(DBG_PAGES, 0); rb_ch(' '); }

    switch (page) {
    case 1:
        switch (row) {
        case 0: rb_str(RU_DIAG_POWER); break;
        case 1: rb_str(RU_REFERENCE_ADC); rb_num(dbg_view.bandgap, 4); rb_str(RU_COUNTS); break;
        case 2: rb_str("VCC "); rb_v3(dbg_vcc_mv(dbg_view.bandgap)); rb_str(RU_REF_119); break;
        case 3: rb_str(RU_INPUT_PREFIX); rb_num(dbg_view.adc[ADC_VIN], 4); rb_str("  "); rb_v3(cal_vin_mv(dbg_view.vin)); rb_str("V"); break;
        case 4: rb_str(RU_RAIL_PREFIX); rb_num(dbg_view.adc[ADC_RAIL], 4); rb_str("  "); rb_v3(cal_port_mv(dbg_view.rail)); rb_str("V"); break;
        case 5: rb_str(RU_RAIL_PWM); rb_num(dbg_view.rail_duty, 3); rb_str("/400"); break;
        case 6: rb_str(RU_THERM_ADC); rb_num(dbg_view.adc[0], 4); break;
        case 7: rb_str(RU_FAN_PIN); rb_str(dbg_view.fan ? RU_ON : RU_OFF); break;
        case 8: rb_str(RU_STRAP); rb_num(dbg_view.strap, 0); rb_str(RU_STACK); rb_num(dbg_view.stack, 0); break;
        case 9: rb_str(RU_UPTIME); rb_num(dbg_view.ms / 1000, 0); rb_str(RU_SECONDS); break;
        }
        break;
    case 2:
        switch (row) {
        case 0: rb_str(RU_VOLTAGE_CHECK); break;
        case 1: rb_str(RU_CHECK_COLUMNS); break;
        case 8: rb_str(dbg_view.run ? RU_STOP_TO_COMPARE : RU_COMPARE_DMM); break;
        case 9: rb_str(RU_HOLD_BACK); break;
        default: {
            static char XD lcd_voltage[8];
            uint16_t mv;
            k = (uint8_t)(row - 2);
            mv = cal_port_mv(dbg_view.v[k]);
            fmt_v2(lcd_voltage, mv);
            rb_str(RU_PORT_LETTER); rb_num(k + 1, 0);
            rb_pad(5); rb_str(lcd_voltage);
            rb_pad(12); rb_v3(mv); rb_ch('V');
            rb_pad(21); rb_num(dbg_view.adc[port_v_ch(k)], 4);
            break;
        }
        }
        break;
    case 3:
        switch (row) {
        case 0: rb_str(RU_PORT_CURRENT); break;
        case 7: rb_str(RU_COUNTS_TO_MA); break;
        case 8: rb_str(RU_PWM_RANGE); break;
        case 9: break;
        default:
            k = (uint8_t)(row - 1);
            rb_str(RU_PORT_LETTER); rb_num(k + 1, 0); rb_ch(' '); rb_num(dbg_view.adc[port_i_ch(k)], 3); rb_ch(' '); rb_num(cal_port_ma(dbg_view.i[k]), 4);
            rb_str(RU_PWM_SHORT); rb_num(dbg_view.duty[k], 3); rb_ch(' '); rb_str(state_name(dbg_view.state[k]));
            if (dbg_view.sw[k]) rb_str(RU_BLEED_SHORT);
        }
        break;
    case 4:
        switch (row) {
        case 0: rb_str(RU_STATUS); break;
        case 1: rb_str(RU_RUN_PREFIX); rb_num(dbg_view.run, 0); rb_str(RU_MODE_PREFIX); rb_num(settings.volt, 0); rb_ch(' '); rb_str(sup_volt_name(settings.volt)); break;
        case 2: rb_str(RU_SET_PREFIX); rb_num(settings.cur, 0); rb_str("  "); rb_num(cal_set_to_ma(settings.cur), 0); rb_str(RU_MA); break;
        case 3: rb_str(RU_TARGET_PREFIX); rb_num(sup_target(settings.volt), 0); rb_str(RU_RAIL_SET); rb_num(sup_setpoint(settings.volt), 0); break;
        case 4: rb_str(RU_STOP_PREFIX); rb_num(dbg_view.stop, 0); rb_str(RU_ALARM_PREFIX); rb_num(dbg_view.alarm, 0); rb_str(RU_HOLD_PREFIX); rb_num(dbg_view.rail_hold, 0); break;
        case 5: rb_str(RU_STRAP); rb_num(dbg_view.strap, 0); rb_str(RU_FAN_PREFIX); rb_num(dbg_view.fan, 0); break;
        case 6: rb_str(RU_PORT_STATE); for (k = 0; k < NPORTS; k++) rb_num(dbg_view.state[k], 0); break;
        case 7: rb_str(RU_PORT_SWITCH); for (k = 0; k < NPORTS; k++) rb_num(dbg_view.sw[k], 0); break;
        case 8: rb_str("USB "); rb_str(dbg_view.usb ? RU_USB_CONNECTED : RU_USB_NO_HOST); break;
        }
        break;
    case 6:
        switch (row) {
        case 0: rb_str(RU_LIMITS); break;
        case 1: rb_str(RU_EST_IN); rb_num(lim_out.est_ma, 5); rb_str(RU_MA_SPACE); break;
        case 2: rb_str(RU_MAX_IN_PREFIX); if (lim_cfg.ilim) { rb_d1(lim_cfg.ilim); rb_str("A"); } else rb_str(RU_OFF); break;
        case 3: rb_str(RU_MIN_IN_PREFIX); if (lim_cfg.vmin) { rb_v3(VMIN_MV(lim_cfg.vmin)); rb_str(lim_cfg.vcut ? RU_V_STOP : RU_V_LIMIT); } else rb_str(RU_OFF); break;
        case 4: rb_str(RU_PRIORITY_PREFIX); rb_str(lim_mode_name(lim_cfg.mode)); break;
        case 5: rb_str(RU_BUDGET); if (lim_out.budget >= LIM_P_BIG) rb_str(RU_NONE); else { rb_d1(lim_out.budget); rb_str(RU_WATT); } break;
        case 6: rb_str(RU_PORTS_MAX); if (lim_out.bcnt) { rb_num(cal_port_ma(lim_out.bcnt), 0); rb_str(RU_MA_SPACE); } else rb_str(RU_NONE); break;
        case 7:
            rb_str(RU_HELD);
            for (k = 0; k < NPORTS; k++) { rb_ch(dbg_view.held[k] == 2 ? 'W' : dbg_view.held[k] ? 'H' : '-'); rb_ch(' '); }
            break;
        case 8: rb_str(RU_TRIP); rb_num(dbg_view.stop == STOP_VLIM, 0); break;
        case 9: rb_str(RU_HELD_KEYS); break;
        }
        break;
    default:                                                      /* page 5 */
        if (row == 0) { rb_str(RU_RAW_ADC); break; }
        if (row <= 6) {
            uint8_t c, first = (uint8_t)((row - 1) * 3);
            for (c = 0; c < 3; c++) {
                k = (uint8_t)(first + c);
                if (k >= NADC) break;
                rb_str("A"); rb_num(k, 0); rb_ch(':'); rb_num(dbg_view.adc[k], 4); rb_ch(' ');
            }
        } else if (row == 7) { rb_str(RU_ADC_MAP_1); }
        else if (row == 8) { rb_str(RU_ADC_MAP_2); }
        break;
    }
    return rb_end();
}
