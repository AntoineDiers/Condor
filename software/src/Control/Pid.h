#pragma once

#include "../DataStream/DataStream.h"
#include "../Config/Config.h"

class Pid
{
public:

    Pid(const PidSettings& settings) 
        : _settings(settings) {};

    float tick(float setpoint, float measurement)
    {
        if(!_m.has_value()) { _m = measurement; }
        measurement = _settings.smooth_ratio * _m.value() + (1 - _settings.smooth_ratio) * measurement;

        // P
        float err = measurement - setpoint;

        // I
        _i = std::clamp(_i + err * Config::controlDt(), -_settings.imax, _settings.imax); ;

        // D
        float de = (measurement - _m.value()) / Config::controlDt();
        _m = measurement;

        return _settings.kp * err + _settings.ki * _i + _settings.kd * de;
    }

private:

    PidSettings _settings;

    float _i = 0;
    std::optional<float> _m;
};