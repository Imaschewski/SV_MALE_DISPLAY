#pragma once

#include <stdint.h>
#include "modbus_client.h"

namespace svmale
{
    enum class AlarmAckRequestResult
    {
        TransportUnavailable,Pending
    };

    AlarmAckRequestResult request_alarm_acknowledgement(uint32_t active_mask);

    enum class DataSource
    {
        SIMULATION,
        REALDATA
    };

#if defined(SVMALE_SIMULATION)
    constexpr DataSource DATA_SOURCE = DataSource::SIMULATION;
#else
    constexpr DataSource DATA_SOURCE = DataSource::REALDATA;
#endif

    constexpr bool simulation_enabled()
    {
        return DATA_SOURCE == DataSource::SIMULATION;
    }
    void real_data_begin();
    void real_data_update(AppModel&);
    bool request_command(Command,uint32_t argument=0,uint16_t generation=0);
    CommandResult command_status();
    TankMetadata tank_metadata();
    void set_calibration_pages(bool tank,bool rpm);
    void leave_calibration_page();
}
