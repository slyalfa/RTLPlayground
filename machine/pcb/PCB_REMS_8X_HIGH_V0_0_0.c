#define MACHINE_CHIPSET RTL8372
/* High switch of the REM-8x board: same pinout as the Low switch, but SDS 1
 * (port 12) is the hardwired backplane and SDS 0 (port 10) a real SFP+ cage. */
#include "machine_defs.h"
__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
       // .machine_name = "Thirdwave REMs",
       // .isRTL8373 = 0,
       // .min_port = 3,
       // .max_port = 8,
        /* Numbered as one switch with the Low chip: copper 1-8, SFP+ 9-10,
         * the backplane 11-12. Ours: copper 5-8 (port 5 is logical 6, 6 is
         * 4, 7 is 5, 8 is 7), SFP+ 10, backplane 12 */
        .log_to_phys_port = {NOP, NOP, NOP, 10, 6, 7, 5, 8, 12},

        /* SFP+ cage (10) on SDS 0 (UTX_1); MOD_ABS on GPIO38_B via SH1804
         * (sheet 18), low while a module is in */
        .sds_settings[0].usage = SDS_SFP,
        .sds_settings[0].sds_settings_t.sfp.pin_detect = GPIO38,
        .sds_settings[0].sds_settings_t.sfp.pin_los = GPIO_NA,
        .sds_settings[0].sds_settings_t.sfp.pin_tx_disable = GPIO_NA,
        // gpio39 == MSDA4
        .sds_settings[0].sds_settings_t.sfp.i2c = I2CBUS( GPIO39_I2C_SDA4, GPIO40_I2C_SCL3_MDC1 ),

        /* Backplane (12) on SDS 1 (UTX_0): hardwired 10G link to the Low
         * chip's SDS 0 (sheet 18), no cage/EEPROM. No 2e/15 tune needed: the
         * earlier flapping was supply noise on +0.95_IND_B (fixed by 10uF
         * instead of 1uF after the ferrite bead) */
        .sds_settings[1] = FIXED_LINK(SDS_10GBASER),

        .reset_pin = GPIO_NA,
        /* Managed by the Low chip over I2C (our slave interface, pins 134/136,
         * strapped for I2C at 0x5c): run its commands, see peer.c */
        .peer_mailbox = 1,
        /* The hardwired 10G backplane: our port 12 (SDS1) to Low's port 11 */
        .peer_link = 12,
        .peer_link_remote = 11,

        /* The system LED (D1206) on LED pin 28: the main loop blinks it as a
         * heartbeat, see sys_led_heartbeat() */
        .high_leds = {
                .mux = LED_28_SYS,
                .enable = LED_28_SYS
        },
        .port_led_set = { 0, 0, 0, 1, 0, 0, 0, 0, 1},
        /* Spare LEDs, lit while the port delivers PoE: port 6 D1215 (LED_6),
         * port 7 D1202 (LED_4), port 5 D1213 (LED_3); port 8 goes to the
         * on-board ESP32, without PoE */
        .port_xled = { 0, 0, 0, 0, XLED(6), XLED(4), XLED(3), 0, 0 },
        .led_sets = {
                {       /* Set 0 for RJ45 connectors */

                        /* LED0 */
                        LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT | LEDS_10G,

                        /* LED1 */
                        LEDS_2G5 | LEDS_LINK | LEDS_10G,

                        /* LED2 */
                        LEDS_1G | LEDS_LINK,

                        /* LED3 */
                        0
                },
                {       /* Set 1 for SFP+ connectors */

                        /* LED0 LED24_port8 LED9_port3  */
                        LEDS_2G5 | LEDS_1G | LEDS_100M | LEDS_10M | LEDS_LINK | LEDS_ACT | LEDS_10G,

                        /* LED1 LED25_port8 LED10_port3*/
                        LEDS_2G5 | LEDS_LINK | LEDS_10G,

                        /* LED2 */
                        0,

                        /* LED3 */
                       0
                },
        },
};

