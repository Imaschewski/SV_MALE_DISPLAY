#include "data_source.h"
#include <Arduino.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "modbus_transport.h"

namespace svmale
{
    namespace {
        ModbusClient client;
        StaticSemaphore_t mutex_storage;
        SemaphoreHandle_t mutex=nullptr;
        ModbusRequest unsent;
        RequestStartDeadline start_deadline;
        bool have_unsent=false,leave_pending=false,transport_fault=false;
        void report(const char* message){Serial.printf("MODBUS %s\n",message);}
        bool persist(uint32_t id){
            Preferences pr;
            if(!pr.begin("modbusv2",false)){report("NVS modbusv2 open failed; commands disabled");return false;}
            bool ok=pr.putUInt("session",id)==sizeof(uint32_t)&&pr.getUInt("session",0)==id;
            if(!ok)report("NVS session write/readback failed; commands disabled");
            pr.end();return ok;
        }
        bool lock(){
            if(mutex&&xSemaphoreTake(mutex,pdMS_TO_TICKS(50))==pdTRUE)return true;
            report("data-source mutex unavailable/timed out; data and command status unavailable");return false;
        }
        void unlock(){xSemaphoreGive(mutex);}
    }
    void real_data_begin(){
        if(simulation_enabled())return;
        mutex=xSemaphoreCreateMutexStatic(&mutex_storage);
        if(!mutex){report("data-source mutex creation failed; transport/commands disabled");client.begin(0,nullptr,report);return;}
        Preferences pr;uint32_t stored=0;bool counter_ok=pr.begin("modbusv2",false);
        if(counter_ok){
            if(pr.isKey("session")){
                if(pr.getType("session")!=PT_U32){
                    counter_ok=false;report("NVS session has invalid type; commands disabled; existing key retained");
                }
                else{
                    stored=pr.getUInt("session",UINT32_MAX);
                    if(stored==UINT32_MAX){
                        counter_ok=false;report("NVS session read failed/counter exhausted; commands disabled; existing key retained");
                    }
                }
            }
            pr.end();
        }
        else report("NVS modbusv2 open failed; commands disabled");
        client.begin(stored,counter_ok?persist:nullptr,report);
        if(!modbus_transport_begin()){transport_fault=true;client.transport_unavailable();}
    }
    void real_data_update(AppModel& model){
        if(simulation_enabled())return;
        if(!lock()){
            AppModel failed;failed.source=ValueSource::HalmetModbus;
            failed.real_alarm_cached=model.real_alarm_cached;
            failed.alarm_active_mask=model.alarm_active_mask;
            failed.alarm_acknowledged_mask=model.alarm_acknowledged_mask;
            failed.alarm_generation=model.alarm_generation;failed.alarm_flags=model.alarm_flags;
            failed.alarm_metadata=model.alarm_metadata;failed.alarm_metadata.link=LinkState::Stale;
            failed.alarm_metadata.validity=ValueValidity::Stale;
            model=failed;return;
        }
        ModbusResponse response;
        while(modbus_transport_receive(response)){
            client.complete(millis(),response);
            if(response.error!=ResponseError::None)
                Serial.printf("MODBUS error=%u exception=%u token=%lu\n",unsigned(response.error),response.exception,(unsigned long)response.token);
        }
        if(!transport_fault&&!modbus_transport_available()){transport_fault=true;client.transport_unavailable();}
        if(leave_pending){
            auto t=client.tank();
            auto status=client.command().state;
            if(status!=CommandState::Pending&&status!=CommandState::Preparing&&status!=CommandState::ReadingBack&&status!=CommandState::UnknownOutcome){
                if(t.valid&&t.id&&(t.state==1||t.state==2||t.state==5))
                    client.submit(t.target==3?Command::DieselAbort:Command::WaterAbort,t.id);
                leave_pending=false;
            }
        }
        if(!have_unsent){
            have_unsent=client.next(millis(),unsent);
            if(have_unsent)start_deadline.start(millis());
        }
        if(have_unsent){
            if(modbus_transport_send(unsent))have_unsent=false;
            else if(start_deadline.expired(millis())){
                report("request start supervisor expired; no write queued");
                ModbusResponse failed;failed.token=unsent.token;failed.epoch=unsent.epoch;failed.error=ResponseError::NotStarted;
                client.complete(millis(),failed);have_unsent=false;
            }
        }
        model=client.model();unlock();
    }
    bool request_command(Command code,uint32_t argument,uint16_t generation){
        if(simulation_enabled()||!lock())return false;
        bool ok=!leave_pending&&client.submit(code,argument,generation);unlock();return ok;
    }
    CommandResult command_status(){
        if(simulation_enabled())return {};
        if(!lock()){CommandResult failed;failed.state=CommandState::Unavailable;return failed;}
        auto s=client.command();unlock();return s;
    }
    TankMetadata tank_metadata(){
        if(simulation_enabled())return {};
        if(!lock()){TankMetadata failed;failed.state=5;return failed;}
        auto s=client.tank();unlock();return s;
    }
    void set_calibration_pages(bool tank,bool rpm){
        if(simulation_enabled()||!lock())return;
        client.assistants(tank,rpm);unlock();
    }
    void leave_calibration_page(){
        if(simulation_enabled()||!lock())return;
        client.assistants(false,false);leave_pending=true;unlock();
    }
    AlarmAckRequestResult request_alarm_acknowledgement(uint32_t active_mask)
    {
        Serial.printf("ALARM ACK REQUEST mask=0x%lX\n", static_cast<unsigned long>(active_mask));
        if(simulation_enabled()||!lock())return AlarmAckRequestResult::TransportUnavailable;
        const auto m=client.model();
        bool ok=m.alarm_status_valid&&(m.alarm_flags&16)&&
            client.submit(Command::AlarmAck,active_mask,m.alarm_generation);
        unlock();
        return ok?AlarmAckRequestResult::Pending:AlarmAckRequestResult::TransportUnavailable;
    }
}
