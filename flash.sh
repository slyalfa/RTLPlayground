#!/bin/bash
# usage: ./flash.sh low|high|both  (both: High, then Low)
#
# The ESP32 passthrough (REMs-8x_serial_passthru) starts its serprog flasher on
#   CTL-P (DLE, 0x10) for the Low switch, CTL-X (0x18) for the High switch.
# The High switch's flash has longer traces and needs a slower SPI clock.
# Each switch gets the image built for it: output/rtlplayground.bin only points
# at whichever board was built last, so it is not used here.
#
#maybee use a CRL-P DLE (data link escape)
#to enter flash mode
#flashmode needs a timeout
#
#screen /dev/ttyUSB0 115200
set -e

cd "$(dirname "$0")"
# The passthru ESP32's USB port moves around: TTY overrides, otherwise
# rem8x-ports.py from the REMs-8x repo (REM8X_PORTS) finds it.
PORTS_TOOL=${REM8X_PORTS:-/hd/ai/REMs-8x/tools/rem8x-ports.py}
if [ -z "$TTY" ]; then
	if [ -x "$PORTS_TOOL" ]; then
		TTY=$("$PORTS_TOOL" esp-a)
	else
		TTY=/dev/ttyUSB0
	fi
fi
echo "Passthru on $TTY"

# Flash one switch: low or high
flash_one() {
	case "$1" in
	low)	KEY='\x10'; MACHINE=REMS_8X_LOW_V0_0_0; SPISPEED=30M ;;
	high)	KEY='\x18'; MACHINE=REMS_8X_HIGH_V0_0_0; SPISPEED=20M ;;	# longer flash traces
	esac

	IMG=$(ls -t output/$MACHINE/rtlplayground-*-$MACHINE.bin 2>/dev/null | head -1)
	if [ -z "$IMG" ]; then
		echo "No image for $MACHINE, run: make MACHINE=$MACHINE"
		exit 1
	fi
	echo "Flashing $1 switch with $IMG"

	stty -F $TTY 115200 ; sleep 1 ; echo -ne "$KEY" > $TTY
	cp "$IMG" output/paded.bin
	truncate -s 2097152 output/paded.bin
	flashprog -p serprog:dev=$TTY:3000000,spispeed=$SPISPEED --progress --layout rom.layout --image normal -N -w output/paded.bin
}

# The ESP32 stays in its flasher after a flash and restarts when the port is
# opened again: wait for its banner before it can take the next key
wait_esp32() {
	echo "Waiting for the ESP32 to restart"
	stty -F $TTY 115200
	if ! timeout 10 grep -q -m1 "Booting" < $TTY; then
		echo "No ESP32 banner seen, going on after a pause"
		sleep 3
	fi
	sleep 1
}

case "$1" in
low|high)
	flash_one "$1" ;;
both)
	flash_one high	# High first: flashing Low resets both switches anyway
	wait_esp32
	flash_one low ;;
*)	echo "usage: $0 low|high|both"; exit 1 ;;
esac
screen $TTY 115200
