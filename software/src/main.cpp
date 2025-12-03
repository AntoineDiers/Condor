#include "Control/ControlLoop.h"
#include "Positionning/Simulation/Simulator.h"

int main()
{
    if(!Config::load())
    {
        return -1;
    }

    // -------------------------------------------------------------------
    //                          Setup DataStreams
    // -------------------------------------------------------------------

    // Control setpoints
    DataStream<AbstractController::Output>::Ptr setpoints_stream = std::make_shared<DataStream<AbstractController::Output>>(Time(1000), Time(5000), 
    [](const AbstractController::Output& output) 
    { 
        AbstractController::Output res;
        res.ailerons = std::clamp(output.ailerons, -1.0f ,1.0f);
        res.elevators = std::clamp(output.elevators, -1.0f ,1.0f);
        res.flaps = std::clamp(output.flaps, -1.0f ,1.0f);
        res.rudder = std::clamp(output.rudder, -1.0f ,1.0f);
        res.steering = std::clamp(output.steering, -1.0f ,1.0f);
        res.throttle = std::clamp(output.throttle, 0.0f ,1.0f);
        return res;
    });

    // Positionning inputs
    DataStream<PoseAndVelocity>::Ptr positionning_stream = std::make_shared<DataStream<PoseAndVelocity>>(Time(1000), Time(5000));

    // Remote control inputs
    DataStream<AbstractController::RemoteInputs>::Ptr remote_inputs_stream = std::make_shared<DataStream<AbstractController::RemoteInputs>>(Time(1000), Time(5000));

    // -------------------------------------------------------------------
    //                        Setup Control Loop
    // -------------------------------------------------------------------

    AbstractController::Input controller_input{
        positionning_stream,
        remote_inputs_stream,
        nullptr
    };

    ControlLoop control_loop(controller_input, setpoints_stream);
    std::thread control_thread([&control_loop]() { control_loop.run(); });

    // -------------------------------------------------------------------
    //                        Setup Positionning
    // -------------------------------------------------------------------

    std::shared_ptr<AbstractPositionner> positionner = std::make_shared<Simulator>(
        positionning_stream, setpoints_stream);
    std::thread positionning_thread([&positionner]() { positionner->run(); });

    control_loop.setMode(AbstractController::ControlMode::MANUAL_TAKEOFF);
    control_loop.setMode(AbstractController::ControlMode::MANUAL_CRUISE);

    while(true)
    {
        using namespace std::chrono_literals;
        std::this_thread::sleep_for(1s);
    }
}