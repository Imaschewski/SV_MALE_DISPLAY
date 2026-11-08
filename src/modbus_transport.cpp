#include "modbus_transport.h"
#include <Arduino.h>
#include <ModbusClientRTU.h>
#include <freertos/queue.h>

namespace svmale {
namespace {
HardwareSerial port(1);
// eModbus times out WAIT_DATA only. Bound reads for the entire RTU reply,
// while leaving framing, CRC and inter-frame timing to the maintained library.
class DeadlineStream final:public Stream {
public:
 size_t write(uint8_t b)override{return port.write(b);}
 size_t write(const uint8_t*b,size_t n)override{return port.write(b,n);}
 void flush()override{
  port.flush();timer_.sent(millis());
 }
 int read()override{
  if(cutoff())return -1;
  int b=port.read();
  if(b>=0)timer_.received(uint8_t(b));
  return b;
 }
 int peek()override{return cutoff()?-1:port.peek();}
 int available()override{return cutoff()?0:port.available();}
 void prepare(uint16_t n){timer_.prepare(n);}
 bool finish(){bool expired=timer_.finish();while(port.available())port.read();return expired;}
private:
 bool cutoff(){
  if(!timer_.cutoff(millis()))return false;
  while(port.available())port.read();
  return true;
 }
 ResponseDeadline timer_;
} deadline;
::ModbusClientRTU master(-1,1);
QueueHandle_t replies=nullptr;
ModbusRequest request;
bool in_flight=false,ready=false;
uint32_t queued_at=0;
void response(ModbusMessage message,uint32_t token){
 ModbusResponse r;r.token=token;r.epoch=request.epoch;
 const bool expired=deadline.finish();
 const auto error=message.getError();
 if(expired||error==TIMEOUT)r.error=ResponseError::Timeout;
 else if(error==CRC_ERROR)r.error=ResponseError::Crc;
 else if(error!=SUCCESS){
  if(error<=0x0b&&message.size()==3&&message.getServerID()==1&&message.getFunctionCode()==(request.function|0x80)){
   r.error=ResponseError::Exception;r.exception=uint8_t(error);
  }else r.error=ResponseError::Frame;
 }else if(message.getServerID()!=1||message.getFunctionCode()!=request.function)r.error=ResponseError::Frame;
 else if(request.function==16){
  uint16_t address=0,count=0;
  message.get(2,address);message.get(4,count);
  if(message.size()!=6||address!=request.address||count!=9)r.error=ResponseError::Frame;
  else r.count=9;
 }else{
  if(message.size()!=3+2*request.count||message[2]!=2*request.count)r.error=ResponseError::Frame;
  else{r.count=request.count;for(unsigned i=0;i<r.count;++i)message.get(3+2*i,r.words[i]);}
 }
 if(!replies||xQueueSend(replies,&r,0)!=pdTRUE)
  Serial.println("MODBUS response queue unavailable/full; supervisor will fail request");
}
}
bool modbus_transport_begin(){
 replies=xQueueCreate(1,sizeof(ModbusResponse));
 if(!replies){Serial.println("MODBUS response queue allocation failed; transport disabled");return false;}
 port.begin(19200,SERIAL_8E1,15,16);port.setRxFIFOFull(1);
 if(port.baudRate()!=19200){Serial.println("MODBUS UART initialization failed; transport disabled");return false;}
 master.setTimeout(250);master.onResponseHandler(response);
 master.begin(static_cast<Stream&>(deadline),19200,-1,2006);
 ready=true;return true;
}
bool modbus_transport_available(){return ready;}
bool modbus_transport_send(const ModbusRequest&r){
 if(!ready||!replies||in_flight||master.pendingRequests())return false;
 request=r;deadline.prepare(r.function==16?8:5+2*r.count);
 Error error;
 if(r.function==16)error=master.addRequest(r.token,uint8_t(1),uint8_t(16),r.address,uint16_t(9),uint8_t(18),request.words);
 else error=master.addRequest(r.token,uint8_t(1),r.function,r.address,r.count);
 if(error!=SUCCESS){
  Serial.printf("MODBUS request queue rejected error=%u; request not started\n",unsigned(error));
  return false;
 }
 queued_at=millis();in_flight=true;return true;
}
bool modbus_transport_receive(ModbusResponse&r){
 if(!replies)return false;
 if(xQueueReceive(replies,&r,0)==pdTRUE){in_flight=false;return true;}
 if(in_flight&&uint32_t(millis()-queued_at)>=1000){
  Serial.println("MODBUS worker/response supervisor expired; transport disabled");
  master.end();ready=false;in_flight=false;deadline.finish();
  r={};r.token=request.token;r.epoch=request.epoch;r.error=ResponseError::Timeout;return true;
 }
 return false;
}
}
