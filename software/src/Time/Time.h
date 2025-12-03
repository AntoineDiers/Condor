#pragma once

#include <chrono>

typedef std::chrono::milliseconds Time;
Time now() 
{
    return std::chrono::duration_cast<Time>(std::chrono::steady_clock::now().time_since_epoch());
};