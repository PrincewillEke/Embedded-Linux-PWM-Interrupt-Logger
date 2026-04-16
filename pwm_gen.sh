#!/bin/bash
# Configure P9_14 as PWM and start 10Hz (0.1s period) 50% duty cycle PWM
config-pin -q P9_14
config-pin P9_14 pwm
# Export PWM channel if not exported (pwmchip4, channel 0 for P9_14)
if [ ! -d /sys/class/pwm/pwmchip4/pwm-4:0 ]; then
    echo 0 > /sys/class/pwm/pwmchip4/export
fi
# Set period (100ms) and duty cycle (50ms) in nanoseconds
echo 100000000 > /sys/class/pwm/pwmchip4/pwm-4:0/period
echo 50000000 > /sys/class/pwm/pwmchip4/pwm-4:0/duty_cycle
# Enable the PWM
echo 1 > /sys/class/pwm/pwmchip4/pwm-4:0/enable
echo "PWM started on P9_14 with 0.1s period and 50% duty cycle."