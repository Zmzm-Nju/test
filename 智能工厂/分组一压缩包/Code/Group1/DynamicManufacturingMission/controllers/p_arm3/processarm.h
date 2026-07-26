#ifndef PROCESSARM_H
#define PROCESSARM_H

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
    Processing,
    Restarting
} Mode;

typedef struct PROCESSARM PROCESSARM;
struct PROCESSARM
{
    int timestep;
    double timer;
    int counter;
    WbDeviceTag hand_motors[3];
    WbDeviceTag ur_motors[4];
    WbDeviceTag position_sensor;
    WbDeviceTag emitter, receiver;
    double speed;
    double current_wrist_position;
    double target_wrist_position;
    double wrist_error;
    double target_joint[4];
    double parallel_joint[4];
    double parallel_wrist_position;
    double processing_joint[4];
    double processing_wrist_position;
    double gripper_close_position;
    double gripper_open_position;
    double process_elapsed;
    double process_duration;
    double battery_level;
    double restarting_start_time;
    int previous_mode;
    char buffer[256];

    // variable used to identify the agent
    int id;
    Mode mode;
    char name[7];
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
void processing();

extern PROCESSARM* this;
#endif // PROCESSARM_H
