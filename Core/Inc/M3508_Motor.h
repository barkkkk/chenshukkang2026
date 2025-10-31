//
// Created by 54945 on 2025/10/3.
//

#ifndef CSK1_CAL_MINMAX_H
#define CSK1_CAL_MINMAX_H
#include "PID.h"

class M3508_Motor {
private:
    enum {
        TORQUE,
        SPEED,
        POSITION_SPEED,
      } control_method_;

    const float ratio_;

    float angle_ = 0;
    float delta_angle_ = 0;
    float ecd_angle_ = 0;
    float last_ecd_angle_ = 0;
    float delta_ecd_angle_ = 0;
    float rotate_speed_ = 0;
    float current_ = 0;
    float temp_ = 0;

public:
    PID spid_, ppid_;
    float target_angle_ = 0, fdb_angle_ = 0;
    float target_speed_ = 0, fdb_speed_ = 0, feedforward_speed_ =0;
    float feedforward_intensity_= 0, output_intensity_ = 0;
    explicit M3508_Motor(float ratio);
    void canRxMsgCallback(const uint8_t rx_data[8]);
    void handle();
    void SetPosition(float target_position, float feedforward_speed, float feedforward_intensity);
    void SetSpeed(float target_speed, float feedforward_intensity);
    void SetIntensity(float intensity);
    float feedforwardcontrol(float current_angle);
};

#endif //CSK1_CAL_MINMAX_H

