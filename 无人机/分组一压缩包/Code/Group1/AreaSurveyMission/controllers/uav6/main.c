#include "uav.h"
#include "message.h"
#include "monitor.h"
#include <stdio.h>
#include <stdlib.h>

bool task_control();

UAV* this;
int main(int argc, char **argv) {
    this = (UAV*)malloc(sizeof(UAV));
    init();
    while (1) {
        update_sensor_values();
        while(get_message(this->buffer))
            handle_message(this->buffer);
        if(!task_control()) break;
        switch (this->mode)
        {
            case Hovering: hovering(); break;
            case Ascending: ascending(); break;
            case Descending: descending(); break;
            case Turn: turn(); break;
            case PositionControl: positioncontrol(); break;
            case ObstacleAvoidance: obstacleavoidance(); break;
            default: break;
        }
        // send message and store state for next cycle here
        update_system_variables();
    };
    // clean up resources
    wb_robot_cleanup();
    printf("UAV%d: All Task Completed!\n", this->id);
    return 0;
}

bool task_control(){
    static int stage_count = 0;
    switch(stage_count){
        case 0:{
            this->height_desired = this->actual_state.altitude;
            this->target_altitude = 1.0;
            this->mode = Ascending;
            stage_count++;
            printf("UAV%d: Ascending to 1.0m\n", this->id);
        } break;
        case 1:{
            if(fabs(this->target_altitude - this->actual_state.altitude) < 1e-2){
                this->height_desired = this->target_altitude;
                this->hover_start_time = this->timer;
                this->mode = Hovering;
                stage_count++;
                printf("UAV%d: Hovering at 1.0m for 10.0s\n", this->id);
            }
        } break;
        case 2:{
            if(this->timer - this->hover_start_time >= 10.0){
                this->height_desired = this->actual_state.altitude;
                this->target_altitude = 0.03;
                this->mode = Descending;
                stage_count++;
                printf("UAV%d: Descending to 0.03m\n", this->id);
            }
        } break;
        case 3:{
            if(fabs(this->target_altitude - this->actual_state.altitude) < 1e-2){
                this->height_desired = this->target_altitude;
                this->hover_start_time = this->timer;
                this->mode = Hovering;
                stage_count++;
                printf("UAV%d: Arriving at 0.03m\n", this->id);
            }
        } break;
        case 4:{
            // 保持 Hovering 0.1s 防止 Webots 的反弹bug
            if(this->timer - this->hover_start_time >= 0.1){ 
                return false;
            }
        } break;
    }
    return true;
}