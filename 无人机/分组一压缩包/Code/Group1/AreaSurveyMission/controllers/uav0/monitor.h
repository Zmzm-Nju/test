#ifndef MONITOR_H
#define MONITOR_H

#define UAV_SIZE 0.1  // 无人机边长（米）
#define UAV_SIZE_BIAS 1.5 //[1.5:2.0]
#define COLLISION_THRESHOLD 0.5  // 最小安全距离

#include "uav.h"

bool check_GPS_signal();
bool check_collision_risk();
bool check_parameters();
bool check_position_post();

void adjustAscendingParams();
void adjustDescendingParams();
void restartGPS();
void correctPositionError();

void obstacleavoidance();

#endif // MONITOR_H
