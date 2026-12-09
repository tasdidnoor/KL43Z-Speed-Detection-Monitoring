# KL43Z Vehicle Speed Detection and Monitoring System

A lab-scale prototype of a speed-camera-style system built on the NXP FRDM-KL43Z (ARM Cortex-M0+). Two IR sensors act as start and stop gates, a timer measures the travel time between them, and the board computes the speed, compares it to a limit set by a potentiometer, and logs each "vehicle" over serial. A Bash script on the PC turns the log into a fines database.

<td align="center"><img src="hardware_setup.jpg" width="600"><br>Hardware Setup</td>

## How it works

1. A hand (the "vehicle") passes the **Start** sensor, which triggers a GPIO interrupt that starts the SysTick timer.
2. SysTick fires every 100 ms and counts intervals. The green LED toggles to show the timer is running.
3. The hand passes the **Stop** sensor, which triggers a second interrupt that stops the timer.
4. The firmware computes the speed from an assumed 10 m gap between sensors:
   `speed (km/h) = 1,728,000,000 / total timer ticks` (48 MHz clock)
5. The ADC reads the potentiometer, which is mapped to a speed limit of about 20 to 100 km/h.
6. The red LED turns on if the speed exceeds the limit.
7. The board prints `ID:Speed:SpeedLimit` over serial.
8. A terminal program saves the output to `SpeedLog.log`, and `fine_calc.sh` reads new lines every 10 seconds, computes the fine, and appends `ID:Speed:SpeedLimit:Fine` to `Database.txt`.

```
IR sensors + potentiometer
        |
   FRDM-KL43Z  --(serial over USB)-->  terminal (PuTTY / cat)  -->  SpeedLog.log
                                                                        |
                                                                    fine_calc.sh
                                                                        |
                                                                    Database.txt
```

## Hardware

- FRDM-KL43Z board
- 2 IR sensor modules
- 10 kOhm potentiometer and 1 kOhm resistor
- Breadboard, jumper wires, 3.3 V breadboard power supply module

| Signal | Pin |
|---|---|
| Start sensor OUT | PTD3 (J1 pin 6) |
| Stop sensor OUT | PTA4 (J1 pin 10) |
| Potentiometer wiper | PTB0 (J4 pin 2), ADC0 channel 8 |
| Green LED | PTD5 |
| Red LED | PTE31 |
| Common ground | J3 pin 14 to breadboard ground rail |

The sensors are powered at 3.3 V from the breadboard supply. The board is powered over USB, and the two grounds are tied together.

## Firmware concepts used

- Memory-mapped GPIO (clock gating, PCR, PDDR, PSOR/PCOR/PTOR)
- Falling-edge pin interrupts and ISRs for Ports A and C/D, with NVIC setup
- SysTick as a 100 ms periodic timer (reload value 4,799,999 at 48 MHz)
- 12-bit ADC in continuous mode with the alternate 3.3 V reference
- Integer-only speed and limit calculations (no floating point on the Cortex-M0+)
- Serial output with `PRINTF` over the OpenSDA virtual COM port

## Repository structure

```
firmware/
  ir_interrupts.c         two IR sensors toggling LEDs via interrupts
  systick_timer.c         adds the 100 ms SysTick timer
  adc.c                   adds ADC reading of the potentiometer
  speed_monitor.c          final firmware: speed, limit, red LED, serial log
scripts/
  fine_calc.sh             fine calculator and database updater
```

`speed_monitor.c` is the complete system, and the earlier files show how it was built up step by step.

## Build and flash

1. In MCUXpresso IDE, create a new project for the FRDM-KL43Z using the SDK.
2. Replace the generated `main` source file with `firmware/speed_monitor.c`.
3. Build, then debug to flash the board through the OpenSDA USB port.
4. Disconnect the IDE's terminal view, since only one program can hold the serial port.

## Logging and fines

Record the board's serial output (115200 baud, 8 data bits, no parity, 1 stop bit) into `SpeedLog.log`. PuTTY with "All session output" logging works. On Linux you can also do:

```bash
stty -F /dev/ttyACM0 115200 raw
cat /dev/ttyACM0 | tee SpeedLog.log
```

Then, in the same folder:

```bash
chmod +x fine_calc.sh
./fine_calc.sh
```

The script appends new records to `Database.txt`, using the speed difference `dv = speed - limit`:

| dv (km/h) | Fine |
|---|---|
| below 10 | 0 |
| 10 to 19 | 50 |
| 20 to 29 | 100 |
| 30 or more | 100 + 10 x (dv - 30) |

Example `Database.txt`:

```
1:30:100:0
2:50:100:0
3:110:100:50
4:125:100:100
5:100:80:100
6:150:80:500
7:85:80:0
```

## Notes

- The 10 m sensor spacing is an assumption used to scale the numbers, since the sensors on the breadboard are only centimeters apart.
- The speed calculation uses the time elapsed in the current 100 ms interval as `LOAD - VAL`, because the SysTick counter counts down.
- Pressing the on-board SW1 button also triggers the Stop interrupt (it shares PTA4), so the firmware ignores a stop that arrives when no timing is in progress.
