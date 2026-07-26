#include "processarm.h"
#include "message.h"
#include "monitor.h"
#include <time.h>

// Perform time step advancement
void step() {
    // Implement time step logic here
    if (wb_robot_step(this->timestep) == -1) {
        wb_robot_cleanup();
        exit(EXIT_SUCCESS);
    }
}

void update_sensor_values(){
    step();
    // Update the sensor values here
    this->timer = wb_robot_get_time();
    this->current_wrist_position = wb_position_sensor_get_value(this->position_sensor);
    this->wrist_error = fabs(this->target_wrist_position - this->current_wrist_position);
    if (this->mode == Grasping || this->mode == Releasing) {
        this->counter--;
    }
    if(this->mode == Processing){
        this->process_elapsed = this->process_elapsed + (this->timestep/1000.0);
    }
    if (this->mode == Grasping ||
        this->mode == Releasing ||
        this->mode == AdjustingAngle ||
        this->mode == Processing) {
        this->battery_level -= 0.2;
    } else {
        this->battery_level -= 0.05;
    }
    if (this->battery_level < 0.0) {
        this->battery_level = 0.0;
    }
}

void init(){
    wb_robot_init();
    srand((unsigned int)time(NULL) + 3);
    memset(this, 0, sizeof(PROCESSARM));
    memcpy(this->name, "p_arm3", sizeof("p_arm3"));
    this->id = 3;

    this->timer = 0.0;
    this->timestep = (int)wb_robot_get_basic_time_step();
    this->speed = 1.0;
    this->counter = 0;

    this->hand_motors[0] = wb_robot_get_device("finger_1_joint_1");
    this->hand_motors[1] = wb_robot_get_device("finger_2_joint_1");
    this->hand_motors[2] = wb_robot_get_device("finger_middle_joint_1");

    this->ur_motors[0] = wb_robot_get_device("shoulder_lift_joint");
    this->ur_motors[1] = wb_robot_get_device("elbow_joint");
    this->ur_motors[2] = wb_robot_get_device("wrist_1_joint");
    this->ur_motors[3] = wb_robot_get_device("wrist_2_joint");

    for (int i = 0; i < 4; ++i) {
        wb_motor_set_velocity(this->ur_motors[i], this->speed);
    }

    this->position_sensor = wb_robot_get_device("wrist_1_joint_sensor");
    wb_position_sensor_enable(this->position_sensor, this->timestep);

    this->emitter = wb_robot_get_device("emitter");
    this->receiver = wb_robot_get_device("receiver");
    wb_receiver_enable(this->receiver, this->timestep);

    this->parallel_joint[0] = 0.0;
    this->parallel_joint[1] = 0.0;
    this->parallel_joint[2] = 0.0;
    this->parallel_joint[3] = 0.0;
    this->parallel_wrist_position = 0.0;

    this->processing_joint[0] = -0.785398;
    this->processing_joint[1] = -1.20;
    this->processing_joint[2] = -1.60;
    this->processing_joint[3] = -0.785398;
    this->processing_wrist_position = -0.785398;

    for (int i = 0; i < 4; ++i) {
        this->target_joint[i] = this->parallel_joint[i];
    }

    this->target_wrist_position = this->parallel_wrist_position;
    this->current_wrist_position = 0.0;
    this->wrist_error = 0.0;

    this->gripper_close_position = 0.9;
    this->gripper_open_position = 0.0;

    this->process_elapsed = 0.0;
    this->process_duration = 3.0;

    this->battery_level = 100.0;
    this->restarting_start_time = 0.0;
    this->previous_mode = 0;

    while (true) {
        update_sensor_values();
        while(get_message(this->buffer))
            handle_message(this->buffer);
        update_system_variables();
        if (wb_robot_get_time() > 1.0)
            break;
    }
    this->mode = Idle;
}

void idle(){
    // Implement logic for Idle mode
    // Do nothing
}

void grasping(){
    // Implement logic for Grasping mode
    for (int i = 0; i < 3; ++i) {
        wb_motor_set_position(
            this->hand_motors[i],
            this->gripper_close_position
        );
    }

}

void releasing(){
    // Implement logic for Releasing mode
    for (int i = 0; i < 3; ++i) {
        wb_motor_set_position(
            this->hand_motors[i],
            wb_motor_get_min_position(this->hand_motors[i])
        );
    }

}

void adjustingangle(){
    // Implement logic for AdjustingAngle mode
    for (int i = 0; i < 4; ++i) {
        wb_motor_set_position(this->ur_motors[i], this->target_joint[i]);
    }

}

void processing(){
    // Implement logic for Processing mode
    for (int i = 0; i < 4; ++i) {
        wb_motor_set_position(this->ur_motors[i], this->target_joint[i]);
    }

    for (int i = 0; i < 3; ++i) {
        wb_motor_set_position(
            this->hand_motors[i],
            this->gripper_close_position
        );
    }

}

