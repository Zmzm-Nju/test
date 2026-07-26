#ifndef ORDERSYSTEM_H
#define ORDERSYSTEM_H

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
    Idle
} Mode;

typedef struct ORDERSYSTEM ORDERSYSTEM;
struct ORDERSYSTEM
{
    int timestep;
    double timer;
    WbDeviceTag emitter, receiver;
    char buffer[256];

    // variable used to identify the agent
    int id;
    Mode mode;
    char name[12];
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

extern ORDERSYSTEM* this;
#endif // ORDERSYSTEM_H
