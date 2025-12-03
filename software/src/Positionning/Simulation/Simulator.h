#pragma once

#include "../AbstractPositionner.h"
#include "Wing.h"
#include "../../Control/AbstractController.h"

#include <thread>
#include <chrono>
#include <iostream>

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>

#define DEG_TO_RAD (M_PI / 180)

class Simulator : public AbstractPositionner
{
public:

    Simulator(
        DataStream<PoseAndVelocity>::Ptr output_stream,
        DataStream<AbstractController::Output>::Ptr setpoints) :
        AbstractPositionner(output_stream),
        _setpoints(setpoints) {}

    void run() override
    {
    
        uint64_t i = 0;
        while(true)
        {
            AbstractController::Output setpoints = _setpoints->getLast().value_or(AbstractController::Output{0});
            setpoints.steering = 0;
            //setpoints.flaps = 0;
            //setpoints.rudder = 0;
            //setpoints.ailerons = 0;
            //setpoints.elevators = 0;
            //setpoints.throttle = 1.0;

            std::vector<Force> forces;

            std::array<float, 3> gravity{0,0, - 10 * _mass};
            Vec3D reversed_orientation = {-_pose_and_velocity.orientation.x, -_pose_and_velocity.orientation.y, -_pose_and_velocity.orientation.z};
            Matrix3D rotation_matrix = Matrix3D::rotationMatrix(reversed_orientation);
            gravity = rotation_matrix.mult(gravity);

            std::array<float, 3> velocity_in_plane_frame { _pose_and_velocity.velocity.x, _pose_and_velocity.velocity.y, _pose_and_velocity.velocity.z };
            velocity_in_plane_frame = rotation_matrix.mult(velocity_in_plane_frame);

            forces.push_back(Force{Vec3D{ gravity[0], gravity[1], gravity[2] }, Vec3D{0,0,0}});
            forces.push_back(Force{Vec3D{ setpoints.throttle * _motor_thrust_ratio, 0, 0 }, _motor_pos});

            forces.push_back( Force{Vec3D{ - velocity_in_plane_frame[0] * std::abs(velocity_in_plane_frame[0]) * _drag_coefficient.x, 0, 0}, Vec3D{0.0,0,0}});
            forces.push_back( Force{Vec3D{ 0, - velocity_in_plane_frame[1] * std::abs(velocity_in_plane_frame[1]) * _drag_coefficient.y, 0}, Vec3D{0.0,0,0}});
            forces.push_back( Force{Vec3D{ 0, 0, - velocity_in_plane_frame[2] * std::abs(velocity_in_plane_frame[2]) * _drag_coefficient.z}, Vec3D{0.0,0,0}});

            forces.push_back(getForceFromWing(_right_wing, 2));
            forces.push_back(getForceFromWing(_left_wing, 2));
            forces.push_back(getForceFromWing(_right_tail_wing, 2));
            forces.push_back(getForceFromWing(_left_tail_wing, 2));
            forces.push_back(getForceFromWing(_right_flap, _flap_max_angle_deg * setpoints.flaps));
            forces.push_back(getForceFromWing(_left_flap, _flap_max_angle_deg * setpoints.flaps));
            forces.push_back(getForceFromWing(_right_aileron, _aileron_max_angle_deg * setpoints.ailerons));
            forces.push_back(getForceFromWing(_left_aileron, -_aileron_max_angle_deg * setpoints.ailerons));
            forces.push_back(getForceFromWing(_right_elevator, _elevator_max_angle_deg * setpoints.elevators));
            forces.push_back(getForceFromWing(_left_elevator, _elevator_max_angle_deg * setpoints.elevators));
            forces.push_back(getForceFromWing(_rudder, - _rudder_max_angle_deg * setpoints.rudder));
            forces.push_back(getForceFromWing(_center_tail_wing, 0));

            Vec3D total_force = {0};
            Vec3D total_torque = {0};
            for(int i = 0; i < forces.size(); i++)
            {
                Force force = forces[i];
                total_force.x += force.force.x;
                total_force.y += force.force.y;
                total_force.z += force.force.z;

                if(force.force.x > 0)
                {
                    std::cout << i << " " << force.force.x << "\n"; std::cout.flush();
                }

                total_torque.x += force.applicationPoint.y * force.force.z - force.applicationPoint.z * force.force.y;
                total_torque.y += force.applicationPoint.z * force.force.x - force.applicationPoint.x * force.force.z;
                total_torque.z += force.applicationPoint.x * force.force.y - force.applicationPoint.y * force.force.x;
            }

            _rotation_speed.x += _dt * total_torque.x / _moment_of_inertia.x;
            _rotation_speed.y += _dt * total_torque.y / _moment_of_inertia.y;
            _rotation_speed.z += _dt * total_torque.z / _moment_of_inertia.z;

            _pose_and_velocity.orientation.x += _dt * _rotation_speed.x; 
            _pose_and_velocity.orientation.y += _dt * _rotation_speed.y;
            _pose_and_velocity.orientation.z += _dt * _rotation_speed.z;

            std::array<float, 3> force_in_world_frame { total_force.x, total_force.y, total_force.z };
            Matrix3D rotationMatrix = Matrix3D::rotationMatrix(_pose_and_velocity.orientation);
            force_in_world_frame = rotationMatrix.mult(force_in_world_frame);

            _pose_and_velocity.velocity.x += _dt * force_in_world_frame[0] / _mass;
            _pose_and_velocity.velocity.y += _dt * force_in_world_frame[1] / _mass;
            _pose_and_velocity.velocity.z += _dt * force_in_world_frame[2] / _mass;

            _pose_and_velocity.position.x += _dt * _pose_and_velocity.velocity.x;
            _pose_and_velocity.position.y += _dt * _pose_and_velocity.velocity.y;
            _pose_and_velocity.position.z += _dt * _pose_and_velocity.velocity.z;

            _output_stream->write(_pose_and_velocity);




            cv::Mat3b img({1000,1000}, cv::Vec3b(255,255,255));

            cv::Point circle_center(200,200);
            int circle_radius = 150;
            cv::circle(img, circle_center, circle_radius, cv::Scalar(0,0,0), 3);

            cv::line(img, circle_center, cv::Point{
                circle_center.x + (int)(circle_radius * cos(-_pose_and_velocity.orientation.x)),
                circle_center.y - (int)(circle_radius * sin(-_pose_and_velocity.orientation.x))}, cv::Scalar(255,0,0), 3);
            cv::line(img, circle_center, cv::Point{
                circle_center.x + (int)(circle_radius * cos(-_pose_and_velocity.orientation.y)),
                circle_center.y - (int)(circle_radius * sin(-_pose_and_velocity.orientation.y))}, cv::Scalar(0,255,0), 3);
            cv::line(img, circle_center, cv::Point{
                circle_center.x + (int)(circle_radius * cos(M_PI_2 + _pose_and_velocity.orientation.z)),
                circle_center.y - (int)(circle_radius * sin(M_PI_2 + _pose_and_velocity.orientation.z))}, cv::Scalar(0,0,255), 3);

            int vel_center_x = 600;
            int vel_ratio = 10;
            int setpoint_ratio = 150;
            cv::QtFont font;

            cv::line(img, cv::Point{vel_center_x, 100}, cv::Point{vel_center_x + (int)(velocity_in_plane_frame[0] * vel_ratio), 100}, cv::Scalar(255,0,0), 3);
            cv::line(img, cv::Point{vel_center_x, 150}, cv::Point{vel_center_x + (int)(velocity_in_plane_frame[1] * vel_ratio), 150}, cv::Scalar(0,255,0), 3);
            cv::line(img, cv::Point{vel_center_x, 200}, cv::Point{vel_center_x + (int)(velocity_in_plane_frame[2] * vel_ratio), 200}, cv::Scalar(0,0,255), 3);


            cv::line(img, cv::Point{vel_center_x - setpoint_ratio, 300}, cv::Point{vel_center_x - setpoint_ratio, 500}, cv::Scalar(0,0,0), 1);
            cv::line(img, cv::Point{vel_center_x + setpoint_ratio, 300}, cv::Point{vel_center_x + setpoint_ratio, 500}, cv::Scalar(0,0,0), 1);

            cv::line(img, cv::Point{vel_center_x, 300}, cv::Point{vel_center_x + (int)(setpoints.ailerons * setpoint_ratio), 300}, cv::Scalar(0,0,0), 3);
            cv::line(img, cv::Point{vel_center_x, 350}, cv::Point{vel_center_x + (int)(setpoints.elevators * setpoint_ratio), 350}, cv::Scalar(0,0,0), 3);
            cv::line(img, cv::Point{vel_center_x, 400}, cv::Point{vel_center_x + (int)(setpoints.flaps * setpoint_ratio), 400}, cv::Scalar(0,0,0), 3);
            cv::line(img, cv::Point{vel_center_x, 450}, cv::Point{vel_center_x + (int)(setpoints.rudder * setpoint_ratio), 450}, cv::Scalar(0,0,0), 3);
            cv::line(img, cv::Point{vel_center_x, 500}, cv::Point{vel_center_x + (int)(setpoints.throttle * setpoint_ratio), 500}, cv::Scalar(0,0,0), 3);

            cv::Point altitude_center{200,500};
            int altitude_ratio = 10;
            cv::line(img, altitude_center, altitude_center + altitude_ratio * cv::Point(0, 100 - _pose_and_velocity.position.z), cv::Scalar(0,0,0), 3);
            

            cv::imshow("sim", img);
            cv::waitKey(_dt * 1000);
        }
    }

private:

    struct Force
    {
        Vec3D force;
        Vec3D applicationPoint;
    };

    Force getForceFromWing(const Wing& wing, float angle_of_attack)
    {
        Matrix3D aircraft_rotation = Matrix3D::rotationMatrix({-_pose_and_velocity.orientation.x, -_pose_and_velocity.orientation.y, -_pose_and_velocity.orientation.z});
        Matrix3D wing_rotation = Matrix3D::rotationMatrix({-wing.pose.orientation.x, -wing.pose.orientation.y, -wing.pose.orientation.z});

        std::array<float, 3> wind_speed_in_aircraft_frame = aircraft_rotation.mult(std::array<float, 3>{-_pose_and_velocity.velocity.x, -_pose_and_velocity.velocity.y, -_pose_and_velocity.velocity.z});
        std::array<float, 3> wind_speed_in_wing_frame = wing_rotation.mult(wind_speed_in_aircraft_frame);
        
        float total_angle_of_attack = angle_of_attack + (180.0 / M_PI) * atan2(wind_speed_in_wing_frame[2], -wind_speed_in_wing_frame[0]);
        float wind_speed = hypotf(wind_speed_in_wing_frame[0], wind_speed_in_wing_frame[2]);

        Wing::LiftDrag lift_drag = wing.getLiftDrag(wind_speed, total_angle_of_attack);

        std::array<float, 3> force_in_wing_frame 
            {
                -(float)(lift_drag.drag * cos(angle_of_attack * (M_PI / 180)) - lift_drag.lift * sin( angle_of_attack * (M_PI / 180)) ),
                0,
                (float)(lift_drag.drag * sin(angle_of_attack * (M_PI / 180)) + lift_drag.lift * cos(angle_of_attack * (M_PI / 180)))
            };

        Matrix3D rotation_matrix = Matrix3D::rotationMatrix(wing.pose.orientation);
        std::array<float, 3> force_in_aircraft_frame = rotation_matrix.mult(force_in_wing_frame);

        Force res;
        res.applicationPoint = wing.pose.position;
        res.force.x = force_in_aircraft_frame[0];
        res.force.y = force_in_aircraft_frame[1];
        res.force.z = force_in_aircraft_frame[2];

        return res;
    }

    Wing _right_wing = Wing(Wing::Properties { 0.325, 20, 1.75, 0.05, 0.3 },
    Pose3D{{ 0, -0.7, 0.2}, { 8 * DEG_TO_RAD, 0, 0 }});

    Wing _left_wing = Wing(Wing::Properties { 0.325, 20, 1.75, 0.05, 0.3 },
    Pose3D {{ 0, 0.7, 0.2}, { -8 * DEG_TO_RAD, 0, 0 }});

    Wing _right_tail_wing = Wing(Wing::Properties { 0.1, 20, 1.75, 0.05, 0.3 },
    Pose3D {{ -1, 0.3, 0.0}, { 8 * DEG_TO_RAD, 0, 0 }});

    Wing _left_tail_wing = Wing(Wing::Properties { 0.1, 20, 1.75, 0.05, 0.3 },
    Pose3D {{ -1, -0.3, 0.0}, { -8 * DEG_TO_RAD, 0, 0 }});

    Wing _center_tail_wing = Wing(Wing::Properties { 0.1, 20, 1.75, 0.05, 0.3 },
    Pose3D {{ -1, 0, 0.3}, { 90 * DEG_TO_RAD, 0, 0 }});

    Wing _right_flap = Wing(Wing::Properties { 0.1, 20, 1.75, 0.01, 0.1 },
    Pose3D {{ 0, -0.3, 0.2}, { 8 * DEG_TO_RAD, 0, 0 }});

    Wing _left_flap = Wing(Wing::Properties { 0.1, 20, 1.75, 0.01, 0.1 },
    Pose3D {{ 0, 0.3, 0.2}, { -8 * DEG_TO_RAD, 0, 0 }});

    Wing _right_aileron = Wing(Wing::Properties { 0.15, 20, 1.75, 0.01, 0.1 },
    Pose3D {{ 0, -0.9, 0.2}, { 8 * DEG_TO_RAD, 0, 0 }});

    Wing _left_aileron = Wing(Wing::Properties { 0.15, 20, 1.75, 0.01, 0.1 },
    Pose3D {{ 0, 0.9, 0.2}, { -8 * DEG_TO_RAD, 0, 0 }});

    Wing _right_elevator = Wing(Wing::Properties { 0.1, 20, 1.75, 0.01, 0.1 },
    Pose3D {{ -1, -0.3, 0.0}, { 8 * DEG_TO_RAD, 0, 0 }});

    Wing _left_elevator = Wing(Wing::Properties { 0.1, 20, 1.75, 0.01, 0.1 },
    Pose3D {{ -1, 0.3, 0.0}, { -8 * DEG_TO_RAD, 0, 0 }});

    Wing _rudder = Wing(Wing::Properties { 0.1, 20, 1.75, 0.01, 0.1 },
    Pose3D {{ -1, 0, 0.3}, { 90 * DEG_TO_RAD, 0, 0 }});

    float _flap_max_angle_deg = 20;
    float _aileron_max_angle_deg = 20;
    float _elevator_max_angle_deg = 20;
    float _rudder_max_angle_deg = 20;

    Vec3D _drag_coefficient = {0.01, 1.0, 0.5};

    Vec3D _motor_pos = {0.3, 0, 0};
    float _motor_thrust_ratio = 10.0f;

    Vec3D _moment_of_inertia = {5,5,2};
    float _mass = 2;
    float _dt = 0.01;

    PoseAndVelocity _pose_and_velocity = 
    {
        {0,0,100},
        {0,0,0},
        {10,0,0}
    };

    Vec3D _rotation_speed = {0,0,0};

    DataStream<AbstractController::Output>::Ptr _setpoints;
};