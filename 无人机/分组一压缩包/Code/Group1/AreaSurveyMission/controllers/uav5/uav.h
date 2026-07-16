#ifndef UAV_H
#define UAV_H

#define NUM_AGENTS 8

#include <string.h>
#include <stddef.h>
#include <stdbool.h>

#include <webots/robot.h>
#include "pid_controller.h"

#ifndef M_PI 
#define M_PI 3.14159265358979323846
#endif

typedef enum {
    Hovering,
    Ascending,
    Descending,
    Turn,
    PositionControl,
    ObstacleAvoidance
} Mode;

typedef struct UAV UAV;
struct UAV
{
    int timestep;
    double dt;
    double timer;
    WbDeviceTag motors[4];
    WbDeviceTag dis_sensors[4];
    WbDeviceTag imu, gps, gyro;
    WbDeviceTag emitter, receiver;
    gains_pid_t gains_pid;
    errors_pid_t errors_pid;
    motor_power_t motor_power;
    char buffer[256];
    double target_yaw;
    double target_altitude;
    double target_position[2];
    double height_desired;
    state actual_state;
    double yaw_bias;
    double current_yaw;
    double position_bias;
    double current_position[2];
    double hover_start_time;

    // variable used to identify the agent
    int id;
    Mode mode;
    char name[5];
    // variables used for task control
    int last_completed_task_id;
    bool in_fault_tolerance;
    // system variables
    int detect_abnormal[NUM_AGENTS];
    double position[NUM_AGENTS][3];
};

void update_sensor_values();
void init();
void hovering();
void ascending();
void descending();
void turn();
void positioncontrol();

void set_motor_power();
void update_pid_params();

extern UAV* this;
#endif // UAV_H
