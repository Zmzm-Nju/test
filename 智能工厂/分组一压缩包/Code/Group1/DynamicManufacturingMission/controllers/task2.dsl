system = {
    agents = {
        belt: ConveyorBelt,
        p_arm1: ProcessArm,
        p_arm2: ProcessArm,
        p_arm3: ProcessArm, //新增：3号机械臂
        c_arm: CollectArm,
        orderSystem: OrderSystem    //新增：订单系统
    };

    systemVars = {
        int collected_cans;
        int arm_fault;
        int factory_state;    //新增系统变量 factory_state，用于同步工厂状态
    };

    // 场景二：动态加工任务
    // 请勿修改场景名称 "DynamicManufacturingMission"
    systemScene = DynamicManufacturingMission[
        belt, p_arm1, p_arm2, p_arm3,
        c_arm, orderSystem](5, 1.0);

    monitors = {
        check_arm_state,
        check_conveyor_wait,
        check_arm_low_battery
    };
};

// OrderSystem 只用来更新工厂状态，最简设计
agentType OrderSystem {
    modes = {Idle};
    defaultMode = {Idle};
vars:
    int timestep;
    double timer;
    WbDeviceTag emitter, receiver;
    char buffer[256];
}

agentType ConveyorBelt {
    modes = {Idle, Running};
    faultToleranceModes = {Waiting};
    defaultMode = {Idle};
vars:
    int timestep;
    double timer;
    WbDeviceTag belt_motor;
    WbDeviceTag emitter, receiver;
    double target_speed;
    double current_speed;
    double target_distance;
    double moved_distance;
    int previous_mode;
    char buffer[256];
}

// 加工机械臂，不存在距离传感器
// 当传送带将物品移动到对应位置时，进行抓取与加工
agentType ProcessArm {
    modes = {Idle, Grasping, Releasing, AdjustingAngle, Processing};
    faultToleranceModes = {Restarting};
    defaultMode = {Idle};
vars:
    int timestep;
    double timer;
    int counter;
    // 设备句柄
    WbDeviceTag hand_motors[3];
    WbDeviceTag ur_motors[4];
    WbDeviceTag position_sensor;
    WbDeviceTag emitter, receiver;
    double speed;
    // 当前角度、目标角度和偏差，用于判断 AdjustingAngle 是否到位
    double current_wrist_position;
    double target_wrist_position;
    double wrist_error;
    double target_joint[4];
    // 机械臂与传送带平行时的位置参数值
    double parallel_joint[4];
    double parallel_wrist_position;
    // 机械臂进行加工时的位置参数值
    double processing_joint[4];
    double processing_wrist_position;
    // 控制机械爪开合
    double gripper_close_position;
    double gripper_open_position;
    // 记录加工时长
    double process_elapsed;
    double process_duration;
    // 模拟电量和重启时间
    double battery_level;
    double restarting_start_time;
    int previous_mode;
    char buffer[256];
}

// 收集机械臂，存在距离传感器: object_sensor
// 通过 object_distance 感知物体并且进行收集
// 无 Processing 模式
agentType CollectArm {
    modes = {Idle, Grasping, Releasing, AdjustingAngle};
    faultToleranceModes = {Restarting};
    defaultMode = {Idle};
vars:
    int timestep;
    double timer;
    int counter;
    // 设备句柄
    WbDeviceTag hand_motors[3];
    WbDeviceTag ur_motors[4];
    WbDeviceTag object_sensor;
    WbDeviceTag position_sensor;
    WbDeviceTag emitter, receiver;
    double speed;
    double object_distance;
    // 当前角度、目标角度和偏差，用于判断 AdjustingAngle 是否到位
    double current_wrist_position;
    double target_wrist_position;
    double wrist_error;
    double target_joint[4];
    // 机械臂与传送带平行时的位置参数值
    double parallel_joint[4];
    double parallel_wrist_position;
    // 机械臂收集时，释放物品的位置参数值
    double collecting_joint[4];
    double collecting_wrist_position;
    // 控制机械爪开合
    double gripper_close_position;
    double gripper_open_position;
    // 模拟电量和重启时间
    double battery_level;
    double restarting_start_time;
    int previous_mode;
    int local_collected_cans;
    char buffer[256];
}

// 收集机械臂根据 object_distance 进行收集
atomicScene CollectCan[CollectArm]()
{
    Idle(this->object_distance < 500) {
        this->counter = 40;
        this->gripper_close_position = 0.90;
    } -> Grasping(this->counter <= 0) {
        this->target_joint[0] = this->collecting_joint[0];
        this->target_joint[1] = this->collecting_joint[1];
        this->target_joint[2] = this->collecting_joint[2];
        this->target_joint[3] = this->collecting_joint[3];
        this->target_wrist_position = this->collecting_wrist_position;
    } -> AdjustingAngle(this->wrist_error < 0.05) {
        this->counter = 40;
        this->gripper_open_position = 0.0;
    } -> Releasing(this->counter <= 0) {
        this->target_joint[0] = this->parallel_joint[0];
        this->target_joint[1] = this->parallel_joint[1];
        this->target_joint[2] = this->parallel_joint[2];
        this->target_joint[3] = this->parallel_joint[3];
        this->target_wrist_position = this->parallel_wrist_position;
        this->local_collected_cans = this->local_collected_cans + 1;
    } -> AdjustingAngle(this->wrist_error < 0.05) {
        
    } -> Idle;
}

// 加工机械臂初始化，调整到与传送带平行位置
atomicScene ProcessArmInit[ProcessArm]()
{
    Idle(true) {
        this->target_joint[0] = this->parallel_joint[0];
        this->target_joint[1] = this->parallel_joint[1];
        this->target_joint[2] = this->parallel_joint[2];
        this->target_joint[3] = this->parallel_joint[3];
        this->target_wrist_position = this->parallel_wrist_position;
    } -> AdjustingAngle(this->wrist_error < 0.05){

    } -> Idle;
}

parallelScene DynamicManufacturingMission[
    ConveyorBelt belt,
    ProcessArm process_arm1,
    ProcessArm process_arm2,
    ProcessArm process_arm3,
    CollectArm collect_arm,
    OrderSystem order](double target_cans, double distance)
{
    while(collect_arm->collected_cans < target_cans)
        CollectCan[collect_arm]();
}

monitor check_arm_state()
{

}

monitor check_conveyor_wait()
{

}

monitor check_arm_low_battery()
{

}