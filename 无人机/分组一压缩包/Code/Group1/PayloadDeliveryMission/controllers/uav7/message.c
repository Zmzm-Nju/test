#include "message.h"
#include <stdio.h>
#include <webots/emitter.h>
#include <webots/receiver.h>

/**
 * @brief Get a message and store it in the provided buffer.
 *
 * @param buffer A character buffer to store the received message.
 * @return true if a message was successfully received, false otherwise.
 */
bool get_message(char* buffer)
{
    if (wb_receiver_get_queue_length(this->receiver) > 0) {
        const char* buf = (const char*)wb_receiver_get_data(this->receiver);
        strcpy(buffer, buf);
        wb_receiver_next_packet(this->receiver);
        return true;
    }
    return false;
}

/**
 * @brief Parse a message from the buffer and populate the Message structure.
 *
 * @param buffer The raw message string to be parsed.
 * @param msg A pointer to a Message structure where parsed data will be stored.
 */
void parse_message(const char* buffer, Message* msg) 
{
    char target_str[32], msg_str[32];
    if (sscanf(buffer, "%31[^,],%31[^,]", target_str, msg_str) != 2) {
        return;
    }
    int target_id;
    if(strcmp(target_str, "ALL") != 0 && strcmp(target_str, this->name) != 0){
        if (sscanf(target_str, "%d", &target_id) != 1 || target_id != this->id) {
            return;
        }
    }
    if (strcmp(msg_str, "TC") == 0) {
        if (sscanf(buffer, "%*[^,],%*[^,],%d,%d", &msg->i_params[0], &msg->i_params[1]) == 2) {
            msg->type = MSG_SEND_TASK_COMPLETE;
        }
    }
    else if (strcmp(msg_str, "USV") == 0) {
        if (sscanf(buffer, "%*[^,],%*[^,],%d,%f,%f,%f,%d", &msg->i_params[0], &msg->f_params[0], &msg->f_params[1], &msg->f_params[2], &msg->i_params[1]) == 5) {
            msg->type = MSG_UPDATE_SYSTEM_VARIABLES;
        }
    }
    return;
}

/**
 * @brief Handle an incoming message by parsing and processing it based on its type.
 *
 * @param buffer The raw message string received from an agent.
 */
void handle_message(const char* buffer) {
    Message msg;
    memset(&msg, 0, sizeof(msg));
    parse_message(buffer, &msg);
    switch (msg.type) {
        case MSG_SEND_TASK_COMPLETE:
        {
            int agent_id = msg.i_params[0], task_id = msg.i_params[1];
            // Parse MSG_SEND_TASK_COMPLETE to extract agent_id and task_id
        } break;
        case MSG_UPDATE_SYSTEM_VARIABLES:
        {
            // Parse MSG_UPDATE_SYSTEM_VARIABLES to update system variables
            this->position[msg.i_params[0]][0] = msg.f_params[0];
            this->position[msg.i_params[0]][1] = msg.f_params[1];
            this->position[msg.i_params[0]][2] = msg.f_params[2];
            this->detect_abnormal[msg.i_params[0]] = msg.i_params[1];
        } break;
        default:
            break;
    }
}

/**
 * @brief Send a message to specified agents or broadcast to all.
 *
 * @param agent_num Number of agents to send the message to. 
 *                  If -1, the message will be broadcast to all agents.
 * @param agents An array of agent IDs to which the message should be sent.
 *               Ignored if agent_num == -1.
 * @param message The message content to be sent.
 */
void send_message(int agent_num, int* agents, const char* message)
{
    char buffer[256] = {0};
    if (agent_num == -1) { 
        // Broadcast message to all agents
        snprintf(buffer, sizeof(buffer), "ALL,%s", message);
        wb_emitter_send(this->emitter, buffer, strlen(buffer) + 1);
    }
    else {
        for (int i = 0; i < agent_num; i++) {
            // Send message individually to each agent in agents[] array
            snprintf(buffer, sizeof(buffer), "%d,%s", agents[i], message);
            wb_emitter_send(this->emitter, buffer, strlen(buffer) + 1);
        }
    }
}

/**
 * @brief User-defined function to send a task completion message.
 *        This should implement the actual message sending logic.
 */
void send_task_complete(){
    char buffer[256] = {0};
    snprintf(
        buffer, sizeof(buffer),
        "TC,%d,%d",
        this->id,
        this->last_completed_task_id
    );
    send_message(-1, NULL, buffer);
}
/**
 * @brief Send a message including updated system variables.
 */
void update_system_variables() {
    // TODO: Construct and send MSG_UPDATE_SYSTEM_VARIABLES message
    char buffer[256] = {0};
    snprintf(
        buffer, sizeof(buffer),
        "USV,%d,%.2f,%.2f,%.2f,%d",
        this->id,
        this->current_position[0],
        this->current_position[1],
        this->actual_state.altitude,
        this->detect_abnormal[this->id]
    );
    send_message(-1, NULL, buffer);
    update_pid_params();
}

