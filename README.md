## Embedded Linux PWM Interrupt Logger

### Overview

The system generates a PWM signal and detects rising edge interrupts using a GPIO pin. A separate thread listens for interrupts using epoll and records timestamps when signals occur. 

This project demonstrates:

- GPIO interrupt handling
- Multithreading in C
- Linux epoll event detection
- PWM signal generation
- Real-time timestamp logging

### Hardware

- Beaglebone Black
- Jumper wire connecting:
    - P9_14 (PWM output)
    - P8_9 (GPIO input)

### Software

- C
- Linux GPIO interface
- epoll
- POSIX threads

### Features

- Configures PWM signal output
- Detects rising edge interrupts
- Uses epoll for efficient event polling
- Stores timestamps from interrupt events
- Demonstrates hardware/software interaction

### How It Works

1. PWM signal is generated on pin P9_14.
2. The signal is wired to GPIO input P8_9.
3. A thread waits for rising edge interrupts.
4. When an interrupt occurs, the timestamp is recorded.
5. After collecting multiple timestamps, results are printed.

### Build 

make

### Run

./pwm_gen.sh
./main
./pwm_stop.sh