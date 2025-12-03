#pragma once

#include "../../Positionning/Pose.h"
#include <algorithm>

class Wing
{
public:

    struct Properties
    {
        float surface_area;
        float stall_angle;
        float cz_max;
        float cx_min;
        float cx_max;
    };

    struct LiftDrag
    {
        float lift;
        float drag;
    };

    Wing(const Properties& properties, 
        const Pose3D& pos) :
        _properties(properties),
        pose(pos) {}

    LiftDrag getLiftDrag(float air_velocity, float angle_of_attack_deg) const
    {
        float cx, cz;
        if(std::abs(angle_of_attack_deg) > 90)
        {
            cx = _properties.cx_max;
            cz = 0;
        }
        else
        {
            cx = _properties.cx_min + (_properties.cx_max - _properties.cx_min) * std::abs(angle_of_attack_deg / 90);
            
            if(std::abs(angle_of_attack_deg) < _properties.stall_angle)
            {
                cz = _properties.cz_max * angle_of_attack_deg / _properties.stall_angle;
            }
            else
            {
                cz = _properties.cz_max * (1 - (angle_of_attack_deg - _properties.stall_angle) / (90 - _properties.stall_angle));
            }
        }

        return LiftDrag
        {
            0.5f * 1.2f * air_velocity * air_velocity * _properties.surface_area * cz,
            0.5f * 1.2f * air_velocity * air_velocity * _properties.surface_area * cx
        };
    }

    const Pose3D pose;

private:

    Properties _properties;
    
};