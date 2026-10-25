#pragma once

namespace svmale
{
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
