#ifndef COLLECTARM_H
#define COLLECTARM_H

#define NUM_AGENTS 6

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <stdbool.h>

#include <webots/motor.h>
#include <webots/robot.h>
#include <webots/emitter.h>
#include <webots/receiver.h>
#include <webots/distance_sensor.h>
#include <webots/position_sensor.h>

typedef enum {
    Idle,
    Grasping,
    Releasing,
    AdjustingAngle,
    Restarting
} Mode;

typedef struct COLLECTARM COLLECTARM;
struct COLLECTARM
{
    int timestep;
    double timer;
    int counter;
    WbDeviceTag hand_motors[3];
    WbDeviceTag ur_motors[4];
    WbDeviceTag object_sensor;
    WbDeviceTag position_sensor;
    WbDeviceTag emitter, receiver;
    double speed;
    double object_distance;
    double current_wrist_position;
    double target_wrist_position;
    double wrist_error;
    double target_joint[4];
    double parallel_joint[4];
    double parallel_wrist_position;
    double collecting_joint[4];
    double collecting_wrist_position;
    double gripper_close_position;
    double gripper_open_position;
    double battery_level;
    double restarting_start_time;
    int previous_mode;
    int local_collected_cans;
    char buffer[256];

    // variable used to identify the agent
    int id;
    Mode mode;
    char name[6];
    // variables used for task control
    int last_completed_task_id;
    bool in_fault_tolerance;
    // system variables
    int collected_cans[NUM_AGENTS];
    int arm_fault[NUM_AGENTS];
    int factory_state[NUM_AGENTS];
};

void update_sensor_values();
void init();
void idle();
void grasping();
void releasing();
void adjustingangle();

extern COLLECTARM* this;
#endif // COLLECTARM_H
