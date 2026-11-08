#pragma once
#include "modbus_client.h"
namespace svmale {
class ResponseDeadline {
public:
 void prepare(uint16_t bytes){armed_=false;expired_=false;expected_=bytes;received_=0;}
 void sent(uint32_t now){started_=now;armed_=true;expired_=false;received_=0;}
 void received(uint8_t byte){if(armed_){++received_;if(received_==2&&(byte&0x80))expected_=5;}}
 bool cutoff(uint32_t now){
  if(!armed_||uint32_t(now-started_)<250)return false;
  if(received_<expected_)expired_=true;
  return true;
 }
 bool finish(){armed_=false;return expired_;}
private:
 uint32_t started_=0;
 uint16_t expected_=0,received_=0;
 bool armed_=false,expired_=false;
};
class RequestStartDeadline {
public:
 void start(uint32_t now){started_=now;}
 bool expired(uint32_t now)const{return uint32_t(now-started_)>=500;}
private:
 uint32_t started_=0;
};
bool modbus_transport_begin();
bool modbus_transport_available();
bool modbus_transport_send(const ModbusRequest&);
bool modbus_transport_receive(ModbusResponse&);
}
