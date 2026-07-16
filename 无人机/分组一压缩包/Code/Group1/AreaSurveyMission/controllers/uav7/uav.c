#include "uav.h"
#include "message.h"
#include "monitor.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <webots/gps.h>
#include <webots/gyro.h>
#include <webots/motor.h>
#include <webots/receiver.h>
#include <webots/inertial_unit.h>
#include <webots/distance_sensor.h>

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
    this->dt = this->timer - this->errors_pid.past_time;
    this->actual_state.roll = wb_inertial_unit_get_roll_pitch_yaw(this->imu)[0];
    this->actual_state.pitch = wb_inertial_unit_get_roll_pitch_yaw(this->imu)[1];
    this->actual_state.yaw_rate = wb_gyro_get_values(this->gyro)[2];
    this->actual_state.altitude = wb_gps_get_values(this->gps)[2];
    this->current_position[0] = wb_gps_get_values(this->gps)[0];
    this->current_position[1] = wb_gps_get_values(this->gps)[1];
    this->current_yaw = wb_inertial_unit_get_roll_pitch_yaw(this->imu)[2];
    if(this->mode == Turn){
        this->yaw_bias = this->target_yaw - this->current_yaw;
        if (this->yaw_bias > M_PI) this->yaw_bias -= 2 * M_PI;
        if (this->yaw_bias < -M_PI) this->yaw_bias += 2 * M_PI;
    }
    if(this->mode == PositionControl){
        double dx = this->target_position[0] - this->current_position[0];
        double dy = this->target_position[1] - this->current_position[1];
        this->position_bias = sqrt(dx * dx + dy * dy);
    }
    if(this->timer > 80){
        this->detect_abnormal[this->id] = 1;
    }
    double vx_global = (this->current_position[0] - this->errors_pid.past_x_global) / this->dt;
    double vy_global = (this->current_position[1] - this->errors_pid.past_y_global) / this->dt;
    double actualYaw = wb_inertial_unit_get_roll_pitch_yaw(this->imu)[2];
    double cosyaw = cos(actualYaw);
    double sinyaw = sin(actualYaw);
    this->actual_state.vx = vx_global * cosyaw + vy_global * sinyaw;
    this->actual_state.vy = -vx_global * sinyaw + vy_global * cosyaw;
}

void init(){
    wb_robot_init();
    memset(this, 0, sizeof(UAV));
    memcpy(this->name, "uav7", sizeof("uav7"));
    this->id = 7;

    this->timestep = (int)wb_robot_get_basic_time_step();
    this->motors[0] = wb_robot_get_device("m1_motor");
    wb_motor_set_position(this->motors[0], INFINITY);
    this->motors[1] = wb_robot_get_device("m2_motor");
    wb_motor_set_position(this->motors[1], INFINITY);
    this->motors[2] = wb_robot_get_device("m3_motor");
    wb_motor_set_position(this->motors[2], INFINITY);
    this->motors[3] = wb_robot_get_device("m4_motor");
    wb_motor_set_position(this->motors[3], INFINITY);
    this->motor_power.m1 = -1.0;
    this->motor_power.m2 = -1.0;
    this->motor_power.m3 = -1.0;
    this->motor_power.m4 = -1.0;
    set_motor_power();
    this->imu = wb_robot_get_device("inertial_unit");
    wb_inertial_unit_enable(this->imu, this->timestep);
    this->gps = wb_robot_get_device("gps");
    wb_gps_enable(this->gps, this->timestep);
    this->gyro = wb_robot_get_device("gyro");
    wb_gyro_enable(this->gyro, this->timestep);
    this->dis_sensors[0] = wb_robot_get_device("range_front");
    wb_distance_sensor_enable(this->dis_sensors[0], this->timestep);
    this->dis_sensors[1] = wb_robot_get_device("range_left");
    wb_distance_sensor_enable(this->dis_sensors[1], this->timestep);
    this->dis_sensors[2] = wb_robot_get_device("range_back");
    wb_distance_sensor_enable(this->dis_sensors[2], this->timestep);
    this->dis_sensors[3] = wb_robot_get_device("range_right");
    wb_distance_sensor_enable(this->dis_sensors[3], this->timestep);
    this->emitter = wb_robot_get_device("emitter");
    this->receiver = wb_robot_get_device("receiver");
    wb_receiver_enable(this->receiver, this->timestep);
    this->gains_pid.kp_att_y = 1;
    this->gains_pid.kd_att_y = 0.5;
    this->gains_pid.kp_att_rp = 0.5;
    this->gains_pid.kd_att_rp = 0.1;
    this->gains_pid.kp_vel_xy = 2;
    this->gains_pid.kd_vel_xy = 0.5;
    this->gains_pid.kp_z = 10;
    this->gains_pid.ki_z = 5;
    this->gains_pid.kd_z = 5;

    while (true) {
        update_sensor_values();
        if (wb_robot_get_time() > 1.0)
            break;
    }
    this->timer = wb_robot_get_time();
    this->errors_pid.pastAltitudeError = 0;
    this->errors_pid.pastYawRateError = 0;
    this->errors_pid.pastPitchError = 0;
    this->errors_pid.pastRollError = 0;
    this->errors_pid.pastVxError = 0;
    this->errors_pid.pastVyError = 0;
    this->errors_pid.altitudeIntegrator = 0;
    this->errors_pid.past_x_global = wb_gps_get_values(this->gps)[0];
    this->errors_pid.past_y_global = wb_gps_get_values(this->gps)[1];
    this->errors_pid.past_time = wb_robot_get_time();
    this->errors_pid.x_integral = 0;
    this->errors_pid.y_integral = 0;
    this->errors_pid.last_x_error = 0;
    this->errors_pid.last_y_error = 0;
    for(int i = 0; i < NUM_AGENTS; i++){
        this->detect_abnormal[i] = 0;
    }
    this->mode = Hovering;
    printf("Finish initializing UAV%d\n", this->id);
}

void hovering(){
    // Implement logic for Hovering mode
    state desired_state = {0};
	desired_state.vx = 0;
	desired_state.vy = 0;
	desired_state.altitude = this->target_altitude;
	desired_state.yaw_rate = 0;
	pid_velocity_fixed_height_controller(&(this->actual_state), &desired_state, &(this->gains_pid), &(this->errors_pid), 
											this->dt, &(this->motor_power));
	set_motor_power();
}

void ascending(){
    // Implement logic for Ascending mode
    state desired_state = {0};
	if(fabs(this->target_altitude - this->height_desired) < 1e-2){
		this->height_desired = this->target_altitude;
	}
	else{
		double height_diff_desired = 0.06;
		this->height_desired += height_diff_desired * this->dt;
	}
	desired_state.vx = 0;
	desired_state.vy = 0;
	desired_state.altitude = this->height_desired;
	desired_state.yaw_rate = 0;
	pid_velocity_fixed_height_controller(&(this->actual_state), &desired_state, &(this->gains_pid), &(this->errors_pid), 
											this->dt, &(this->motor_power));
	set_motor_power();
}

void descending(){
    // Implement logic for Descending mode
    state desired_state = {0};
	if(fabs(this->target_altitude - this->height_desired) < 1e-2){
		this->height_desired = this->target_altitude;
	} 
	else{
		double height_diff_desired = 0.06;
		this->height_desired -= height_diff_desired * this->dt;
	}
	desired_state.vx = 0;
	desired_state.vy = 0;
	desired_state.altitude = this->height_desired;
	desired_state.yaw_rate = 0;
	pid_velocity_fixed_height_controller(&(this->actual_state), &desired_state, &(this->gains_pid), &(this->errors_pid), 
											this->dt, &(this->motor_power));
	set_motor_power();
}

void turn(){
    // Implement logic for Turn mode
    double yaw_error = this->target_yaw - this->current_yaw;
	if (yaw_error > M_PI) yaw_error -= 2 * M_PI;
	if (yaw_error < -M_PI) yaw_error += 2 * M_PI;
	state desired_state = {0};
	desired_state.vx = 0;
	desired_state.vy = 0;
	desired_state.altitude = this->target_altitude;
	desired_state.yaw_rate = yaw_error;
	pid_velocity_fixed_height_controller(&(this->actual_state), &desired_state, 
										&(this->gains_pid), &(this->errors_pid),
										this->dt, &(this->motor_power));
	set_motor_power();
}

void positioncontrol(){
    // Implement logic for PositionControl mode
    double dx = this->target_position[0] - this->current_position[0];
	double dy = this->target_position[1] - this->current_position[1];
	double distance = sqrt(dx*dx + dy*dy);
	state desired_state = {0};
	double speed = fmin(distance * 0.5, 0.3);
	desired_state.vx = speed;
	desired_state.vy = 0;
	desired_state.altitude = this->target_altitude;
	desired_state.yaw_rate = 0;
	pid_velocity_fixed_height_controller(&(this->actual_state), &desired_state,
										&(this->gains_pid), &(this->errors_pid),
										this->dt, &(this->motor_power));
	set_motor_power();
    if(check_collision_risk()) {
        this->mode = ObstacleAvoidance;
        this->in_fault_tolerance = true;
    }
}

void set_motor_power(){
	wb_motor_set_velocity(this->motors[0], -this->motor_power.m1);
	wb_motor_set_velocity(this->motors[1], this->motor_power.m2);
	wb_motor_set_velocity(this->motors[2], -this->motor_power.m3);
	wb_motor_set_velocity(this->motors[3], this->motor_power.m4);
}

void update_pid_params(){
	this->errors_pid.past_time = this->timer;
	this->errors_pid.past_x_global = this->current_position[0];
	this->errors_pid.past_y_global = this->current_position[1];
}
