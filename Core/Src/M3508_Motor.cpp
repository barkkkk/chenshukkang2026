//
// Created by 54945 on 2025/10/3.
//

#include "main.h"
#include "M3508_Motor.h"
#include "PID.h"
#include <can.h>
#include <cmath>
extern uint8_t stop_flag;
extern uint32_t transmit_box;
extern uint8_t tx_data[8];
extern CAN_TxHeaderTypeDef tx_header;

float ratio = 19.2;

M3508_Motor::M3508_Motor(const float ratio) : ratio_(ratio), spid_(1.7f, 0.6f, 40.f, 15.0f, 35.0f, 0.1f),
                                              ppid_(0.7f, 0.f, 56.f, 1.0f, 2.5f, 0.06f) {
    control_method_= POSITION_SPEED;
    target_angle_ = 0.f;
    feedforward_speed_ = 0.f;
    feedforward_intensity_ = 0.f;
    target_speed_ = 0.f;
    output_intensity_ = 0.f;
    spid_.reset();
    ppid_.reset();
}

float linearMapping(int in, int in_min, int in_max, float out_min, float out_max) {
    if (in_min == in_max) {
        return out_min;
    }
    return out_min + (out_max - out_min) * (in - in_min) / (in_max - in_min);
};

template<class T>
T clamp(const T& value, const T& min, const T& max) {
    return value < min ? min : (value > max ? max : value);
}


void M3508_Motor::canRxMsgCallback(const uint8_t rx_data[8]) {
    int ecd_angle = (rx_data[0] << 8) | rx_data[1];
    ecd_angle_ = linearMapping(ecd_angle,0,8191,0.0,360.0);
    delta_ecd_angle_ = ecd_angle_ - last_ecd_angle_;
    if (delta_ecd_angle_ > 180.0f) {
        delta_ecd_angle_ -= 360.0f;
    } else if (delta_ecd_angle_ < -180.0f) {
        delta_ecd_angle_ += 360.0f;
    }
    last_ecd_angle_ = ecd_angle_;
    delta_angle_ = delta_ecd_angle_ / ratio_;
    angle_ += delta_angle_;

    int rotate_speed = (rx_data[2] << 8) | rx_data[3];
    rotate_speed_ = (float)rotate_speed;

    int current = (rx_data[4] << 8) | rx_data[5];
    current_ = linearMapping(current,-16384,16384,-20.0,20.0);

    temp_ = rx_data[6];
};


void M3508_Motor::SetPosition(float target_position, float feedforward_speed, float feedforward_intensity) {
    target_angle_ = target_position;
    feedforward_speed_ = feedforward_speed;
    feedforward_intensity_ = feedforward_intensity;
};

void M3508_Motor::SetSpeed(float target_speed, float feedforward_intensity) {
    target_speed_ = target_speed;
    feedforward_intensity_ = feedforward_intensity;
};

void M3508_Motor::SetIntensity(float intensity) {
    output_intensity_ = intensity;
};

float M3508_Motor::feedforwardcontrol(float current_angle) {
    float torque = 0.5f * 9.8 * 0.05524 * cosf((current_angle - 90) * 3.1415 / 180);
    float current = torque / 3 * 8;
    return current * 16384 / 20;
}


void M3508_Motor::handle() {
    feedforward_intensity_ = feedforwardcontrol(fdb_angle_);
    switch (control_method_) {
        case POSITION_SPEED: {
            target_speed_ = ppid_.calc(target_angle_,fdb_angle_) + feedforward_speed_;
            output_intensity_ = spid_.calc(target_speed_,rotate_speed_) + feedforward_intensity_;
            break;
        }
        case SPEED: {
            output_intensity_ = spid_.calc(target_speed_,rotate_speed_) + feedforward_intensity_;
            break;
        }
        case TORQUE: {
            break;
        }
    }
    output_intensity_ = clamp<int16_t>(static_cast<int16_t>(output_intensity_), -16384, 16384);
    if (stop_flag  || fabsf(rotate_speed_) > 6000) {
        output_intensity_ = 0.f;
    uint8_t high_byte = static_cast<int16_t>(output_intensity_) >> 8;
    uint8_t low_byte = static_cast<int16_t>(output_intensity_) & 0x00FF;
    tx_data[0] = tx_data[2] = tx_data[4] = tx_data[6] = high_byte;
    tx_data[1] = tx_data[3] = tx_data[5] = tx_data[7] = low_byte;
    HAL_CAN_AddTxMessage(&hcan1, &tx_header, tx_data, &transmit_box);
    }
}
M3508_Motor Motor(ratio);
