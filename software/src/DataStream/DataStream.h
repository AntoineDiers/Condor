#pragma once

#include <chrono>
#include <optional>
#include <utility>
#include <memory>
#include <queue>
#include <functional>
#include <iostream>

#include "../Time/Time.h"

template<typename T>
class DataStream
{
public:

    typedef std::shared_ptr<DataStream<T>> Ptr;
    typedef std::function<std::optional<T>(const T&)> InputFilter;

    DataStream(const Time& timeout, const Time& history, InputFilter input_filter = nullptr) : 
        _timeout(timeout), 
        _history(history),
        _input_filter(input_filter) {}

    void write(const T& data)
    {
        cleanup();

        std::optional<T> filtered_data = _input_filter ? _input_filter(data) : std::make_optional(data);

        if(filtered_data.has_value())
        {
            _data.push(std::make_pair(now(), filtered_data.value()));
        }
    }

    std::optional<T> getLast()
    {
        cleanup();

        if(_data.empty()) { return std::nullopt; }
        if(now() - _data.back().first > _timeout)  { return std::nullopt; }

        return _data.back().second;
    }

    std::vector<std::pair<Time, T>> getData()
    {
        cleanup();
        return std::vector<std::pair<Time, T>>(_data.begin(), _data.end());
    }

private:

    void cleanup()
    {

    }


    Time _timeout;
    Time _history;
    std::queue<std::pair<Time, T>> _data;
    InputFilter _input_filter;

}; 