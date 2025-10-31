//
// Created by 54945 on 2025/10/31.
//

#include "PID.h"

float LimitMax(float input,float max)
{
    if (input > max) {
        input = max;
    }
    else if (input < -max) {
        input = -max;
    }
    return input;
}

PID::PID(float kp, float ki, float kd, float i_max, float out_max, float d_filter_k) {
    kp_ = kp;
    ki_ = ki;
    kd_ = kd;
    i_max_ = i_max;
    out_max_ = out_max;
    d_filter_k_ = d_filter_k;
    output_ = 0.0f;
    ref_ = 0.0f;
    fdb_ = 0.0f;
    err_ = 0.0f;
    err_sum_ = 0.0f;
    last_err_ = 0.0f;
    pout_ = 0.0f;
    iout_ = 0.0f;
    dout_ = 0.0f;
    last_dout_ = 0.0f;
}

void PID::reset(void){
    err_sum_ = 0.0f;
    last_err_ = 0.0f;
    pout_ = 0.0f;
    iout_ = 0.0f;
    dout_ = 0.0f;
    last_dout_ = 0.0f;
    output_ = 0.0f;
}

float PID::calc(float ref, float fdb) {
    ref_ = ref;
    fdb_ = fdb;
    last_err_ = err_;
    err_ = ref_ - fdb_;
    err_sum_ += err_;
    last_dout_ = dout_;

    pout_ = kp_ * err_;
    iout_ = LimitMax(ki_ * err_sum_, i_max_);
    dout_ = kd_ * (err_ - last_err_);
    dout_ = d_filter_k_ * dout_ + (1 - d_filter_k_) * last_dout_;
    output_ = pout_ + iout_ + dout_;
    output_ = LimitMax(output_, out_max_);
    return output_;
}




