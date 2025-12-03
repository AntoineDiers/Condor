#pragma once

#include "../AbstractController.h"
#include "../Pid.h"

class ManualTakeOf : public AbstractController
{
public :

    ManualTakeOf(const Input& input, const DataStream<Output>::Ptr& output) : 
        AbstractController(input, output, ControlMode::MANUAL_TAKEOFF) 
    {}

    bool tick() override
    {
        std::optional<RemoteInputs> remote_inputs = _input.remote_inputs->getLast();
        if(!remote_inputs.has_value()) { return false; }

        std::optional<PoseAndVelocity> positionning_inputs = _input.positionning_inputs->getLast();
        if(!positionning_inputs.has_value()) { return false; }

        Output res;
        res.throttle = remote_inputs->throttle;
        res.steering = remote_inputs->steering;
        res.flaps = remote_inputs->elevation;
        res.ailerons = _roll_pid.tick(0.0f, positionning_inputs->orientation.x);
        res.elevators = _pitch_pid.tick(remote_inputs->elevation * Config::takeoffAngle(), positionning_inputs->orientation.y);
        res.rudder = 0.0;

        _output->write(res);

        return true;
    }

private:

    Pid _pitch_pid{ Config::pitchPid() };
    Pid _roll_pid{ Config::rollPid() };
};