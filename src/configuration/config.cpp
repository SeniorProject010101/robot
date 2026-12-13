#include "config.hpp"

const Config config{
    "driver",
    "/sys/class/pwm/pwmchip0",
    "cmd_vel",
    10,
    0,
    23,
    24,
    25,
    0,
    20000000,
    300,
    544,
    2400,
    180.0,
    100,
    100.0,
    100,
    0.5,
    60.0,
    35.0,
    0.14,
    0.5, // this is the speed we could lower or higher ;-)
    0.1,
    0.01,
};