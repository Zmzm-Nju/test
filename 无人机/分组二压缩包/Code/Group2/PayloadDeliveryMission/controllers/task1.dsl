system = {
	agents = {uav0:UAV, uav1:UAV, uav2:UAV, uav3:UAV, uav4:UAV, uav5:UAV, uav6:UAV, uav7:UAV};
	systemVars = {
		int detect_abnormal;
		double position[3];
	};
	systemTask = PayloadDeliveryMission[uav0, uav1, uav2, uav3, uav4, uav5, uav6, uav7]();
	monitors = {
		check_collision_risk,
		check_parameters,
		check_position_post,
		check_GPS_signal
	};
};

agentType UAV{
	modes = {Hovering, Ascending, Descending, Turn, PositionControl};
	faultToleranceModes = {ObstacleAvoidance};
	defaultMode = {Hovering};
vars:
	int timestep;
	double dt;
	double timer;					// 无人机内部计时器（单位：秒），系统自动更新
	WbDeviceTag motors[4];
	WbDeviceTag dis_sensors[4];
	WbDeviceTag imu, gps, gyro;
	WbDeviceTag emitter, receiver;
	gains_pid_t gains_pid;
	errors_pid_t errors_pid;
	motor_power_t motor_power;
	char buffer[256];
	double target_yaw;				// 目标航向角（弧度制），需手动设置
	double target_altitude;			// 上升/下降的目标高度（单位：米），需手动设置
	double target_position[2];		// 目标二维平面坐标 (x, y)（单位：米），需手动设置
	double height_desired;			// 该参数用于平滑控制，需手动设置，无需理解原理，按照示例设为 this->actual_state.altitude 即可
	state actual_state;
	double yaw_bias;				// 当前航向误差 = target_yaw - current_yaw，系统会自动更新，无需手动计算
	double current_yaw;				// 当前航向角（弧度制），系统会自动更新，无需手动设置
	double position_bias;			// 当前目标距离误差 = ||target_position - current_position||（单位：米），系统会自动更新，无需手动计算
	double current_position[2];		// 当前二维坐标 (x, y)（单位：米），系统会自动更新，无需手动设置
	double hover_start_time;		// 记录无人机进入悬停模式的起始时间（单位：秒），可用于实现定时悬停
}

atomicTask UAVAscend[UAV](double height)
{
	Hovering(true){
		this->height_desired = this->actual_state.altitude;
		this->target_altitude = height;
	}->Ascending(fabs(this->target_altitude - this->actual_state.altitude) < 1e-2){
		this->height_desired = this->target_altitude;
	}->Hovering;
}

atomicTask UAVDescend[UAV](double height)
{
	Hovering(true){
		this->height_desired = this->actual_state.altitude;
		this->target_altitude = height;
	}->Descending(fabs(this->target_altitude - this->actual_state.altitude) < 1e-2){
		this->height_desired = this->target_altitude;
	}->Hovering;
}

atomicTask UAVHover[UAV](double period)
{
	Hovering(true){
		this->hover_start_time = this->timer;
	}->Hovering(this->timer - this->hover_start_time >= period){

	}->Hovering;
}

serialTask PayloadDeliveryMission[UAV u0, UAV u1, UAV u2, UAV u3, UAV u4, UAV u5, UAV u6, UAV u7](){
	UAVAscend[u0, u1, u2, u3, u4, u5, u6, u7](1.0);
	UAVHover[u0, u1, u2, u3, u4, u5, u6, u7](10.0);
	UAVDescend[u0, u1, u2, u3, u4, u5, u6, u7](0.03);
}

// 已实现的容错函数有：adjustAscendingParams、adjustDescendingParams、restartGPS、correctPositionError
monitor check_collision_risk()
{
	bind(inside(UAV.PositionControl), switchTo(ObstacleAvoidance));
}

monitor check_parameters() 
{

}

monitor check_position_post() 
{ 

}

monitor check_GPS_signal() 
{

}