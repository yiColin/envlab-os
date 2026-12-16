#pragma once

class TemperatureModel {
public:
    double step() {
        temperature_ += (37.0 - temperature_) * 0.05;
        return temperature_;
    }
    // get
    double current() const { return temperature_; }

private:
    double temperature_ = 25.0;   // 初始温度 25℃，别改
};