#pragma once

#include "../DataStream/DataStream.h"
#include "Pose.h"

class AbstractPositionner
{
public:


    AbstractPositionner(const DataStream<PoseAndVelocity>::Ptr& output_stream) :
        _output_stream(output_stream) {}

    virtual void run() = 0;

protected:

    DataStream<PoseAndVelocity>::Ptr _output_stream;
};