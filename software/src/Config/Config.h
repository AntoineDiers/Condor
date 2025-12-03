#pragma once

struct PidSettings
{
    float kp;
    float ki;
    float kd;
    float imax;
    float smooth_ratio = 0.7;
};

class Config
{
public:

    static Config& getInstance()
    {
        static Config instance;
        return instance;
    }

    static bool load() { return true; }

    static float altitudeControlDeadzone() { return getInstance().altitude_control_deadzone; }
    static float rollControlRatio() { return getInstance().roll_control_ratio; }
    static float pitchControlRatio() { return getInstance().pitch_control_ratio; }

    static float controlDt() { return getInstance().control_dt; }
    static float takeoffSpeed() { return getInstance().takeoff_speed; }
    static float takeoffAngle() { return getInstance().takeoff_angle; } 

    static PidSettings rollPid() { return getInstance().roll_pid; }
    static PidSettings pitchPid() { return getInstance().pitch_pid; }
    static PidSettings yawPid() { return getInstance().yaw_pid; }
    static PidSettings altitudePid() { return getInstance().altitude_pid; }



    Config(const Config&) = delete;
    void operator=(const Config&) = delete;

private:

    float pitch_control_ratio = 0.2f;
    float roll_control_ratio = 0.2f;
    float altitude_control_deadzone = 0.1f; 
    float control_dt = 0.1f; // seconds
    float takeoff_speed = 5.0f; // m/s
    float takeoff_angle = 15.0f; // degrees

    PidSettings pitch_pid = { -1.0f, -1.0f, -1.0f, 10.0f };
    PidSettings roll_pid = { 1.0f, 1.0f, 1.0f, 10.0f };
    PidSettings yaw_pid = { 2.0f, 0.0f, 0.0f, 10.0f };
    PidSettings altitude_pid = { 0.1f, 0.01f, 0.1f, 10.0f };

    Config() {}
    
};