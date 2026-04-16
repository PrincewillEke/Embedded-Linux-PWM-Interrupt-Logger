#!/bin/bash
# Disable PWM on P9_14 (stop the PWM signal)
# (Assumes P9_14 was configured as PWM via pwm_gen.sh)
if [ -d /sys/class/pwm/pwmchip4/pwm-4:0 ]; then
    echo 0 > /sys/class/pwm/pwmchip4/pwm-4:0/enable
    echo "PWM stopped on P9_14."
else
    echo "PWM on P9_14 is not active."
fi