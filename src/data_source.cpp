#include "data_source.h"
#include <Arduino.h>

namespace svmale
{
    AlarmAckRequestResult request_alarm_acknowledgement(uint32_t active_mask)
    {
        Serial.printf("ALARM ACK REQUEST mask=0x%lX\n", static_cast<unsigned long>(active_mask));
        return AlarmAckRequestResult::TransportUnavailable;
    }
}
