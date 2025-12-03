#pragma once

#include "Controllers/Idle.h"
#include "Controllers/ManualTakeOf.h"
#include "Controllers/ManualCruise.h"

#include <iostream>

#include <thread>
#include <mutex>

#include <windows.h>
#include <Xinput.h>

class ControlLoop
{
public:

    ControlLoop(AbstractController::Input input, DataStream<AbstractController::Output>::Ptr output) : 
        _input(input),
        _output(output)
    {
        _controller = std::make_shared<Idle>(_input, _output);
    }

    void run()
    {
        while(true)
        {
            XINPUT_STATE input_state;
            if(XInputGetState(0, &input_state) == 0)
            {
                AbstractController::RemoteInputs remote_inputs;
                remote_inputs.throttle = input_state.Gamepad.bRightTrigger / 255;
                remote_inputs.elevation = - input_state.Gamepad.sThumbLY / 32767.0;
                remote_inputs.steering = input_state.Gamepad.sThumbRX / 32767.0;
                _input.remote_inputs->write(remote_inputs);
            }

            {
                std::lock_guard lock(_mutex);
                if(!_controller->tick())
                {
                    // TODO
                }
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<int>(Config::controlDt() * 1000)));
        }
    }

    AbstractController::ControlMode getMode()
    {
        std::lock_guard lock(_mutex);
        return _controller->control_mode;
    }

    bool setMode(AbstractController::ControlMode mode)
    {
        std::lock_guard lock(_mutex);
        std::vector<AbstractController::ControlMode> available_modes = getAvailableModes();
        if(std::find(available_modes.begin(), available_modes.end(), mode) == available_modes.end())
        {
            return false;
        }

        switch(mode)
        {
            case AbstractController::ControlMode::IDLE:
                _controller =  std::make_shared<Idle>(_input, _output);
                return true;
            case AbstractController::ControlMode::MANUAL_TAKEOFF:
                _controller =  std::make_shared<ManualTakeOf>(_input, _output);
                return true;
            case AbstractController::ControlMode::MANUAL_CRUISE:
                _controller =  std::make_shared<ManualCruise>(_input, _output);
                return true;
            default:
                return false;
        }
    }   

    std::vector<AbstractController::ControlMode> getAvailableModes()
    {
        std::lock_guard lock(_mutex);
        switch(_controller->control_mode)
        {
            case AbstractController::ControlMode::IDLE:
                return { AbstractController::ControlMode::MANUAL_TAKEOFF, AbstractController::ControlMode::AUTO_TAKEOFF };
            case AbstractController::ControlMode::MANUAL_TAKEOFF:
                return { AbstractController::ControlMode::MANUAL_CRUISE, AbstractController::ControlMode::IDLE };
            case AbstractController::ControlMode::MANUAL_CRUISE:
                return { AbstractController::ControlMode::MANUAL_LANDING, AbstractController::ControlMode::AUTO_CRUISE };
            case AbstractController::ControlMode::MANUAL_LANDING:
                return { AbstractController::ControlMode::IDLE };
            case AbstractController::ControlMode::AUTO_TAKEOFF:
                return { AbstractController::ControlMode::AUTO_CRUISE, AbstractController::ControlMode::IDLE };
            case AbstractController::ControlMode::AUTO_CRUISE:
                return { AbstractController::ControlMode::AUTO_LANDING, AbstractController::ControlMode::MANUAL_CRUISE };
            case AbstractController::ControlMode::AUTO_LANDING:
                return { AbstractController::ControlMode::IDLE };
        }
        return {};
    }



private:

    std::recursive_mutex _mutex;

    AbstractController::Input _input;
    DataStream<AbstractController::Output>::Ptr _output;

    std::shared_ptr<AbstractController> _controller;
};