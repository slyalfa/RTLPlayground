#ifndef _MACHINE_H_
#define _MACHINE_H_

#include <stdint.h>

#define MACHINE_STR_HELPER(x)  #x
#define MACHINE_STR(x) MACHINE_STR_HELPER(x)

#ifndef MACHINE_PCB_NAME
#define MACHINE_PCB_NAME unknown
#endif
#define MACHINE_PCB_INFO MACHINE_STR(MACHINE_PCB_NAME)

// MDI pair polarity of the four internal PHYs, one argument per PHY (port 1
// first). An invalid argument is caught at compile time the same way I2CBUS()
// does it.
//
// A board that does not care leaves the field at zero, which means "not
// overridden" and keeps the reset default. The bit cannot simply default to
// MDI_DEFAULT in MACHINE_COMMON_SETTING because SDCC rejects a board that
// overrides an already specified initializer (error 203).
#define MDI_DEFAULT  0x0c
#define MDI_CFG_SET  0x10
#define MDI_STRAIGHT 0
#define MDI_SWAPPED  1
#define MDI_CFG_VALID(p) (0 * sizeof(char[((p) == MDI_STRAIGHT || (p) == MDI_SWAPPED) ? 1 : 0]))
#define MDI_CFG(p1, p2, p3, p4) \
	((uint8_t)(MDI_CFG_SET | (p1) | ((p2) << 1) | ((p3) << 2) | ((p4) << 3) | \
		   MDI_CFG_VALID(p1) | MDI_CFG_VALID(p2) | MDI_CFG_VALID(p3) | MDI_CFG_VALID(p4)))
// Register value to write: the configured polarity, or the reset default.
#define MDI_CFG_VALUE(cfg) ((cfg) ? (uint8_t)((cfg) & 0x0f) : MDI_DEFAULT)


// rtl8261_sds_inv flags, the RTL8261BE datasheet names
#define RTL8261_HSO_INV 0x80	// PHY to switch
#define RTL8261_HSI_INV 0x40	// switch to PHY

#ifndef MACHINE_CHIPSET
	#include "machine/default_machine.h"
#endif

/* Settings of the PCB that every source file needs, machine/pcb/<PCB>.h if
 * the PCB has one (the Makefile passes its path) */
#ifdef MACHINE_PCB_HEADER
#include MACHINE_PCB_HEADER
#endif

#define RTL8370 0x70
#define RTL8372 0x72
#define RTL8373 0x73

#ifndef MACHINE_CHIPSET
#error "MACHINE_CHIPSET shall be defined by the selected PCB source or build"
#endif

#ifndef MACHINE_MIN_PORT
#if MACHINE_CHIPSET == RTL8372
#define MACHINE_MIN_PORT 3
#else
#define MACHINE_MIN_PORT 0
#endif
#endif

#ifndef MACHINE_MAX_PORT
#if MACHINE_CHIPSET == RTL8370
#define MACHINE_MAX_PORT 7
#else
#define MACHINE_MAX_PORT 8
#endif
#endif

/* machine.port_xled entry: LED pin n, so that 0 can mean no LED */
#define XLED(n)		((n) + 1)

#define MACHINE_PORT_VALID(p) \
	((uint8_t)((p) - MACHINE_MIN_PORT) <= (MACHINE_MAX_PORT - MACHINE_MIN_PORT))

/* Highest front-panel port number. A two-chip board (REM-8x) numbers the
 * ports of both chips as one switch, so each chip's numbers go up to 12. */
#ifndef MACHINE_PHYS_PORTS
#define MACHINE_PHYS_PORTS 9
#endif

// auto derive SOC_FAMILY
#define RTL836X 6
#define RTL837X 7

#ifdef SOC_FAMILY
#error "SOC_FAMILY can not be manually defined, shall be auto derived"
#endif
#if (MACHINE_CHIPSET == RTL8372) || (MACHINE_CHIPSET == RTL8373)
#define SOC_FAMILY RTL837X
#elif (MACHINE_CHIPSET == RTL8370 )
#define SOC_FAMILY RTL836X
#else
#error "Unsupported MACHINE_CHIPSET is specified!"
#endif

#define LED_27 1
// SYSTEM LED
#define LED_28_SYS 2
#define LED_29 4

struct high_leds {
	// Defines MUX and LED enabling for pins 27-29
	uint8_t mux : 3;
	uint8_t enable : 3;
	uint8_t reserved : 2;
};

/*
 * One SerDes register override from the board file, written inside sds_config()
 * after its built-in values whenever the SerDes is set up in the given mode.
 * Use SDS_TUNE(); entries not given in the board file are zero = unused, so the
 * built-in defaults apply.
 */
struct sds_reg {
	uint8_t mode;	// SDS_* mode this applies to, 0 = unused entry
	uint8_t page;
	uint8_t reg;
	uint16_t val;
};
#define SFP_TUNE_MAX	4
#define SDS_TUNE(m, p, r, v)	{ .mode = (m), .page = (p), .reg = (r), .val = (v) }

struct sfp_port
{
	uint8_t pin_detect; // gpio number 0-63, 0xFF = don't have it?
	uint8_t pin_los; // gpio number 0-63, 0xFF = don't have it?
	uint8_t pin_tx_disable; // gpio number 0-63, 0xFF = not present
	uint8_t sds;
	uint8_t i2c;
	// 0: normal SFP cage, the SerDes is configured from the module EEPROM on insertion.
	// Otherwise an SDS_* mode (e.g. SDS_10GR): the slot is hardwired to a device with
	// no EEPROM. The SerDes is set to this mode at boot and module detection is skipped.
	uint8_t fixed_mode;
	// Optional per-slot SerDes overrides, e.g. to lower the drive on short traces:
	// .sfp_port[0].tune = { SDS_TUNE(SDS_10GR, 0x2e, 0x15, 0xf2c1) },
	struct sds_reg tune[SFP_TUNE_MAX];
};

struct machine {
	char machine_name[30];
	uint8_t isRTL8373;
	uint8_t n_sfp;
	uint8_t n_10g;
	uint8_t log_to_phys_port[9];
	uint8_t phys_to_log_port[MACHINE_PHYS_PORTS]; // Starts at 0 for port 1, 0 = not ours if log_to_phys_port disagrees
	uint8_t is_sfp[9];  // 0 for non-SFP ports 1 or 2 for the I2C port number
	// sfp_port[0] is the first SFP-port from the left on the device, sfp_port[1] the next if present 
	struct sfp_port sfp_port[2];
	uint8_t reset_pin;
	struct high_leds high_leds;
	// Defines which led-set (0-3) will be used for given logical port
	// led-set is physical group of LEDs that can be configured to show different port status combinations (see port_led_set below)
	uint8_t port_led_set[9];
	// A spare LED per port that the firmware switches (PoE power, `portled`):
	// its LED pin per logical port as XLED(pin), 0 for none; see port_xled_set()
	uint8_t port_xled[9];
	// Defines led-set configuration, applied to all ports using particular led-set
	// Each led-set can have 4 different hardware LED configurations. Which one should be used, depends how LED is wired on the board
	// See stock RTL837X_REG_LED3_2_SETx and RTL837X_REG_LED1_0_SETx registers for reference configuration
	uint32_t led_sets[4][4];
	uint8_t led_mux_custom;
	uint8_t led_mux[28];
	uint32_t mac_flash_offset;
	// Read the flash with single-IO (CMD_FREAD) instead of DIO for MMIO/code
	// fetch. Set for boards whose flash chip is not usable in DIO mode, which
	// shows up as a board that does not boot at all, garbled console output or
	// random resets. Costs management-plane speed only, the ASIC keeps
	// forwarding in hardware.
	uint8_t flash_sio;
	// I2C bus to a second RTL837x on the same board (e.g. REM-8x), wired to that
	// chip's slave interface strapped for I2C. Built with I2CBUS(sda, scl); only
	// used when peer_i2c_addr (7-bit, normally 0x5c) is non-zero.
	uint8_t peer_i2c;
	uint8_t peer_i2c_addr;
	// Set on the managed chip of such a pair: answer commands from the peer
	// through the mailbox in the meter-rate table, see peer.c
	uint8_t peer_mailbox;
	// The hardwired link between the pair (set on both chips): our physical
	// port and the peer's; STP gives it the lowest path cost
	uint8_t peer_link;
	uint8_t peer_link_remote;
	// Copper PHY MDI pair polarity, built with MDI_CFG(). Zero means "not
	// overridden" and keeps the reset default, which every board without
	// mirrored pairs relies on.
	uint8_t mdi_cfg;
	// RTL8261BE SerDes lane polarity (MMD30 0xc1) per board, 0 = no inversion
	uint8_t rtl8261_sds_inv;
};

struct machine_runtime
{
	uint8_t isRTL8373 : 1;
	uint8_t isN : 1;
};

void machine_custom_init(void) __banked;

#endif
