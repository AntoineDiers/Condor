#pragma once

#include "../AbstractController.h"
#include "../Pid.h"

#include <iostream>

class ManualCruise : public AbstractController
{
public :

    ManualCruise(const Input& input, const DataStream<Output>::Ptr& output) : 
        AbstractController(input, output, ControlMode::MANUAL_TAKEOFF) 
    {}

    bool tick() override
    {
        std::optional<RemoteInputs> remote_inputs = _input.remote_inputs->getLast();
        if(!remote_inputs.has_value()) 
        { 
            remote_inputs = RemoteInputs{0}; // TODO
        }

        std::optional<PoseAndVelocity> positionning_inputs = _input.positionning_inputs->getLast();
        if(!positionning_inputs.has_value()) { return false; }


        Output res;
        res.throttle = remote_inputs->throttle;
        res.steering = 0;
        res.ailerons = _roll_pid.tick(remote_inputs->steering * Config::rollControlRatio() , positionning_inputs->orientation.x);
        res.rudder = remote_inputs->steering;

        bool auto_altitude_active = std::abs(remote_inputs->elevation) < Config::altitudeControlDeadzone();
        if(!_altitude_setpoint.has_value()) { _altitude_setpoint = positionning_inputs->position.z; }
        if(!auto_altitude_active) { _altitude_setpoint = positionning_inputs->position.z; }

        float altitude_command = - _altitude_pid.tick(_altitude_setpoint.value(), positionning_inputs->position.z);
        float elevation_cmd = auto_altitude_active ? altitude_command : remote_inputs->elevation;       

        res.flaps = elevation_cmd;
        res.elevators = _pitch_pid.tick(- elevation_cmd * Config::pitchControlRatio(), positionning_inputs->orientation.y);

        _output->write(res);

        return true;
    }

private:

    std::optional<float> _altitude_setpoint;

    Pid _roll_pid{ Config::rollPid() };
    Pid _pitch_pid{ Config::pitchPid() };
    Pid _altitude_pid{ Config::altitudePid() };
};