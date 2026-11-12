#pragma once
#include "app_types.h"
#include <stddef.h>

namespace svmale {
enum class PollBlock:uint8_t{Metadata,Navigation,Utc,Rpm,Hours,Diesel,Water,Alarms,Wind,Diagnostic,Sea,Outside,Depth,Result,Tank,RpmMetadata,Firmware,Count};
struct PollDefinition{uint16_t address,count;uint32_t interval,capabilities;};
extern const PollDefinition MODBUS_POLLS[unsigned(PollBlock::Count)];
enum class Command:uint16_t{Nop=0,AlarmAck=1,SessionOpen=2,SessionClose=3,RpmFactor=0x101,RpmReference=0x102,Hours=0x103,DieselBegin=0x201,DieselCapture=0x202,DieselRepeat=0x203,DieselCommit=0x204,DieselAbort=0x205,WaterBegin=0x301,WaterCapture=0x302,WaterRepeat=0x303,WaterCommit=0x304,WaterAbort=0x305};
enum class CommandState:uint8_t{Idle,Preparing,Pending,ReadingBack,Success,Rejected,UnknownOutcome,BootChanged,Unavailable};
struct CommandResult{CommandState state=CommandState::Idle;uint8_t exception=0;Command code=Command::Nop;uint16_t result=0,detail=0;uint32_t value=0,revision=0;};
struct TankMetadata{
 uint16_t target=0,state=0,next=0,mask=0,unit=0,result=0,flags=0;
 uint32_t id=0,owner=0,revision=0;
 float capacity=NAN,points[4]={NAN,NAN,NAN,NAN};
 AppValue<float> raw;
 bool valid=false;
};
struct ModbusRequest{
 uint32_t token=0,epoch=0;
 uint8_t function=4;
 uint16_t address=0,count=0,words[9]={};
};
enum class ResponseError:uint8_t{None,Timeout,Crc,Frame,Exception,NotStarted};
struct ModbusResponse{
 uint32_t token=0,epoch=0;
 ResponseError error=ResponseError::None;
 uint8_t exception=0;
 uint16_t count=0,words[28]={};
};
uint32_t modbus_u32(const uint16_t*);
uint64_t modbus_u64(const uint16_t*);
float modbus_float(const uint16_t*);
uint32_t modbus_float_bits(float);
bool encode_command_quantity(double value,double scale,uint32_t& argument);
uint32_t displayed_source_age(const ValueMetadata&,uint32_t now);
bool decode_modbus_block(PollBlock,const uint16_t*,size_t,uint32_t,AppModel&,TankMetadata&);
class ModbusClient {
public:
 using PersistSession=bool(*)(uint32_t);
 using ReportError=void(*)(const char*);
 void begin(uint32_t stored,PersistSession persist,ReportError report=nullptr);
 void transport_unavailable();
 bool next(uint32_t now,ModbusRequest&);
 void complete(uint32_t now,const ModbusResponse&);
 bool submit(Command,uint32_t argument=0,uint16_t generation=0);
 void assistants(bool tank,bool rpm){tank_active_=tank;rpm_active_=rpm;}
 AppModel model()const;
 TankMetadata tank()const{auto t=tank_;t.valid=t.valid&&polls_[14].link==LinkState::Fresh&&!down_;return t;}
 const CommandResult& command()const{return outcome_;}
 LinkState link()const{return down_?LinkState::Down:LinkState::Fresh;}
 LinkState block_link(PollBlock b)const{return polls_[static_cast<unsigned>(b)].link;}
 uint32_t data_errors()const{return data_errors_;}
private:
 struct PollState{uint32_t due=0;uint8_t failures=0;LinkState link=LinkState::Unavailable;bool seen=false,absent=false,due_now=true;};
 PollState polls_[unsigned(PollBlock::Count)];
 AppModel model_;
 TankMetadata tank_;
 ModbusRequest active_,command_request_;
 CommandResult outcome_;
 PersistSession persist_=nullptr;
 ReportError report_=nullptr;
 uint32_t stored_=0,session_=0,server_session_=0,epoch_=1,token_=0;
 uint32_t command_started_=0,retry_due_=0,probe_due_=0;
 uint32_t data_errors_=0;
 uint16_t sequence_=0;
 uint8_t cursor_=0,failures_=0,attempt_=0;
 int active_block_=-1;
 bool busy_=false,retry_=false,down_=false,version_=false,opening_=false;
 bool pending_=false,lost_write_=false,write_retry_=false,readback_=false;
 bool tank_active_=false,rpm_active_=false,prepare_=false;
 bool active_preparation_=false;
 bool commands_disabled_=false;
 bool probe_due_now_=true;
 uint8_t prepare_step_=0;
 Command queued_code_=Command::Nop;
 uint32_t queued_argument_=0;
 uint16_t queued_generation_=0;
 void stale_all();
 void observe_boot_change(uint32_t);
 void build_command(Command,uint32_t,uint16_t);
 void finish_poll(uint32_t,bool,bool);
 void process_result(uint32_t,const uint16_t*);
 void start_user_command(uint32_t);
 bool readback_matches(PollBlock)const;
 int preparation_block()const;
};
}
