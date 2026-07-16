#include "monitor.h"
#include <stdio.h>
#include <stdlib.h>
#include <webots/gps.h>

bool will_collide();
int find_nearest_uav();

void obstacleavoidance()
{
    static enum {
        NORMAL_AVOIDANCE,  // 正常避障状态
        DEADLOCK_DETECTED, // 检测到死锁
        DESCENDING,        // 下降阶段
        WAITING,           // 等待10秒
        ASCENDING,         // 上升回原高度阶段
        FORWARD_FLYING,    // 向前飞行阶段
    } avoidance_state = NORMAL_AVOIDANCE;

    static double original_altitude = 0;     // 存储原始高度
    static double target_altitude = 0;       // 目标高度（用于平滑控制）
    static double deadlock_start_time = 0;   // 死锁开始时间
    static int other_uav_id = -1;            // 死锁时的另一个无人机ID
    static int deadlock_count = 0;           // 记录死锁次数

    // 死锁检测逻辑
    static int deadlock_counter = 0;
    static double last_self_position[2] = {0};
    static double last_obs_position[2] = {0};
    static int last_nearest_uav = -1;

    // 查找最近的UAV
    int nearest_uav = find_nearest_uav();

    // 初始化PID控制器所需的状态变量
    state desired_state = {0};
    desired_state.yaw_rate = 0;
    desired_state.vx = 0;
    desired_state.vy = 0;
    desired_state.altitude = this->target_altitude;

    const double wait_time = 10.0; // 下降规避等待时间
    const double position_threshold = 1e-2; // 死锁位置变化阈值（米）
    if (avoidance_state == NORMAL_AVOIDANCE) {
        // 检查是否可能处于死锁状态
        if (nearest_uav != -1 && nearest_uav == last_nearest_uav) {
            double self_position_change = sqrt(
                pow(this->current_position[0] - last_self_position[0], 2) +
                pow(this->current_position[1] - last_self_position[1], 2)
            );
            double obs_position_change = sqrt(
                pow(this->position[nearest_uav][0] - last_obs_position[0], 2) +
                pow(this->position[nearest_uav][1] - last_obs_position[1], 2)
            );
            // 只有当自己和障碍物都几乎没有移动时才算死锁
            if (self_position_change < position_threshold && obs_position_change < position_threshold) {
                deadlock_counter++;
            } else {
                deadlock_counter = 0;
            }
            // 连续100个时间步都没有移动才算死锁
            if (deadlock_counter >= 100) {
                avoidance_state = DEADLOCK_DETECTED;
                other_uav_id = nearest_uav;
                deadlock_count++; // 增加死锁计数
                printf("UAV%d detected deadlock %d with UAV%d\n", this->id, deadlock_count, nearest_uav);
            }
        } else {
            deadlock_counter = 0;
        }
        // 更新上一周期的位置和最近障碍物
        last_self_position[0] = this->current_position[0];
        last_self_position[1] = this->current_position[1];
        if (nearest_uav != -1) {
            last_obs_position[0] = this->position[nearest_uav][0];
            last_obs_position[1] = this->position[nearest_uav][1];
        }
        last_nearest_uav = nearest_uav;
    }

    static int safe_count = 0;
    switch (avoidance_state) {
        case NORMAL_AVOIDANCE:{
            // 原始避障逻辑 - 停止并等待
            if (nearest_uav == -1) {
                safe_count++;
                if(safe_count >= 10){
                    printf("UAV%d path clear, returning to PositionControl\n", this->id);
                    safe_count = 0;
                    deadlock_count = 0;
                    deadlock_counter = 0;
                    this->in_fault_tolerance = false;
                    this->mode = PositionControl;
                }
            }
        } break;
        case DEADLOCK_DETECTED:{
            // 比较编号，决定如何处理
            if (this->id < other_uav_id) {
                if (deadlock_count >= 2) { // 编号小的，第二次及以后进入死锁，先下降再向前飞行
                    original_altitude = this->target_altitude;
                    target_altitude = original_altitude - 0.1;
                    deadlock_start_time = this->timer;
                    avoidance_state = DESCENDING;
                    printf("UAV%d starts descending for forward flying (attempt %d)\n", this->id, deadlock_count);
                } else { // 首次进入死锁，下降高度规避
                    original_altitude = this->target_altitude;
                    target_altitude = original_altitude - 0.1;
                    deadlock_start_time = this->timer;
                    avoidance_state = DESCENDING;
                    printf("UAV%d starts descending to avoid deadlock (attempt %d)\n", this->id, deadlock_count);
                }
            } else {
                if (deadlock_count >= 3) { // 编号大的，第三次及以后进入死锁，先下降再向前飞行
                    original_altitude = this->target_altitude;
                    target_altitude = original_altitude - 0.1;
                    deadlock_start_time = this->timer;
                    avoidance_state = DESCENDING;
                    printf("UAV%d starts descending for forward flying (attempt %d)\n", this->id, deadlock_count);
                }else{ // 编号较大的无人机保持当前高度，继续尝试避障
                    avoidance_state = NORMAL_AVOIDANCE;
                    deadlock_counter = 0;
                    printf("UAV%d waits for UAV%d to avoid deadlock\n", this->id, other_uav_id);
                }
            }
        } break;
        case DESCENDING:{
            if (fabs(target_altitude - this->height_desired) < 1e-2) { // 平滑下降控制
                this->height_desired = target_altitude;
            } else {
                double height_diff_desired = 0.06;
                this->height_desired -= height_diff_desired * this->dt;
            }
            // 检查是否已到达目标高度附近
            if (fabs(this->actual_state.altitude - target_altitude) < 1e-2) {
                if (deadlock_count >= 2) { // 第二/三次死锁下降后进入向前飞行
                    avoidance_state = FORWARD_FLYING;
                    printf("UAV%d starts forward flying after descending (attempt %d)\n", this->id, deadlock_count);
                } else { // 首次死锁下降后进入等待
                    avoidance_state = WAITING;
                    printf("UAV%d completed descending, starting 10s wait\n", this->id);
                }
            }
            desired_state.altitude = this->height_desired;
        } break;
        case WAITING:{
            double elapsed_time = this->timer - deadlock_start_time;
            desired_state.altitude = this->height_desired;
            if (elapsed_time > wait_time) { // 10秒时间到，开始上升
                if(will_collide()){
                    avoidance_state = FORWARD_FLYING;
                    printf("UAV%d 10s wait completed, but detects collision and starts forward flying\n", this->id);
                }else{
                    avoidance_state = ASCENDING;
                    target_altitude = original_altitude;
                    printf("UAV%d 10s wait completed, starting to ascend\n", this->id);
                }
            }
        } break;
        case ASCENDING:{
            if (fabs(target_altitude - this->height_desired) < 1e-2) { // 平滑上升控制
                this->height_desired = target_altitude;
            } else {
                double height_diff_desired = 0.06;
                this->height_desired += height_diff_desired * this->dt;
            }
            // 检查是否已到达目标高度附近
            if (fabs(this->actual_state.altitude - target_altitude) < 1e-2) {
                avoidance_state = NORMAL_AVOIDANCE; // 重置状态
                original_altitude = 0;
                deadlock_counter = 0;
            }
            desired_state.altitude = this->height_desired;
        } break;
        case FORWARD_FLYING:{
            // 计算与目标位置的距离
            double distance_to_target = sqrt(
                pow(this->target_position[0] - this->current_position[0], 2) +
                pow(this->target_position[1] - this->current_position[1], 2)
            );
            // 设置向前飞行速度
            desired_state.vx = fmin(distance_to_target * 0.5, 0.3);
            desired_state.vy = 0;
            desired_state.altitude = this->height_desired; // 保持下降后的高度
            // 如果接近目标位置，直接上升
            if (distance_to_target < 3e-2) {
                avoidance_state = ASCENDING;
                target_altitude = original_altitude;
                printf("UAV%d near target during forward flying, starting to ascend\n", this->id);
            }
        } break;
    }
    // 应用PID控制器实现期望状态
    pid_velocity_fixed_height_controller(
        &(this->actual_state), 
        &desired_state, 
        &(this->gains_pid), 
        &(this->errors_pid),
        this->dt, 
        &(this->motor_power)
    );
    set_motor_power();
}

bool check_GPS_signal()
{
    if(wb_gps_get_sampling_period(this->gps) == 0) return true;
    return false;
}

bool check_collision_risk()
{
    double x0 = this->current_position[0], y0 = this->current_position[1];
    double x1 = this->target_position[0], y1 = this->target_position[1];
    double dx = x1 - x0, dy = y1 - y0;
    double len_sq = dx * dx + dy * dy;
    for (int i = 0; i < NUM_AGENTS; i++) {
        if (i == this->id) continue;
        if (fabs(this->actual_state.altitude - this->position[i][2]) > 0.05) continue;
        double px = this->position[i][0];
        double py = this->position[i][1];
        double t = ((px - x0) * dx + (py - y0) * dy) / len_sq; // 投影点到直线段的最近距离
        t = fmax(0.0, fmin(1.0, t));
        double proj_x = x0 + t * dx;
        double proj_y = y0 + t * dy;
        double dist = sqrt((px - proj_x)*(px - proj_x) + (py - proj_y)*(py - proj_y));
        // 可以取 UAV_SIZE * [1.5,2.0]
        if (dist < UAV_SIZE * UAV_SIZE_BIAS && sqrt((px-x0)*(px-x0) + (py-y0)*(py-y0)) < COLLISION_THRESHOLD) {
            return true; // 存在碰撞风险
        }
    }
    return false;
}

bool check_parameters()
{
    // 限制位置在[-100,-100]到[100,100]之间
    if(this->mode == PositionControl && (fabs(this->target_position[0]) > 100 || fabs(this->target_position[1]) > 100)) return true;
    // 限制上升高度不超过2.0
    if(this->mode == Ascending && (this->target_altitude < 0.03 || this->target_altitude > 2.0)) return true;
    // 由于机身本身大小，下降高度最小为0.03
    if(this->mode == Descending && this->target_altitude < 0.03) return true;
    return false;
}

bool check_position_post()
{
    double dx = this->target_position[0] - this->current_position[0];
    double dy = this->target_position[1] - this->current_position[1];
    double distance = sqrt(dx * dx + dy * dy);
    // 限制最大位置控制偏差
    if(distance >= 0.15) return true;
    return false;
}

void adjustAscendingParams()
{
    if(this->target_altitude < 0.03) this->target_altitude = 0.03;
    else if(this->target_altitude > 2.0) this->target_altitude = 2.0;
}

void adjustDescendingParams()
{
    if(this->target_altitude < 0.03) this->target_altitude = 0.03;
}

void restartGPS()
{
    wb_gps_disable(this->gps);
    wb_gps_enable(this->gps, this->timestep);
}

void correctPositionError()
{
    double dx = this->target_position[0] - this->current_position[0];
    double dy = this->target_position[1] - this->current_position[1];
    double distance = sqrt(dx * dx + dy * dy);
    // Output warning
    printf("UAV%d is too far from the target position. Current distance: %.2f meters.\n", this->id, distance);
}

bool will_collide(){
    for(int i = 0; i < NUM_AGENTS; i++){
        if (i == this->id) continue;
        double dx = this->position[i][0] - this->current_position[0];
        double dy = this->position[i][1] - this->current_position[1];
        double distance = sqrt(dx*dx + dy*dy);
        if(distance < UAV_SIZE * UAV_SIZE_BIAS) return true;
    }
    return false;
}

int find_nearest_uav(){
    int nearest_uav = -1;
    double x0 = this->current_position[0], y0 = this->current_position[1];
    double x1 = this->target_position[0], y1 = this->target_position[1];
    double dx = x1 - x0, dy = y1 - y0;
    double len_sq = dx * dx + dy * dy;
    for (int i = 0; i < NUM_AGENTS; i++) {
        if (i == this->id) continue;
        if (fabs(this->actual_state.altitude - this->position[i][2]) > 0.05) continue;
        double px = this->position[i][0];
        double py = this->position[i][1];
        double t = ((px - x0) * dx + (py - y0) * dy) / len_sq; // 投影点到直线段的最近距离
        t = fmax(0.0, fmin(1.0, t));
        double proj_x = x0 + t * dx;
        double proj_y = y0 + t * dy;
        double dist = sqrt((px - proj_x)*(px - proj_x) + (py - proj_y)*(py - proj_y));
        // 可以取 UAV_SIZE * [1.5,2.0]
        if (dist < UAV_SIZE * UAV_SIZE_BIAS && sqrt((px-x0)*(px-x0) + (py-y0)*(py-y0)) < COLLISION_THRESHOLD) {
            nearest_uav = i;
        }
    }
    return nearest_uav;
}
