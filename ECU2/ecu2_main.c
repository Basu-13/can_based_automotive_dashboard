#include "ecu2_sensor.h"
#include "adc.h"
#include "can.h"
#include "msg_id.h"
#include "uart.h"
#include "matrix_keypad.h"

/*----------------------------------------------------------
 * Function : print_rpm()
 * Purpose  : Converts RPM value into ASCII format and
 *            displays it through UART.
 *---------------------------------------------------------*/
void print_rpm(uint16_t data)
{
    /* Limit RPM to maximum 8000 */
    if (data >= 8000U)
        data = 8000U;

    unsigned char rpm[5];

    /* Convert RPM digits into ASCII characters */
    rpm[0] = (unsigned char)((data / 1000u) % 10u + '0');
    rpm[1] = (unsigned char)((data / 100u)  % 10u + '0');
    rpm[2] = (unsigned char)((data / 10u)   % 10u + '0');
    rpm[3] = (unsigned char)((data / 1u)    % 10u + '0');
    rpm[4] = '\0';

    /* Display RPM through UART */
    puts("RPM = ");
    puts((const char *)rpm);
    puts("\n\r");
}

/*----------------------------------------------------------
 * Function : print_temp()
 * Purpose  : Converts temperature into ASCII format
 *            and displays it through UART.
 *---------------------------------------------------------*/
void print_temp(uint16_t data)
{
    /* Limit temperature to 99°C */
    if (data >= 99U)
        data = 99U;

    unsigned char temp[3];

    /* Convert temperature digits into ASCII */
    temp[0] = (unsigned char)((data / 10u) % 10u + '0');
    temp[1] = (unsigned char)( data % 10u         + '0');
    temp[2] = '\0';

    /* Display temperature through UART */
    puts("TEMP = ");
    puts((const char *)temp);
    puts(" C\n\r");
}

/*----------------------------------------------------------
 * Function : init_config()
 * Purpose  : Initializes all ECU2 peripherals.
 *---------------------------------------------------------*/
void init_config(void)
{
    /* Initialize ADC module */
    init_adc();

    /* Initialize CAN module */
    init_can();

    /* Initialize Digital Keypad */
    init_digital_keypad();

    /* Initialize Matrix Keypad */
    init_matrix_keypad();

    /* Restore ADC configuration */
    ADCON1 = 0x0D;

    /* Configure RB4-RB7 as outputs for indicators */
    TRISB = TRISB & 0x0F;

    /* Turn OFF all indicators */
    PORTB = PORTB & 0x0F;

    /* Initialize UART */
    init_uart();

    /* Display startup message */
    puts("ECU2 READY\n\r");
}

/*----------------------------------------------------------
 * Function : main()
 * Purpose  : Reads RPM, temperature, indicator status,
 *            displays values through UART and transmits
 *            them through CAN.
 *---------------------------------------------------------*/
int main(void)
{
    /* Initialize peripherals */
    init_config();

    uint16_t rpm_value;
    uint16_t temp_value;

    /* Current indicator status */
    IndicatorStatus indicator_value = e_ind_off;

    /* Previous indicator status */
    IndicatorStatus pre_value = e_ind_off;

    while (1)
    {
        /*------------------------------------------
         * RPM Monitoring
         *-----------------------------------------*/

        /* Read RPM sensor value */
        rpm_value = get_rpm();

        /* Display RPM through UART */
        print_rpm(rpm_value);

        /* Send RPM over CAN
         * Transmitted range: 0 - 8
         */
        uint8_t rpm_data[1];

        rpm_data[0] = (uint8_t)(rpm_value / 1000U);

        can_transmit(RPM_MSG_ID, rpm_data, 1);

        __delay_ms(50);

        /*------------------------------------------
         * Engine Temperature Monitoring
         *-----------------------------------------*/

        /* Read engine temperature */
        temp_value = get_engine_temp();

        /* Display temperature through UART */
        print_temp(temp_value);

        /* Send temperature through CAN */
        uint8_t temp_data[1];

        temp_data[0] = (uint8_t)temp_value;

        can_transmit(ENG_TEMP_MSG_ID, temp_data, 1);

        __delay_ms(50);

        /*------------------------------------------
         * Indicator Monitoring
         *-----------------------------------------*/

        /* Read indicator switch status */
        indicator_value = process_indicator();

        puts("Indicator = ");

        switch (indicator_value)
        {
            case e_ind_off:
                puts("INDICATOR IS OFF\n\r");
                break;

            case e_ind_left:
                puts("LEFT ===>\n\r");
                break;

            case e_ind_right:
                puts("<===RIGHT\n\r");
                break;

            case e_ind_both:
                puts("<===BOTH ON===>\n\r");
                break;

            default:
                break;
        }

        /*------------------------------------------
         * CAN Transmission for Indicator
         * Only when state changes
         *-----------------------------------------*/
        if (indicator_value != pre_value)
        {
            uint8_t indicator_data[1];

            indicator_data[0] =
                    (uint8_t)indicator_value;

            can_transmit(INDICATOR_MSG_ID,
                         indicator_data,
                         1);

            __delay_ms(50);

            /* Update previous indicator state */
            pre_value = indicator_value;
        }
    }

    return 0;
}