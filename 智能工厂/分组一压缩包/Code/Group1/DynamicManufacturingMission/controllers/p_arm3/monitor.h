#ifndef MONITOR_H
#define MONITOR_H

#include "processarm.h"

bool check_arm_low_battery();
bool check_arm_state();

void reportLowBattery();

void restarting();

#endif // MONITOR_H
