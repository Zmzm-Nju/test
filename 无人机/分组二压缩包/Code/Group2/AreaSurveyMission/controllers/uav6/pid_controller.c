#include <math.h>
#include <stdio.h>
#include <string.h>
#include "pid_controller.h"

double constrain(double value, const double minVal, const double maxVal) {
	return fminf(maxVal, fmaxf(minVal, value));
}

void pid_attitude_fixed_height_controller(state *actual_state, state *desired_state, gains_pid_t* gains_pid,
                                          errors_pid_t* errors_pid, double dt, motor_power_t *motorCommands) {
	control_commands_t control_commands = {0};
	pid_fixed_height_controller(actual_state, desired_state, gains_pid, errors_pid, dt, &control_commands);
	pid_attitude_controller(actual_state, desired_state, gains_pid, errors_pid, dt, &control_commands);
	motor_mixing(control_commands, motorCommands);
}

void pid_velocity_fixed_height_controller(state *actual_state, state *desired_state, gains_pid_t* gains_pid,
                                          errors_pid_t* errors_pid, double dt, motor_power_t *motorCommands) {
	control_commands_t control_commands = {0};
	pid_horizontal_velocity_controller(actual_state, desired_state, gains_pid, errors_pid, dt);
	pid_fixed_height_controller(actual_state, desired_state, gains_pid, errors_pid, dt, &control_commands);
	pid_attitude_controller(actual_state, desired_state, gains_pid, errors_pid, dt, &control_commands);
	motor_mixing(control_commands, motorCommands);
}

void pid_fixed_height_controller(state *actual_state, state *desired_state, gains_pid_t* gains_pid,
									errors_pid_t* errors_pid, double dt, control_commands_t *control_commands) {
	double altitudeError = desired_state->altitude - actual_state->altitude;
	double altitudeDerivativeError = (altitudeError - errors_pid->pastAltitudeError) / dt;
	control_commands->altitude = gains_pid->kp_z * constrain(altitudeError, -1, 1) + gains_pid->kd_z * altitudeDerivativeError +
								gains_pid->ki_z;
	errors_pid->altitudeIntegrator += altitudeError * dt;
	control_commands->altitude = gains_pid->kp_z * constrain(altitudeError, -1, 1) + gains_pid->kd_z * altitudeDerivativeError +
								gains_pid->ki_z * errors_pid->altitudeIntegrator + 48;
	errors_pid->pastAltitudeError = altitudeError;
}

void motor_mixing(control_commands_t control_commands, motor_power_t *motorCommands) {
	// Motor mixing
	motorCommands->m1 = control_commands.altitude - control_commands.roll + control_commands.pitch + control_commands.yaw;
	motorCommands->m2 = control_commands.altitude - control_commands.roll - control_commands.pitch - control_commands.yaw;
	motorCommands->m3 = control_commands.altitude + control_commands.roll - control_commands.pitch + control_commands.yaw;
	motorCommands->m4 = control_commands.altitude + control_commands.roll + control_commands.pitch - control_commands.yaw;
}

void pid_attitude_controller(state *actual_state, state *desired_state, gains_pid_t* gains_pid,
							errors_pid_t* errors_pid, double dt, control_commands_t *control_commands) {
	// Calculate errors
	double pitchError = desired_state->pitch - actual_state->pitch;
	double pitchDerivativeError = (pitchError - errors_pid->pastPitchError) / dt;
	double rollError = desired_state->roll - actual_state->roll;
	double rollDerivativeError = (rollError - errors_pid->pastRollError) / dt;
	double yawRateError = desired_state->yaw_rate - actual_state->yaw_rate;
	// PID control
	control_commands->roll = gains_pid->kp_att_rp * constrain(rollError, -1, 1) + gains_pid->kd_att_rp * rollDerivativeError;
	control_commands->pitch = -gains_pid->kp_att_rp * constrain(pitchError, -1, 1) - gains_pid->kd_att_rp * pitchDerivativeError;
	control_commands->yaw = gains_pid->kp_att_y * constrain(yawRateError, -1, 1);
	// Save error for the next round
	errors_pid->pastPitchError = pitchError;
	errors_pid->pastRollError = rollError;
	errors_pid->pastYawRateError = yawRateError;
}

void pid_horizontal_velocity_controller(state *actual_state, state *desired_state, gains_pid_t* gains_pid,
                                          errors_pid_t* errors_pid, double dt) {
	double vxError = desired_state->vx - actual_state->vx;
	double vxDerivative = (vxError - errors_pid->pastVxError) / dt;
	double vyError = desired_state->vy - actual_state->vy;
	double vyDerivative = (vyError - errors_pid->pastVyError) / dt;
	// PID control
	double pitchCommand = gains_pid->kp_vel_xy * constrain(vxError, -1, 1) + gains_pid->kd_vel_xy * vxDerivative;
	double rollCommand = -gains_pid->kp_vel_xy * constrain(vyError, -1, 1) - gains_pid->kd_vel_xy * vyDerivative;
	desired_state->pitch = pitchCommand;
	desired_state->roll = rollCommand;
	// Save error for the next round
	errors_pid->pastVxError = vxError;
	errors_pid->pastVyError = vyError;
}