#pragma once

#include <stdint.h>

namespace svmale
{
    enum class AlarmAckRequestResult
    {
        TransportUnavailable
    };

    AlarmAckRequestResult request_alarm_acknowledgement(uint32_t active_mask);

    enum class DataSource
    {
        SIMULATION,
        REALDATA
    };

    constexpr DataSource DATA_SOURCE = DataSource::SIMULATION;

    constexpr bool simulation_enabled()
    {
        return DATA_SOURCE == DataSource::SIMULATION;
    }
}
