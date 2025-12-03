#pragma once

#include "../DataStream/DataStream.h"
#include "../Positionning/Pose.h"

class AbstractController
{
public :

    enum class ControlMode
    {
        IDLE,

        MANUAL_TAKEOFF,
        MANUAL_CRUISE,
        MANUAL_LANDING,

        AUTO_TAKEOFF,
        AUTO_CRUISE,
        AUTO_LANDING
    };

    struct RemoteInputs
    {
        float throttle;
        float steering;
        float elevation;
    };

    struct Input
    {
        // Positionning
        DataStream<PoseAndVelocity>::Ptr positionning_inputs;

        // Remote control
        DataStream<RemoteInputs>::Ptr remote_inputs;

        // Autopilot setpoint
        DataStream<Vec3D>::Ptr control_point;
    };

    struct Output
    {
        float throttle;
        float flaps;
        float ailerons;
        float elevators;
        float rudder;
        float steering;
    };

    AbstractController(const Input& input, const DataStream<Output>::Ptr& output, ControlMode mode) : 
        _input(input), 
        _output(output),
        control_mode(mode) {}

    virtual bool tick() = 0;

    const ControlMode control_mode;

protected:

    

    Input _input;
    DataStream<Output>::Ptr _output;
};