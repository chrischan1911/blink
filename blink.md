# Blink LED Project

This project uses dev board ESP32-DevKitC-VE as the hardware platform to control 3 different LEDs to blink at different frequency.

## Main Function

ESP32-DevKitC-VE dev board is used.  3 LEDs are connected to GPIO as below.

- GPIO15: Green LED

- GPIO14: Yellow LED

- GPIO13: Red LED

The blink frequency of these 3 LEDs are as below.

- Green LED: 1Hz

- Yellow LED: 2Hz

- Red LED: 3 Hz

In addition, I want debug message to be sent on UART0 as below.

- When Green LED is turned on (i.e. logic 1), print message "Green LED is now on.".

- When Green LED is turned off (i.e. logic 0), print message " Green LED is now off.".

## Tools

Use ESP-IDF native tools (flash, monitor, ...) for the project.
