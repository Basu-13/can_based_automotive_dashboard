#include "ecu2_sensor.h"
#include "adc.h"
#include "can.h"
#include "msg_id.h"
#include "uart.h"

/* Stores latest ADC reading from RPM sensor */
static uint16_t adc_value_rpm = 0U;

/* Stores latest ADC reading from temperature sensor */
static uint16_t adc_value_temp = 0U;

/* Stores current indicator status */
static IndicatorStatus indicator_value = e_ind_off;

/* Stores keypad switch input */
static unsigned char key;

/*----------------------------------------------------------
 * Function : get_rpm()
 * Purpose  : Reads RPM sensor value from ADC Channel 4
 *            and converts it to RPM (0 - 8000 RPM).
 * Return   : Current engine RPM.
 *---------------------------------------------------------*/
uint16_t get_rpm(void)
{
    /* Read ADC value from RPM sensor */
    adc_value_rpm = read_adc(CHANNEL4);

    /* Limit ADC value to valid 10-bit range */
    if (adc_value_rpm > 1023U)
    {
        adc_value_rpm = 1023U;
    }

    /* Scale ADC reading to RPM range */
    unsigned long output = (unsigned long)adc_value_rpm * 8000UL;

    uint16_t rpm = (uint16_t)(output / 1023UL);

    return rpm;
}

/*----------------------------------------------------------
 * Function : get_engine_temp()
 * Purpose  : Reads LM35 sensor value from ADC Channel 6
 *            and converts it to temperature in °C.
 * Return   : Engine Temperature.
 *---------------------------------------------------------*/
uint16_t get_engine_temp(void)
{
    uint32_t voltage_mv;
    uint16_t temp_c;

    /* Read ADC value from LM35 sensor */
    adc_value_temp = read_adc(CHANNEL6);

    /*
     * LM35 Characteristics:
     * 10mV output per 1°C
     *
     * ADC Reference Voltage = 5V
     * voltage_mv = (adc × 5000) / 1024
     */
    voltage_mv = ((uint32_t)adc_value_temp * 5000U) / 1024U;

    /* Convert voltage into temperature */
    temp_c = (uint16_t)(voltage_mv / 10U);

    /* Limit temperature to 99°C */
    if (temp_c >= 99U)
    {
        temp_c = 99U;
    }

    return temp_c;
}

/*----------------------------------------------------------
 * Function : process_indicator()
 * Purpose  : Reads keypad switches and controls
 *            vehicle indicators.
 * Return   : Current indicator status.
 *---------------------------------------------------------*/
IndicatorStatus process_indicator(void)
{
    /* Use LEVEL detection to continuously monitor switch */
    key = read_digital_keypad(LEVEL);

    /* SWITCH1 : Left Indicator */
    if (key == SWITCH1)
    {
        indicator_value = e_ind_left;

        /* Turn ON RB4 and RB5 */
        PORTB = (PORTB & 0x0F) | 0x30;
    }

    /* SWITCH2 : Right Indicator */
    else if (key == SWITCH2)
    {
        indicator_value = e_ind_right;

        /* Turn ON RB6 and RB7 */
        PORTB = (PORTB & 0x0F) | 0xC0;
    }

    /* SWITCH3 : Hazard Indicator */
    else if (key == SWITCH3)
    {
        indicator_value = e_ind_both;

        /* Turn ON RB4, RB5, RB6 and RB7 */
        PORTB = PORTB | 0xF0;
    }

    /* SWITCH4 : Indicator OFF */
    else if (key == SWITCH4)
    {
        indicator_value = e_ind_off;

        /* Turn OFF RB4, RB5, RB6 and RB7 */
        PORTB = PORTB & 0x0F;
    }

    return indicator_value;
}