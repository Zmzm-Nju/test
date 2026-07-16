#ifndef __PID_CONTROLLER_H__
#define __PID_CONTROLLER_H__

typedef struct motor_power_s{
	double m1;
	double m2;
	double m3;
	double m4;
} motor_power_t;

typedef struct control_commands_s{
	double roll;
	double pitch;
	double yaw;
	double altitude;
} control_commands_t;

typedef struct {
	double roll;
	double pitch;
	double yaw_rate;
	double altitude;
	double vx;
	double vy;
} state;

typedef struct gains_pid_s{
	double kp_att_rp;
	double kd_att_rp;
	double kp_att_y;
	double kd_att_y;
	double kp_vel_xy;
	double kd_vel_xy;
	double kp_z;
	double kd_z;
	double ki_z;
} gains_pid_t;

typedef struct errors_pid_s{
	double pastAltitudeError;
	double pastPitchError;
	double pastRollError;
	double pastYawRateError;
	double pastVxError;
	double pastVyError;
	double altitudeIntegrator;
	double past_x_global;
	double past_y_global;
	double past_time;
	double x_integral;
	double y_integral;
	double last_x_error;
	double last_y_error;
} errors_pid_t;

double constrain(double value, const double minVal, const double maxVal);
void pid_attitude_fixed_height_controller(state *actual_state, state *desired_state, gains_pid_t* gains_pid,
                                          errors_pid_t* errors_pid, double dt, motor_power_t *motorCommands);
void pid_velocity_fixed_height_controller(state *actual_state, state *desired_state, gains_pid_t* gains_pid,
                                          errors_pid_t* errors_pid, double dt, motor_power_t *motorCommands);
void pid_fixed_height_controller(state *actual_state, state *desired_state, gains_pid_t* gains_pid,
                                          errors_pid_t* errors_pid, double dt, control_commands_t *control_commands);
void motor_mixing(control_commands_t control_commands, motor_power_t *motorCommands);
void pid_attitude_controller(state *actual_state, state *desired_state, gains_pid_t* gains_pid,
                                          errors_pid_t* errors_pid, double dt, control_commands_t *control_commands);
void pid_horizontal_velocity_controller(state *actual_state, state *desired_state, gains_pid_t* gains_pid,
                                          errors_pid_t* errors_pid, double dt);
#endif