#pragma once

#include "../AbstractController.h"
#include "../Pid.h"

class Idle : public AbstractController
{
public :

    Idle(const Input& input, const DataStream<Output>::Ptr& output) : 
        AbstractController(input, output, ControlMode::IDLE) 
    {}

    bool tick() override
    {
        Output res;
        res.throttle = 0;
        res.steering = 0;
        res.flaps = 0;
        res.ailerons = 0;
        res.elevators = 0;
        res.rudder = 0;

        _output->write(res);

        return true;
    }
};