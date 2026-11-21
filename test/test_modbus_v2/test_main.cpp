#include <unity.h>
#include "modbus_client.h"
#include "app_model_adapter.h"
#include "meteo_history.h"
#include "modbus_transport.h"
#include "firmware_diagnostics.h"
#include "ui.h"
#include <cstring>
#include <cmath>
using namespace svmale;
void setUp(){}
void tearDown(){}
static uint32_t saved=0;
static bool persist(uint32_t id){saved=id;return true;}
static bool fail_persist(uint32_t){return false;}
static unsigned persist_attempts=0;
static bool committed_but_unverified(uint32_t id){saved=id;++persist_attempts;return false;}
static unsigned errors=0;
static void report_error(const char*){++errors;}
static void put(uint16_t*w,uint32_t v){w[0]=v>>16;w[1]=v;}
static ModbusResponse response(const ModbusRequest&r){
 ModbusResponse a;a.token=r.token;a.epoch=r.epoch;a.count=r.count;
 if(r.address==0){a.words[0]=2;a.words[2]=17;a.words[5]=7;put(a.words+6,0xfffff);a.words[8]=2;put(a.words+10,UINT32_MAX);}
 if(r.function==4&&r.address==0x100)put(a.words,7);
 if(r.function==4&&r.address==0xd0){a.words[0]=4;a.words[1]=5;a.words[2]=6;put(a.words+3,0x04ef8adb);a.words[5]=3;}
 return a;
}
static ModbusRequest next(ModbusClient&c,uint32_t&now){
 ModbusRequest r;for(int i=0;i<1000;++i){if(c.next(now,r))return r;++now;}
 TEST_FAIL_MESSAGE("No scheduled request");return r;
}
static ModbusRequest seek(ModbusClient&c,uint16_t address,uint32_t&now,bool read_only=false){
 for(int i=0;i<300;++i){auto r=next(c,now);if(read_only)TEST_ASSERT_EQUAL(4,r.function);if(r.address==address)return r;c.complete(now,response(r));}
 TEST_FAIL_MESSAGE("Requested block starved");return {};
}
static ModbusRequest open(ModbusClient&c,uint32_t&now,Command cmd=Command::Nop,uint32_t argument=0){
 TEST_ASSERT_TRUE(c.submit(cmd,argument));
 for(int i=0;i<8;++i){
  auto r=next(c,now);
  if(r.function==16){TEST_ASSERT_EQUAL(0,r.words[0]);TEST_ASSERT_EQUAL(2,r.words[1]);return r;}
  TEST_ASSERT_TRUE(r.function==4||r.function==3);c.complete(now,response(r));
 }
 TEST_FAIL_MESSAGE("No session write after complete preparation");return {};
}
static ModbusResponse terminal(const ModbusRequest&cmd,const ModbusRequest&query,uint16_t result=1,uint32_t value=0){
 auto a=response(query);const uint16_t*w=cmd.words;
 put(a.words,modbus_u32(w+4));put(a.words+2,modbus_u32(w+6));a.words[4]=w[0];a.words[5]=w[1];put(a.words+6,modbus_u32(w+2));
 a.words[8]=2;a.words[9]=result;put(a.words+11,value);a.words[13]=w[8];return a;
}
static ModbusRequest accept_open(ModbusClient&c,uint32_t&now,Command code=Command::Nop,uint32_t arg=0){
 auto command=open(c,now,code,arg);c.complete(now,response(command));
 auto query=seek(c,0x100,now);c.complete(now,terminal(command,query,1,modbus_u32(command.words+6)));
 return next(c,now);
}
void words_and_ages(){
 uint16_t w[]={0x0123,0x4567,0x89ab,0xcdef};
 TEST_ASSERT_EQUAL_HEX32(0x01234567,modbus_u32(w));
 TEST_ASSERT_EQUAL_UINT64(0x0123456789abcdefULL,modbus_u64(w));
 uint16_t f[]={0x3f80,0};TEST_ASSERT_EQUAL_FLOAT(1,modbus_float(f));TEST_ASSERT_EQUAL_HEX32(0x3f800000,modbus_float_bits(1));
 ValueMetadata md;md.has_timestamp=true;md.timestamp_ms=0xfffffff0;md.source_age_s=8;
 TEST_ASSERT_EQUAL(8,displayed_source_age(md,16));
 md.source_age_s=UINT32_MAX-2;TEST_ASSERT_EQUAL(UINT32_MAX-1,displayed_source_age(md,4000));
 md.source_age_s=UINT32_MAX;TEST_ASSERT_EQUAL(UINT32_MAX,displayed_source_age(md,1));
}
void full_response_deadline_no_serial_simulation(){
 ResponseDeadline deadline;
 deadline.prepare(61);deadline.sent(100);
 TEST_ASSERT_FALSE(deadline.cutoff(349));deadline.received(1);deadline.received(4);
 for(int i=0;i<50;++i)deadline.received(0);
 TEST_ASSERT_TRUE(deadline.cutoff(350));TEST_ASSERT_TRUE(deadline.finish());
 deadline.prepare(8);deadline.sent(0xfffffff0u);
 for(int i=0;i<8;++i)deadline.received(i==1?16:1);
 TEST_ASSERT_TRUE(deadline.cutoff(300));TEST_ASSERT_FALSE(deadline.finish());
 deadline.prepare(61);deadline.sent(100);
 deadline.received(1);deadline.received(0x84);deadline.received(6);deadline.received(0);deadline.received(0);
 TEST_ASSERT_TRUE(deadline.cutoff(400));TEST_ASSERT_FALSE(deadline.finish());
 deadline.prepare(61);deadline.sent(100);TEST_ASSERT_TRUE(deadline.cutoff(350));
 for(int i=0;i<61;++i)deadline.received(0);
 TEST_ASSERT_TRUE(deadline.finish());
}
void decoder_quality_and_zero(){
 AppModel m;TankMetadata t;uint16_t w[28]={};
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Rpm,w,9,1,m,t));
 float v=1;TEST_ASSERT_TRUE(m.engine_rpm.try_get(v));TEST_ASSERT_EQUAL_FLOAT(0,v);
 w[0]=w[1]=0xffff;TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Rpm,w,9,2,m,t));TEST_ASSERT_FALSE(m.engine_rpm.available());
 w[2]=w[6]=2;w[5]=0xffff;put(w+3,UINT32_MAX);put(w+7,UINT32_MAX);
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Rpm,w,9,3,m,t));TEST_ASSERT_FALSE(m.engine_rpm.available());
 w[2]=77;TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Rpm,w,9,4,m,t));
 TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Rpm,w,8,5,m,t));
}
void navigation_signed_and_utc(){
 AppModel m;TankMetadata t;uint16_t w[28]={};
 put(w,uint32_t(-331234567));put(w+2,1512345678);
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Navigation,w,11,100,m,t));
 GeoPosition p;TEST_ASSERT_TRUE(m.position.try_get(p));TEST_ASSERT_FLOAT_WITHIN(.00001,-33.1234567,p.latitude_degrees);
 memset(w,0,sizeof(w));uint64_t utc=1790899200000ULL;put(w,utc>>32);put(w+2,utc);w[7]=uint16_t(-60);put(w+5,4000);
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Utc,w,11,100,m,t));
 Model ui;adapt_real_app_model(m,1100,ui);TEST_ASSERT_EQUAL_UINT64(utc+1000,ui.utc_timestamp_ms);TEST_ASSERT_TRUE(ui.local_time_valid);
 w[7]=0x8000;TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Utc,w,11,1200,m,t));
 TEST_ASSERT_FALSE(m.local_utc_offset_valid);
}
void tanks_environment_wind_and_float(){
 AppModel m;TankMetadata t;uint16_t w[28]={};
 put(w,12345);w[5]=5012;put(w+9,28000);w[14]=2;
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Diesel,w,15,1,m,t));
 float v;TEST_ASSERT_TRUE(m.diesel_liters.try_get(v));TEST_ASSERT_FLOAT_WITHIN(.001,123.45,v);
 TEST_ASSERT_TRUE(m.diesel_capacity_liters.try_get(v));TEST_ASSERT_EQUAL_FLOAT(280,v);
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Water,w,15,1,m,t));w[5]=10001;
 TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Water,w,15,2,m,t));
 memset(w,0,sizeof(w));w[0]=10132;w[4]=uint16_t(-123);w[8]=7525;
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Outside,w,12,1,m,t));TEST_ASSERT_TRUE(m.outside_temperature_celsius.try_get(v));TEST_ASSERT_FLOAT_WITHIN(.001,-12.3,v);
 memset(w,0,sizeof(w));w[4]=3599;TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Wind,w,16,1,m,t));w[4]=3600;
 TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Wind,w,16,1,m,t));
 memset(w,0,sizeof(w));put(w,modbus_float_bits(.0075f));put(w+5,12000);
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::RpmMetadata,w,12,1,m,t));TEST_ASSERT_TRUE(m.rpm_factor.try_get(v));TEST_ASSERT_EQUAL_FLOAT(.0075,v);
 put(w,0x7fc00000);TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::RpmMetadata,w,12,1,m,t));
 memset(w,0,sizeof(w));put(w,123456);TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Depth,w,5,1,m,t));TEST_ASSERT_TRUE(m.depth_meters.try_get(v));TEST_ASSERT_FLOAT_WITHIN(.01,1234.56,v);
 w[5]=uint16_t(-200);TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Hours,w,9,1,m,t));TEST_ASSERT_TRUE(m.engine_exhaust_temperature_celsius.try_get(v));TEST_ASSERT_EQUAL_FLOAT(-20,v);
}
void sea_status_and_history(){
 AppModel m;TankMetadata t;uint16_t w[14]={100,120,50,2,1,0,7,uint16_t(-123),0,0,0,0,0,1};
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Sea,w,14,100,m,t));float v;TEST_ASSERT_TRUE(m.roll_degrees.try_get(v));TEST_ASSERT_FLOAT_WITHIN(.001,-12.3,v);
 Model ui;adapt_real_app_model(m,100,ui);TEST_ASSERT_TRUE(ui.significant_wave_height_m.available());
 meteo_history_init();meteo_history_tick(ui,100);MeteoHistorySample s;meteo_history_get(0,s);TEST_ASSERT_TRUE(s.valid&METEO_VALID_WAVE);
 w[4]=2;decode_modbus_block(PollBlock::Sea,w,14,200,m,t);adapt_real_app_model(m,200,ui);
 TEST_ASSERT_FALSE(ui.significant_wave_height_m.available());TEST_ASSERT_TRUE(ui.roll_degrees.available());
 meteo_history_tick(ui,60100);meteo_history_get(0,s);TEST_ASSERT_FALSE(s.valid&METEO_VALID_WAVE);
 w[4]=4;w[9]=w[10]=2;decode_modbus_block(PollBlock::Sea,w,14,300,m,t);adapt_real_app_model(m,300,ui);TEST_ASSERT_TRUE(ui.wave_height_m.available());TEST_ASSERT_FALSE(ui.wave_period_s.available());
 w[4]=90;TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Sea,w,14,300,m,t));adapt_real_app_model(m,300,ui);TEST_ASSERT_FALSE(ui.wave_height_m.available());
}
void scheduler_all_blocks_and_no_overlap(){
 ModbusClient c;c.begin(0,persist);c.assistants(true,true);uint32_t now=0;bool seen[unsigned(PollBlock::Count)]={};
 for(unsigned i=0;i<unsigned(PollBlock::Count);++i){auto r=next(c,now);ModbusRequest ignored;TEST_ASSERT_FALSE(c.next(now,ignored));
  bool found=false;for(unsigned b=0;b<unsigned(PollBlock::Count);++b)if(MODBUS_POLLS[b].address==r.address){TEST_ASSERT_EQUAL(MODBUS_POLLS[b].count,r.count);seen[b]=true;found=true;}
  TEST_ASSERT_TRUE(found);c.complete(now,response(r));
 }
 for(unsigned i=0;i<unsigned(PollBlock::Count);++i)if(i!=13)TEST_ASSERT_TRUE(seen[i]);
 TEST_ASSERT_FALSE(seen[13]);
 TEST_ASSERT_EQUAL(14,MODBUS_POLLS[10].count);TEST_ASSERT_EQUAL(500,MODBUS_POLLS[10].interval);
}
void retry_and_link_down_recovery(){
 ModbusClient c;c.begin(0,persist);uint32_t now=0;
 for(int i=0;i<3;++i){auto r=next(c,now);auto a=response(r);a.error=ResponseError::Timeout;c.complete(now,a);
  ModbusRequest retry;TEST_ASSERT_FALSE(c.next(now+49,retry));now+=50;TEST_ASSERT_TRUE(c.next(now,retry));
  TEST_ASSERT_EQUAL(r.address,retry.address);a=response(retry);a.error=ResponseError::Crc;c.complete(now,a);
 }
 TEST_ASSERT_EQUAL(int(LinkState::Down),int(c.link()));TEST_ASSERT_FALSE(c.submit(Command::Hours,100));
 now+=1000;auto probe=next(c,now);TEST_ASSERT_EQUAL(0x93,probe.address);TEST_ASSERT_EQUAL(2,probe.count);
 c.complete(now,response(probe));TEST_ASSERT_EQUAL(int(LinkState::Fresh),int(c.link()));
 TEST_ASSERT_EQUAL(int(LinkState::Stale),int(c.block_link(PollBlock::Sea)));
 auto meta=next(c,now);TEST_ASSERT_EQUAL(0,meta.address);c.complete(now,response(meta));
 TEST_ASSERT_EQUAL(int(LinkState::Fresh),int(c.block_link(PollBlock::Metadata)));
 TEST_ASSERT_EQUAL(int(LinkState::Stale),int(c.block_link(PollBlock::Sea)));
}
void exceptions_reachability_and_block_stale(){
 ModbusClient c;c.begin(0,persist);uint32_t now=0;
 for(int i=0;i<3;++i){auto r=seek(c,0x30,now);auto a=response(r);a.error=ResponseError::Exception;a.exception=3;c.complete(now,a);now+=500;}
 TEST_ASSERT_EQUAL(int(LinkState::Stale),int(c.block_link(PollBlock::Rpm)));TEST_ASSERT_EQUAL(int(LinkState::Fresh),int(c.link()));
 auto r=seek(c,0x30,now);auto a=response(r);a.words[2]=79;c.complete(now,a);
 TEST_ASSERT_EQUAL(int(LinkState::Fresh),int(c.block_link(PollBlock::Rpm)));TEST_ASSERT_TRUE(c.data_errors()>0);
 TEST_ASSERT_FALSE(c.model().engine_rpm.available());
}
void alarm_real_cache(){
 AppModel m;TankMetadata t;uint16_t w[11]={0,17,0,1,65535,23,0,0,0,0,16};
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,1,m,t));TEST_ASSERT_TRUE(m.real_alarm_cached);
 Model ui;adapt_real_app_model(m,1,ui);TEST_ASSERT_EQUAL(17,ui.active);TEST_ASSERT_TRUE(ui.alarm_ack_enabled);
 w[6]=2;w[1]=w[3]=0;w[5]=0;TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,2,m,t));
 adapt_real_app_model(m,2,ui);TEST_ASSERT_EQUAL(17,ui.active);TEST_ASSERT_FALSE(ui.alarm_ack_enabled);TEST_ASSERT_FALSE(ui.alarm_status_valid);
 w[6]=0;w[5]=17;w[10]=0;TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,3,m,t));adapt_real_app_model(m,3,ui);TEST_ASSERT_EQUAL(0,ui.active);
 AppModel fresh;w[6]=2;decode_modbus_block(PollBlock::Alarms,w,11,1,fresh,t);TEST_ASSERT_FALSE(fresh.real_alarm_cached);
}
void session_and_fc16_not_success(){
 ModbusClient c;c.begin(90,persist);uint32_t now=0;
 auto write=accept_open(c,now,Command::Hours,12345);TEST_ASSERT_EQUAL(1,write.words[0]);TEST_ASSERT_EQUAL(91,saved);
 TEST_ASSERT_EQUAL(9,write.count);TEST_ASSERT_EQUAL(7,modbus_u32(write.words+4));
 c.complete(now,response(write));TEST_ASSERT_EQUAL(int(CommandState::Pending),int(c.command().state));
 auto q=seek(c,0x100,now);auto wrong=terminal(write,q);wrong.words[13]=1;c.complete(now,wrong);
 TEST_ASSERT_EQUAL(int(CommandState::Pending),int(c.command().state));now+=100;
 q=seek(c,0x100,now);c.complete(now,terminal(write,q,1,12345));
 TEST_ASSERT_EQUAL(int(CommandState::ReadingBack),int(c.command().state));
 auto h=seek(c,0x40,now);auto a=response(h);put(a.words,12345);c.complete(now,a);
 TEST_ASSERT_EQUAL(int(CommandState::Success),int(c.command().state));
}
void lost_write_inspects_and_identical_retry(){
 ModbusClient c;c.begin(0,persist);uint32_t now=0;auto w=accept_open(c,now,Command::Hours,50);
 auto a=response(w);a.error=ResponseError::Timeout;c.complete(now,a);
 auto q=seek(c,0x100,now);TEST_ASSERT_EQUAL(4,q.function);c.complete(now,response(q));
 now+=50;auto retry=next(c,now);TEST_ASSERT_EQUAL(16,retry.function);TEST_ASSERT_EQUAL_MEMORY(w.words,retry.words,sizeof(w.words));
 c.complete(now,response(retry));now+=100;
 q=seek(c,0x100,now);c.complete(now,terminal(w,q,12));
 TEST_ASSERT_EQUAL(int(CommandState::Rejected),int(c.command().state));TEST_ASSERT_EQUAL(12,c.command().result);
}
void unknown_and_boot_change(){
 ModbusClient c;c.begin(0,persist);uint32_t now=0;auto w=accept_open(c,now,Command::Hours,999);
 c.complete(now,response(w));now=11000;auto r=next(c,now);c.complete(now,response(r));
 TEST_ASSERT_EQUAL(int(CommandState::UnknownOutcome),int(c.command().state));TEST_ASSERT_FALSE(c.submit(Command::Hours,123));
 auto meta=seek(c,0,now);auto a=response(meta);a.words[5]=8;c.complete(now,a);
 TEST_ASSERT_EQUAL(int(CommandState::BootChanged),int(c.command().state));TEST_ASSERT_EQUAL(8,c.model().boot_id);
}
void stale_callback_and_persistence_exhaustion(){
 ModbusClient c;c.begin(UINT32_MAX,persist);uint32_t now=0;
 TEST_ASSERT_TRUE(c.submit(Command::Hours,1));for(int i=0;i<3;++i){auto r=next(c,now);auto a=response(r);c.complete(now,a);}
 for(int i=0;i<2;++i){auto r=next(c,now);c.complete(now,response(r));}
 TEST_ASSERT_EQUAL(int(CommandState::Unavailable),int(c.command().state));
 ModbusClient d;d.begin(0,fail_persist);now=0;d.submit(Command::Nop);
 auto r=next(d,now);auto a=response(r);++a.epoch;d.complete(now,a);ModbusRequest another;TEST_ASSERT_FALSE(d.next(now,another));
 d.complete(now,response(r));for(int i=0;i<2;++i){r=next(d,now);d.complete(now,response(r));}
 TEST_ASSERT_EQUAL(int(CommandState::Unavailable),int(d.command().state));
}
void tank_metadata_and_point_flags(){
 AppModel m;TankMetadata t;uint16_t w[28]={};w[0]=3;w[1]=1;w[2]=1;w[3]=1;put(w+4,101);put(w+6,19);put(w+8,22000);
 put(w+10,modbus_float_bits(95));w[15]=1;put(w+16,modbus_float_bits(100));w[27]=3;
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Tank,w,28,1,m,t));TEST_ASSERT_EQUAL(101,t.id);TEST_ASSERT_EQUAL_FLOAT(220,t.capacity);
 float f;TEST_ASSERT_TRUE(t.raw.try_get(f));TEST_ASSERT_EQUAL_FLOAT(95,f);TEST_ASSERT_EQUAL_FLOAT(100,t.points[0]);
 w[3]=3;put(w+18,0x7fc00000);TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Tank,w,28,2,m,t));TEST_ASSERT_FALSE(t.valid);
}
void capabilities_skip_only_genuine_unavailable(){
 ModbusClient c;c.begin(0,persist);uint32_t now=0;
 auto r=next(c,now);auto a=response(r);put(a.words+6,0);c.complete(now,a);
 r=seek(c,0x30,now);a=response(r);a.words[2]=a.words[6]=2;
 a.words[0]=a.words[1]=a.words[5]=0xffff;put(a.words+3,UINT32_MAX);put(a.words+7,UINT32_MAX);c.complete(now,a);
 now+=6000;
 for(int i=0;i<40;++i){
  r=next(c,now);TEST_ASSERT_NOT_EQUAL(0x30,r.address);a=response(r);
  if(r.address==0)put(a.words+6,0);
  c.complete(now,a);
 }
 r=seek(c,0,now);a=response(r);put(a.words+6,1);c.complete(now,a);
 r=seek(c,0x30,now);TEST_ASSERT_EQUAL(0x30,r.address);c.complete(now,response(r));
 TEST_ASSERT_TRUE(c.model().engine_rpm.available());
}
void real_client_alarm_stale_history_and_recovery(){
 ModbusClient c;c.begin(0,persist);uint32_t now=0;
 auto r=seek(c,0x70,now);auto a=response(r);a.words[1]=1;a.words[5]=23;a.words[10]=1;c.complete(now,a);
 Model ui;adapt_real_app_model(c.model(),now,ui);TEST_ASSERT_EQUAL(1,ui.active);TEST_ASSERT_TRUE(ui.alarm_status_valid);
 for(int i=0;i<3;++i){
  now+=500;r=seek(c,0x70,now);a=response(r);a.error=ResponseError::Exception;a.exception=2;c.complete(now,a);
 }
 adapt_real_app_model(c.model(),now,ui);TEST_ASSERT_EQUAL(1,ui.active);TEST_ASSERT_FALSE(ui.alarm_status_valid);TEST_ASSERT_FALSE(ui.alarm_ack_enabled);
 r=seek(c,0xb0,now);a=response(r);a.words[0]=10132;c.complete(now,a);
 adapt_real_app_model(c.model(),now,ui);TEST_ASSERT_TRUE(ui.meteo_valid&METEO_VALID_PRESSURE);
 meteo_history_init();meteo_history_tick(ui,0);
 for(int i=0;i<3;++i){now+=1000;r=seek(c,0xb0,now);a=response(r);a.error=ResponseError::Exception;a.exception=2;c.complete(now,a);}
 adapt_real_app_model(c.model(),now,ui);TEST_ASSERT_FALSE(ui.meteo_valid&METEO_VALID_PRESSURE);
 meteo_history_tick(ui,60000);MeteoHistorySample s;meteo_history_get(0,s);TEST_ASSERT_FALSE(s.valid&METEO_VALID_PRESSURE);
}
void busy_exception_one_retry_and_invalid_version(){
 ModbusClient c;c.begin(0,persist);uint32_t now=0;auto r=next(c,now);auto a=response(r);
 a.error=ResponseError::Exception;a.exception=6;c.complete(now,a);
 now+=50;auto repeat=next(c,now);TEST_ASSERT_EQUAL(r.address,repeat.address);
 a=response(repeat);a.words[0]=3;c.complete(now,a);
 auto rpm=seek(c,0x30,now);c.complete(now,response(rpm));TEST_ASSERT_FALSE(c.model().engine_rpm.available());
 TEST_ASSERT_TRUE(c.submit(Command::Hours,100));
 r=next(c,now);a=response(r);a.words[0]=3;c.complete(now,a);
 r=next(c,now);c.complete(now,response(r));r=next(c,now);c.complete(now,response(r));
 for(int i=0;i<2;++i){r=next(c,now);c.complete(now,response(r));}
 TEST_ASSERT_EQUAL(int(CommandState::Unavailable),int(c.command().state));
}
void all_command_paths_and_exact_keys(){
 const Command codes[]={Command::SessionOpen,Command::AlarmAck,Command::RpmFactor,Command::RpmReference,
  Command::Hours,Command::DieselBegin,Command::DieselCapture,Command::DieselRepeat,Command::DieselCommit,
  Command::DieselAbort,Command::WaterBegin,Command::WaterCapture,Command::WaterRepeat,Command::WaterCommit,
  Command::WaterAbort,Command::Nop,Command::SessionClose};
 ModbusClient c;c.begin(0,persist);uint32_t now=0;uint16_t sequence=0;
 for(auto code:codes){
  TEST_ASSERT_TRUE(c.submit(code,code==Command::SessionOpen||code==Command::SessionClose||code==Command::Nop?0:33,code==Command::AlarmAck?65535:0));
  ModbusRequest w;
  for(int i=0;i<8;++i){w=next(c,now);if(w.function==16)break;c.complete(now,response(w));}
  TEST_ASSERT_EQUAL(16,w.function);TEST_ASSERT_EQUAL(uint16_t(code),w.words[1]);
  TEST_ASSERT_EQUAL(code==Command::SessionOpen?0:++sequence,w.words[0]);TEST_ASSERT_EQUAL(9,w.count);
  c.complete(now,response(w));TEST_ASSERT_EQUAL(int(CommandState::Pending),int(c.command().state));
  auto q=seek(c,0x100,now);auto a=terminal(w,q,code==Command::Nop?0:code==Command::SessionOpen||code==Command::SessionClose?1:3);
  ++a.words[6];c.complete(now,a);TEST_ASSERT_EQUAL(int(CommandState::Pending),int(c.command().state));
  now+=100;q=seek(c,0x100,now);c.complete(now,terminal(w,q,code==Command::Nop?0:code==Command::SessionOpen||code==Command::SessionClose?1:3,
      code==Command::SessionOpen?modbus_u32(w.words+6):0));
  TEST_ASSERT_TRUE(c.command().state==CommandState::Success||c.command().state==CommandState::Rejected);
 }
}
void sequence_65535_no_wrap_and_session_monotonic(){
 ModbusClient c;c.begin(98,persist);uint32_t now=0;
 auto w=accept_open(c,now);TEST_ASSERT_EQUAL(99,saved);
 for(unsigned seq=1;seq<=65535;++seq){
  if(seq!=1){
   TEST_ASSERT_TRUE(c.submit(Command::Nop));
   for(int i=0;i<3;++i){auto r=next(c,now);c.complete(now,response(r));}
   w=next(c,now);
  }
  TEST_ASSERT_EQUAL(seq,w.words[0]);TEST_ASSERT_EQUAL(0,w.words[1]);
  c.complete(now,response(w));auto q=seek(c,0x100,now);c.complete(now,terminal(w,q,0));
  TEST_ASSERT_EQUAL(int(CommandState::Success),int(c.command().state));
 }
 TEST_ASSERT_TRUE(c.submit(Command::Nop));for(int i=0;i<3;++i){auto r=next(c,now);c.complete(now,response(r));}
 w=next(c,now);TEST_ASSERT_EQUAL(0,w.words[0]);TEST_ASSERT_EQUAL(2,w.words[1]);TEST_ASSERT_EQUAL(100,saved);
}
void submit_during_poll_does_not_skip_boot_preparation(){
 ModbusClient c;c.begin(0,persist);uint32_t now=0;
 auto rpm=seek(c,0x30,now);
 TEST_ASSERT_TRUE(c.submit(Command::Hours,100));
 c.complete(now,response(rpm));
 auto metadata=next(c,now);TEST_ASSERT_EQUAL(0,metadata.address);c.complete(now,response(metadata));
 auto result=next(c,now);TEST_ASSERT_EQUAL(0x100,result.address);c.complete(now,response(result));
 auto holding=next(c,now);TEST_ASSERT_EQUAL(3,holding.function);c.complete(now,response(holding));
 auto hours=next(c,now);TEST_ASSERT_EQUAL(0x40,hours.address);c.complete(now,response(hours));
 auto factor=next(c,now);TEST_ASSERT_EQUAL(0x230,factor.address);c.complete(now,response(factor));
 auto opening=next(c,now);TEST_ASSERT_EQUAL(16,opening.function);TEST_ASSERT_EQUAL(2,opening.words[1]);
}
void fc16_busy_retry_stable_key_and_rejection(){
 ModbusClient c;c.begin(40,persist);uint32_t now=0;
 auto write=accept_open(c,now,Command::Hours,12345);
 auto busy=response(write);busy.error=ResponseError::Exception;busy.exception=6;c.complete(now,busy);
 ModbusRequest repeat;TEST_ASSERT_FALSE(c.next(now+49,repeat));now+=50;TEST_ASSERT_TRUE(c.next(now,repeat));
 TEST_ASSERT_EQUAL(16,repeat.function);TEST_ASSERT_EQUAL(write.address,repeat.address);
 TEST_ASSERT_EQUAL_MEMORY(write.words,repeat.words,sizeof(write.words));TEST_ASSERT_NOT_EQUAL(write.token,repeat.token);
 auto again=response(repeat);again.error=ResponseError::Exception;again.exception=6;c.complete(now,again);
 TEST_ASSERT_EQUAL(int(CommandState::Rejected),int(c.command().state));TEST_ASSERT_EQUAL(6,c.command().exception);
 TEST_ASSERT_EQUAL(0,c.command().result);TEST_ASSERT_EQUAL(0,c.command().detail);
 TEST_ASSERT_EQUAL(int(LinkState::Fresh),int(c.link()));
 now+=11000;auto opening=open(c,now,Command::Hours,54321);
 TEST_ASSERT_EQUAL(0,opening.words[0]);TEST_ASSERT_EQUAL(2,opening.words[1]);
 TEST_ASSERT_EQUAL_UINT32(modbus_u32(write.words+6)+1,modbus_u32(opening.words+6));
 TEST_ASSERT_EQUAL_UINT32(modbus_u32(opening.words+6),saved);
 c.complete(now,response(opening));auto q=seek(c,0x100,now);c.complete(now,terminal(opening,q,1,saved));
 auto fresh=next(c,now);TEST_ASSERT_EQUAL(1,fresh.words[0]);TEST_ASSERT_EQUAL(0x103,fresh.words[1]);
}
void fc16_busy_then_accepted_and_open_busy(){
 ModbusClient c;c.begin(0,persist);uint32_t now=0;
 auto write=accept_open(c,now);auto a=response(write);a.error=ResponseError::Exception;a.exception=6;c.complete(now,a);
 now+=50;auto retry=next(c,now);TEST_ASSERT_EQUAL_MEMORY(write.words,retry.words,sizeof(write.words));
 c.complete(now,response(retry));auto q=seek(c,0x100,now);c.complete(now,terminal(write,q,0));
 TEST_ASSERT_EQUAL(int(CommandState::Success),int(c.command().state));
 ModbusClient d;d.begin(0,persist);now=0;write=open(d,now);
 a=response(write);a.error=ResponseError::Exception;a.exception=6;d.complete(now,a);
 now+=11000;retry=next(d,now);TEST_ASSERT_EQUAL_MEMORY(write.words,retry.words,sizeof(write.words));
 TEST_ASSERT_EQUAL(int(CommandState::Pending),int(d.command().state));
 a=response(retry);a.error=ResponseError::Exception;a.exception=6;d.complete(now,a);
 TEST_ASSERT_EQUAL(int(CommandState::Rejected),int(d.command().state));
 auto new_open=open(d,now);TEST_ASSERT_EQUAL(0,new_open.words[0]);TEST_ASSERT_EQUAL(2,new_open.words[1]);
 TEST_ASSERT_GREATER_THAN(modbus_u32(write.words+6),modbus_u32(new_open.words+6));
}
void rpm_quality_age_consistency_and_data_error(){
 AppModel m;TankMetadata t;uint16_t w[9]={};
 for(uint16_t q=1;q<=2;++q){
  w[2]=q;w[6]=0;
  TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Rpm,w,9,1,m,t));
  TEST_ASSERT_FALSE(m.engine_running.available());TEST_ASSERT_EQUAL(int(ValueValidity::Invalid),int(m.engine_running.metadata().validity));
 }
 w[2]=w[6]=0;put(w+3,4);put(w+7,3);
 TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Rpm,w,9,1,m,t));TEST_ASSERT_FALSE(m.engine_running.available());
 put(w+7,4);TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Rpm,w,9,1,m,t));TEST_ASSERT_TRUE(m.engine_running.available());
 w[2]=w[6]=3;TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Rpm,w,9,1,m,t));TEST_ASSERT_FALSE(m.engine_running.available());
 ModbusClient c;c.begin(0,persist);uint32_t now=0;auto r=seek(c,0x30,now);
 auto a=response(r);a.words[2]=2;c.complete(now,a);
 TEST_ASSERT_EQUAL(1,c.data_errors());TEST_ASSERT_EQUAL(int(LinkState::Fresh),int(c.block_link(PollBlock::Rpm)));
 TEST_ASSERT_FALSE(c.model().engine_running.available());
}
void n2k_activity_age_boundaries(){
 AppModel m;TankMetadata t;uint16_t w[12]={2,0,17,0,0,7,0,0,1,0,0,0};
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Metadata,w,12,1,m,t));TEST_ASSERT_TRUE(m.n2k_status_valid);
 put(w+10,4);TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Metadata,w,12,1,m,t));
 put(w+10,5);TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Metadata,w,12,1,m,t));TEST_ASSERT_FALSE(m.n2k_status_valid);
 put(w+10,UINT32_MAX);TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Metadata,w,12,1,m,t));
 Model ui;adapt_real_app_model(m,1,ui);TEST_ASSERT_FALSE(ui.n2k);
 w[8]=2;TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Metadata,w,12,1,m,t));TEST_ASSERT_TRUE(m.n2k_status_valid);TEST_ASSERT_FALSE(m.n2k_status_active);
 put(w+10,5);TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Metadata,w,12,1,m,t));
 put(w+10,4);TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Metadata,w,12,1,m,t));TEST_ASSERT_FALSE(m.n2k_status_valid);
 put(w+10,0);TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Metadata,w,12,1,m,t));
}
void full_range_command_conversion(){
 uint32_t argument=99;
 TEST_ASSERT_TRUE(encode_command_quantity(30000000.0,100,argument));TEST_ASSERT_EQUAL_UINT32(3000000000u,argument);
 TEST_ASSERT_TRUE(encode_command_quantity(300000000.0,10,argument));TEST_ASSERT_EQUAL_UINT32(3000000000u,argument);
 TEST_ASSERT_TRUE(encode_command_quantity(double(UINT32_MAX)-1.0,1,argument));TEST_ASSERT_EQUAL_UINT32(UINT32_MAX-1,argument);
 TEST_ASSERT_FALSE(encode_command_quantity(double(UINT32_MAX)-.4,1,argument));
 TEST_ASSERT_FALSE(encode_command_quantity(double(UINT32_MAX),1,argument));
 TEST_ASSERT_FALSE(encode_command_quantity(double(UINT32_MAX)+1,1,argument));
 TEST_ASSERT_FALSE(encode_command_quantity(NAN,100,argument));TEST_ASSERT_FALSE(encode_command_quantity(INFINITY,10,argument));
 TEST_ASSERT_FALSE(encode_command_quantity(-1,100,argument));TEST_ASSERT_FALSE(encode_command_quantity(1,NAN,argument));
 TEST_ASSERT_TRUE(encode_command_quantity(12.345,100,argument));TEST_ASSERT_EQUAL_UINT32(1235,argument);
 TEST_ASSERT_TRUE(encode_command_quantity(0,100,argument));TEST_ASSERT_EQUAL_UINT32(0,argument);
}
void initialization_persistence_and_start_supervision(){
 errors=0;ModbusClient c;c.begin(0,nullptr,report_error);
 TEST_ASSERT_EQUAL(int(CommandState::Unavailable),int(c.command().state));TEST_ASSERT_FALSE(c.submit(Command::Hours,1));TEST_ASSERT_GREATER_THAN(0,errors);
 ModbusClient d;d.begin(0,fail_persist,report_error);uint32_t now=0;TEST_ASSERT_TRUE(d.submit(Command::Nop));
 for(int i=0;i<3;++i){auto r=next(d,now);d.complete(now,response(r));}
 TEST_ASSERT_EQUAL(int(CommandState::Unavailable),int(d.command().state));TEST_ASSERT_FALSE(d.submit(Command::Nop));
 TEST_ASSERT_GREATER_THAN(2,errors);
 RequestStartDeadline deadline;deadline.start(UINT32_MAX-100);
 TEST_ASSERT_FALSE(deadline.expired(398));TEST_ASSERT_TRUE(deadline.expired(399));
 ModbusClient e;e.begin(0,persist,report_error);now=0;auto w=open(e,now);
 auto failed=response(w);failed.error=ResponseError::NotStarted;e.complete(now,failed);
 TEST_ASSERT_EQUAL(int(CommandState::Unavailable),int(e.command().state));
 auto reopened=open(e,now);TEST_ASSERT_EQUAL(0,reopened.words[0]);
 TEST_ASSERT_GREATER_THAN(modbus_u32(w.words+6),modbus_u32(reopened.words+6));
 e.transport_unavailable();TEST_ASSERT_EQUAL(int(LinkState::Down),int(e.link()));TEST_ASSERT_FALSE(e.submit(Command::Nop));
}
void unsent_retry_preserves_uncertain_previous_write(){
 ModbusClient c;c.begin(0,persist);uint32_t now=0;auto w=accept_open(c,now);
 auto failed=response(w);failed.error=ResponseError::Crc;c.complete(now,failed);
 auto q=seek(c,0x100,now);c.complete(now,response(q));now+=50;
 auto retry=next(c,now);TEST_ASSERT_EQUAL_MEMORY(w.words,retry.words,sizeof(w.words));
 failed=response(retry);failed.error=ResponseError::NotStarted;c.complete(now,failed);
 TEST_ASSERT_EQUAL(int(CommandState::UnknownOutcome),int(c.command().state));TEST_ASSERT_FALSE(c.submit(Command::Hours,1));
 c.transport_unavailable();TEST_ASSERT_FALSE(c.submit(Command::Hours,1));
 TEST_ASSERT_EQUAL(int(CommandState::UnknownOutcome),int(c.command().state));
}
static void drain_polls(ModbusClient& c,uint32_t now,bool* seen=nullptr,uint32_t caps=0xfffff,uint32_t boot=7,uint32_t hours=0){
 ModbusRequest r;unsigned count=0;
 while(c.next(now,r)){
  TEST_ASSERT_LESS_THAN(64,++count);TEST_ASSERT_EQUAL(4,r.function);
  bool found=false;
  for(unsigned b=0;b<unsigned(PollBlock::Count);++b)if(r.address==MODBUS_POLLS[b].address){
   found=true;if(seen)seen[b]=true;break;
  }
  TEST_ASSERT_TRUE(found);
  auto a=response(r);
  if(r.address==0){put(a.words+4,boot);put(a.words+6,caps);}
  if(r.address==0x40)put(a.words,hours);
  c.complete(now,a);
 }
}
static void assert_all_poll_blocks(const bool* seen){
 for(unsigned b=0;b<unsigned(PollBlock::Count);++b)if(b!=13)TEST_ASSERT_TRUE(seen[b]);
}
void long_uptime_initial_and_capability_refresh(){
 const uint32_t starts[]={0x80000010u,UINT32_MAX-20};
 for(uint32_t now:starts){
  ModbusClient c;c.begin(0,persist);c.assistants(true,true);bool seen[unsigned(PollBlock::Count)]={};
  drain_polls(c,now,seen);assert_all_poll_blocks(seen);
  ModbusRequest r;TEST_ASSERT_FALSE(c.next(now,r));
  TEST_ASSERT_TRUE(c.submit(Command::Nop));TEST_ASSERT_TRUE(c.next(now,r));TEST_ASSERT_EQUAL(0,r.address);
  auto a=response(r);put(a.words+6,0xffffe);c.complete(now,a);
  TEST_ASSERT_TRUE(c.next(now,r));TEST_ASSERT_EQUAL(0x100,r.address);c.complete(now,response(r));
  TEST_ASSERT_TRUE(c.next(now,r));TEST_ASSERT_EQUAL(3,r.function);c.complete(now,response(r));
  TEST_ASSERT_TRUE(c.next(now,r));TEST_ASSERT_EQUAL(16,r.function);
  a=response(r);a.error=ResponseError::Exception;a.exception=3;c.complete(now,a);
  memset(seen,0,sizeof(seen));drain_polls(c,now,seen,0xffffe);assert_all_poll_blocks(seen);
  TEST_ASSERT_FALSE(c.next(now+499,r));
 }
}
void long_uptime_command_result_and_readback_refresh(){
 const uint32_t starts[]={0x80000010u,UINT32_MAX-50};
 for(uint32_t now:starts){
  ModbusClient c;c.begin(0,persist);c.assistants(true,true);drain_polls(c,now);
  auto opening=open(c,now,Command::Hours,12345);c.complete(now,response(opening));
  ModbusRequest q;TEST_ASSERT_TRUE(c.next(now,q));TEST_ASSERT_EQUAL(0x100,q.address);
  c.complete(now,terminal(opening,q,1,saved));
  ModbusRequest write;TEST_ASSERT_TRUE(c.next(now,write));TEST_ASSERT_EQUAL(16,write.function);
  TEST_ASSERT_EQUAL(1,write.words[0]);c.complete(now,response(write));
  TEST_ASSERT_TRUE(c.next(now,q));TEST_ASSERT_EQUAL(0x100,q.address);
  c.complete(now,terminal(write,q,1,12345));TEST_ASSERT_EQUAL(int(CommandState::ReadingBack),int(c.command().state));
  bool seen[unsigned(PollBlock::Count)]={};drain_polls(c,now,seen,0xfffff,7,12345);assert_all_poll_blocks(seen);
  TEST_ASSERT_EQUAL(int(CommandState::Success),int(c.command().state));
  TEST_ASSERT_TRUE(c.submit(Command::Nop));
  for(unsigned i=0;i<3;++i){TEST_ASSERT_TRUE(c.next(now,q));c.complete(now,response(q));}
  TEST_ASSERT_TRUE(c.next(now,write));TEST_ASSERT_EQUAL(16,write.function);
  auto failed=response(write);failed.error=ResponseError::Timeout;c.complete(now,failed);
  TEST_ASSERT_TRUE(c.next(now,q));TEST_ASSERT_EQUAL(4,q.function);TEST_ASSERT_EQUAL(0x100,q.address);
  c.complete(now,terminal(write,q,0));TEST_ASSERT_EQUAL(int(CommandState::Success),int(c.command().state));
 }
}
void wrapped_future_zero_poll_intervals_wait(){
 ModbusClient c;c.begin(0,persist);c.assistants(true,true);
 const uint32_t start=UINT32_MAX-499;drain_polls(c,start);
 ModbusRequest r;TEST_ASSERT_FALSE(c.next(start,r));TEST_ASSERT_FALSE(c.next(UINT32_MAX,r));
 bool seen[unsigned(PollBlock::Count)]={};drain_polls(c,0,seen);
 for(unsigned b=0;b<unsigned(PollBlock::Count);++b)TEST_ASSERT_EQUAL(MODBUS_POLLS[b].interval==500,seen[b]);
 TEST_ASSERT_FALSE(c.next(499,r));TEST_ASSERT_TRUE(c.next(500,r));
}
void wrapped_future_zero_result_interval_wait(){
 ModbusClient c;c.begin(0,persist);uint32_t now=UINT32_MAX-99;
 drain_polls(c,now);auto opening=open(c,now);c.complete(now,response(opening));
 ModbusRequest q;TEST_ASSERT_TRUE(c.next(now,q));TEST_ASSERT_EQUAL(0x100,q.address);
 auto running=terminal(opening,q,1,saved);running.words[8]=1;c.complete(now,running);
 TEST_ASSERT_FALSE(c.next(now,q));TEST_ASSERT_FALSE(c.next(UINT32_MAX,q));
 TEST_ASSERT_TRUE(c.next(0,q));TEST_ASSERT_EQUAL(0x100,q.address);
 c.complete(0,terminal(opening,q,1,saved));
 ModbusRequest write;TEST_ASSERT_TRUE(c.next(0,write));TEST_ASSERT_EQUAL(16,write.function);
 c.complete(0,response(write));TEST_ASSERT_TRUE(c.next(0,q));TEST_ASSERT_EQUAL(0x100,q.address);
 c.complete(0,terminal(write,q,0));TEST_ASSERT_EQUAL(int(CommandState::Success),int(c.command().state));
}
void long_uptime_recovery_and_boot_refresh(){
 const uint32_t starts[]={0x80000010u,UINT32_MAX-999};
 for(uint32_t now:starts){
  ModbusClient c;c.begin(0,persist);c.assistants(true,true);drain_polls(c,now);
  ModbusRequest r;
  for(unsigned i=0;i<3;++i){
   TEST_ASSERT_TRUE(c.submit(Command::Nop));TEST_ASSERT_TRUE(c.next(now,r));TEST_ASSERT_EQUAL(0,r.address);
   auto failed=response(r);failed.error=ResponseError::NotStarted;c.complete(now,failed);
  }
  TEST_ASSERT_EQUAL(int(LinkState::Down),int(c.link()));TEST_ASSERT_FALSE(c.next(now+999,r));
  now+=1000;TEST_ASSERT_TRUE(c.next(now,r));TEST_ASSERT_EQUAL(0x93,r.address);
  c.complete(now,response(r));TEST_ASSERT_TRUE(c.next(now,r));TEST_ASSERT_EQUAL(0,r.address);
  c.complete(now,response(r));bool seen[unsigned(PollBlock::Count)]={};seen[0]=true;
  drain_polls(c,now,seen);assert_all_poll_blocks(seen);TEST_ASSERT_TRUE(c.model().engine_rpm.available());
  now+=5000;r=seek(c,0,now);auto changed=response(r);put(changed.words+4,8);c.complete(now,changed);
  memset(seen,0,sizeof(seen));drain_polls(c,now,seen,0xfffff,8);assert_all_poll_blocks(seen);
  TEST_ASSERT_EQUAL_UINT32(8,c.model().boot_id);TEST_ASSERT_TRUE(c.model().engine_rpm.available());
  ModbusClient disabled;disabled.begin(0,persist);disabled.transport_unavailable();
  TEST_ASSERT_TRUE(disabled.next(now,r));TEST_ASSERT_EQUAL(0x93,r.address);
 }
}
void timestamp_metadata_units_preserve_old_enum_values(){
 const ValueUnit legacy[]={ValueUnit::Unspecified,ValueUnit::TimeOfDay,ValueUnit::Degrees,
  ValueUnit::Knots,ValueUnit::Meters,ValueUnit::Rpm,ValueUnit::Hours,ValueUnit::Percent,
  ValueUnit::Liters,ValueUnit::Hectopascals,ValueUnit::Celsius,ValueUnit::Seconds,
  ValueUnit::Dimensionless,ValueUnit::Ohms,ValueUnit::Volts};
 for(unsigned i=0;i<sizeof(legacy)/sizeof(*legacy);++i)TEST_ASSERT_EQUAL(i,unsigned(legacy[i]));
 AppModel m;TankMetadata t;uint16_t words[11]={};put(words+2,123456);words[7]=uint16_t(-60);
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Utc,words,11,0x80000010,m,t));
 TEST_ASSERT_EQUAL(int(ValueUnit::Milliseconds),int(m.utc_metadata.unit));
 TEST_ASSERT_EQUAL(int(ValueUnit::Minutes),int(m.offset_metadata.unit));
 TEST_ASSERT_EQUAL_UINT64(123456,m.utc_timestamp_ms);TEST_ASSERT_EQUAL(-60,m.local_utc_offset_minutes);
}
void failed_persist_forbids_reallocation_until_restart(){
 persist_attempts=0;saved=97;ModbusClient c;c.begin(saved,committed_but_unverified);
 uint32_t now=0;TEST_ASSERT_TRUE(c.submit(Command::Nop));
 for(unsigned i=0;i<3;++i){auto r=next(c,now);c.complete(now,response(r));}
 TEST_ASSERT_EQUAL(int(CommandState::Unavailable),int(c.command().state));
 TEST_ASSERT_EQUAL_UINT32(98,saved);TEST_ASSERT_EQUAL(1,persist_attempts);
 for(unsigned i=0;i<3;++i){
  TEST_ASSERT_FALSE(c.submit(Command::SessionOpen));TEST_ASSERT_FALSE(c.submit(Command::Hours,100));
  now+=5000;auto metadata=seek(c,0,now);auto a=response(metadata);put(a.words+4,8+i);c.complete(now,a);
  drain_polls(c,now,nullptr,0xfffff,8+i);
 }
 TEST_ASSERT_FALSE(c.submit(Command::Nop));TEST_ASSERT_EQUAL(1,persist_attempts);
 TEST_ASSERT_EQUAL_UINT32(98,saved);
 ModbusClient restarted;restarted.begin(saved,persist);
 auto opening=open(restarted,now);
 TEST_ASSERT_EQUAL_UINT32(99,modbus_u32(opening.words+6));TEST_ASSERT_EQUAL_UINT32(99,saved);
}
void result_only_reboot_cancels_uncertain_replay(){
 const uint32_t starts[]={0x80000010u,UINT32_MAX-50};
 for(uint32_t now:starts){
  ModbusClient c;c.begin(10,persist);c.assistants(true,true);drain_polls(c,now);
  auto alarm=seek(c,0x70,now);auto active=response(alarm);active.words[1]=1;active.words[5]=23;active.words[10]=1;
  c.complete(now,active);
  auto write=accept_open(c,now,Command::Hours,12345);const uint32_t stored=saved;
  auto lost=response(write);lost.error=ResponseError::Timeout;c.complete(now,lost);
  auto query=seek(c,0x100,now);auto rebooted=response(query);put(rebooted.words,8);c.complete(now,rebooted);
  TEST_ASSERT_EQUAL(int(CommandState::BootChanged),int(c.command().state));TEST_ASSERT_EQUAL(0,c.command().exception);
  TEST_ASSERT_EQUAL_UINT32(8,c.model().boot_id);TEST_ASSERT_EQUAL_UINT32(stored,saved);
  TEST_ASSERT_FALSE(c.model().engine_rpm.available());TEST_ASSERT_EQUAL(int(LinkState::Stale),int(c.block_link(PollBlock::Sea)));
  Model ui;adapt_real_app_model(c.model(),now,ui);TEST_ASSERT_EQUAL(1,ui.active);
  TEST_ASSERT_FALSE(ui.alarm_status_valid);TEST_ASSERT_FALSE(ui.alarm_ack_enabled);
  ModbusRequest metadata;TEST_ASSERT_TRUE(c.next(now,metadata));TEST_ASSERT_EQUAL(0,metadata.address);
  auto stale=terminal(write,query,1,12345);stale.token=metadata.token;
  c.complete(now,stale);ModbusRequest overlap;TEST_ASSERT_FALSE(c.next(now,overlap));
  auto fresh=response(metadata);put(fresh.words+4,8);c.complete(now,fresh);
  drain_polls(c,now,nullptr,0xfffff,8,12345);
  TEST_ASSERT_EQUAL(int(CommandState::BootChanged),int(c.command().state));TEST_ASSERT_EQUAL_UINT32(stored,saved);
  TEST_ASSERT_FALSE(c.next(now,overlap));
  drain_polls(c,now+5000,nullptr,0xfffff,8,12345);
  TEST_ASSERT_EQUAL(int(CommandState::BootChanged),int(c.command().state));TEST_ASSERT_EQUAL_UINT32(stored,saved);
 }
}
void uncertain_retry_exceptions_do_not_reject_original(){
 const uint8_t exceptions[]={3,4,6};
 for(uint8_t exception:exceptions){
  ModbusClient c;c.begin(20,persist);uint32_t now=0;drain_polls(c,now);
  auto write=accept_open(c,now,Command::Hours,12345);
  auto lost=response(write);lost.error=ResponseError::Timeout;c.complete(now,lost);
  auto query=seek(c,0x100,now);auto overwritten=response(query);put(overwritten.words+2,saved+1);
  c.complete(now,overwritten);ModbusRequest retry;TEST_ASSERT_FALSE(c.next(now+49,retry));
  now+=50;TEST_ASSERT_TRUE(c.next(now,retry));TEST_ASSERT_EQUAL(16,retry.function);
  TEST_ASSERT_EQUAL_MEMORY(write.words,retry.words,sizeof(write.words));
  auto refused=response(retry);refused.error=ResponseError::Exception;refused.exception=exception;c.complete(now,refused);
  TEST_ASSERT_EQUAL(int(CommandState::UnknownOutcome),int(c.command().state));
  TEST_ASSERT_EQUAL(exception,c.command().exception);TEST_ASSERT_EQUAL(int(LinkState::Fresh),int(c.link()));
  TEST_ASSERT_FALSE(c.submit(Command::Hours,54321));TEST_ASSERT_FALSE(c.submit(Command::SessionOpen));
  for(unsigned i=0;i<3;++i){
   query=seek(c,0x100,now,true);c.complete(now,response(query));now+=100;
   TEST_ASSERT_EQUAL(int(CommandState::UnknownOutcome),int(c.command().state));
  }
  query=seek(c,0x100,now,true);c.complete(now,terminal(write,query,12));
  TEST_ASSERT_EQUAL(int(CommandState::Rejected),int(c.command().state));
  TEST_ASSERT_EQUAL(12,c.command().result);TEST_ASSERT_EQUAL(0,c.command().exception);
  TEST_ASSERT_TRUE(c.submit(Command::Nop));
 }
}
void uncertain_open_retry_busy_stays_unknown(){
 ModbusClient c;c.begin(0,persist);uint32_t now=0;auto opening=open(c,now);
 auto lost=response(opening);lost.error=ResponseError::Crc;c.complete(now,lost);
 auto query=seek(c,0x100,now);c.complete(now,response(query));now+=50;auto retry=next(c,now);
 TEST_ASSERT_EQUAL_MEMORY(opening.words,retry.words,sizeof(opening.words));
 auto busy=response(retry);busy.error=ResponseError::Exception;busy.exception=6;c.complete(now,busy);
 TEST_ASSERT_EQUAL(int(CommandState::UnknownOutcome),int(c.command().state));TEST_ASSERT_FALSE(c.submit(Command::Nop));
 query=seek(c,0x100,now,true);c.complete(now,terminal(opening,query,1,saved));
 auto write=next(c,now);TEST_ASSERT_EQUAL(16,write.function);TEST_ASSERT_EQUAL(1,write.words[0]);
 TEST_ASSERT_EQUAL(int(CommandState::Pending),int(c.command().state));
 c.complete(now,response(write));query=seek(c,0x100,now);c.complete(now,terminal(write,query,0));
 TEST_ASSERT_EQUAL(int(CommandState::Success),int(c.command().state));TEST_ASSERT_EQUAL(0,c.command().exception);
}
void independent_firmware_protocol_boot_and_local_build(){
 ModbusClient c;c.begin(0,persist);uint32_t now=0;
 auto remote=seek(c,0xd0,now);c.complete(now,response(remote));
 Model ui;adapt_real_app_model(c.model(),now,ui);char text[400];
 format_firmware_diagnostics(ui,text,sizeof(text));
 TEST_ASSERT_NOT_NULL(strstr(text,"DISPLAY\nFirmware " FIRMWARE_VERSION_STRING "\nBuild " FIRMWARE_BUILD_ID));
 TEST_ASSERT_NOT_NULL(strstr(text,"HALMET\nFirmware 4.5.6\nBuild 4ef8adb-dirty"));
 TEST_ASSERT_NOT_NULL(strstr(text,"Protokoll: Modbus V2.0\nBoot-ID 7"));
 TEST_ASSERT_EQUAL(4,ui.firmware.major);TEST_ASSERT_EQUAL(2,ui.protocol_major);TEST_ASSERT_EQUAL(7,ui.boot_id);
}
void firmware_unknown_hash_and_invalid_metadata(){
 AppModel m;TankMetadata t;uint16_t w[6]={65535,2,3,0,0,0};
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Firmware,w,6,0,m,t));
 TEST_ASSERT_TRUE(m.firmware.available);TEST_ASSERT_FALSE(m.firmware.git_known);
 Model ui;ui.halmet=true;ui.firmware=m.firmware;char text[400];
 format_firmware_diagnostics(ui,text,sizeof(text));TEST_ASSERT_NOT_NULL(strstr(text,"Firmware 65535.2.3\nBuild unknown"));
 w[5]=4;TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Firmware,w,6,0,m,t));TEST_ASSERT_FALSE(m.firmware.available);
 w[5]=1;w[3]=0x1000;TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Firmware,w,6,0,m,t));
 w[3]=0;w[4]=1;w[5]=0;TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Firmware,w,6,0,m,t));
 w[4]=0;w[5]=2;TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Firmware,w,6,0,m,t));
 w[5]=1;TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Firmware,w,6,0,m,t));
 ui.firmware=m.firmware;format_firmware_diagnostics(ui,text,sizeof(text));
 TEST_ASSERT_NOT_NULL(strstr(text,"Build 0000000"));
 TEST_ASSERT_FALSE(decode_modbus_block(PollBlock::Firmware,w,5,0,m,t));TEST_ASSERT_FALSE(m.firmware.available);
}
void firmware_unavailable_on_failure_reboot_and_simulation(){
 ModbusClient c;c.begin(0,persist);uint32_t now=0;drain_polls(c,now);
 TEST_ASSERT_TRUE(c.model().firmware.available);
 now+=5000;auto fw=seek(c,0xd0,now);auto failed=response(fw);failed.error=ResponseError::Exception;failed.exception=4;
 c.complete(now,failed);TEST_ASSERT_FALSE(c.model().firmware.available);
 now+=5000;fw=seek(c,0xd0,now);c.complete(now,response(fw));TEST_ASSERT_TRUE(c.model().firmware.available);
 auto meta=seek(c,0,now);auto rebooted=response(meta);put(rebooted.words+4,8);c.complete(now,rebooted);
 TEST_ASSERT_FALSE(c.model().firmware.available);
 drain_polls(c,now,nullptr,0xfffff,8);TEST_ASSERT_TRUE(c.model().firmware.available);
 c.transport_unavailable();Model ui;adapt_real_app_model(c.model(),now,ui);char text[400];
 format_firmware_diagnostics(ui,text,sizeof(text));
 TEST_ASSERT_NOT_NULL(strstr(text,"HALMET\nFirmware nicht verfügbar\nBuild nicht verfügbar"));
 TEST_ASSERT_NOT_NULL(strstr(text,"Boot-ID nicht verfügbar"));
 ui.halmet=true;ui.firmware.available=true;ui.synthetic_data=true;
 format_firmware_diagnostics(ui,text,sizeof(text));
 TEST_ASSERT_NOT_NULL(strstr(text,"HALMET\nFirmware nicht verfügbar\nBuild nicht verfügbar"));
}
void optional_firmware_legacy_exception_and_rediscovery(){
 ModbusClient c;errors=0;c.begin(0,persist,report_error);uint32_t now=0;
 auto fw=seek(c,0xd0,now);const uint32_t previous_errors=c.data_errors();
 auto legacy=response(fw);legacy.error=ResponseError::Exception;legacy.exception=2;c.complete(now,legacy);
 TEST_ASSERT_EQUAL(1,errors);TEST_ASSERT_EQUAL(previous_errors,c.data_errors());
 TEST_ASSERT_FALSE(c.model().firmware.available);TEST_ASSERT_EQUAL(int(LinkState::Fresh),int(c.link()));
 for(unsigned i=0;i<20;++i){auto r=next(c,now);TEST_ASSERT_NOT_EQUAL(0xd0,r.address);c.complete(now,response(r));now+=1000;}
 auto write=accept_open(c,now,Command::Hours,0);c.complete(now,response(write));
 auto query=seek(c,0x100,now);c.complete(now,terminal(write,query,1,0));
 for(unsigned i=0;i<20;++i){auto r=next(c,now);TEST_ASSERT_NOT_EQUAL(0xd0,r.address);c.complete(now,response(r));now+=1000;}
 auto meta=seek(c,0,now);auto rebooted=response(meta);put(rebooted.words+4,8);c.complete(now,rebooted);
 fw=seek(c,0xd0,now);c.complete(now,response(fw));TEST_ASSERT_TRUE(c.model().firmware.available);
 c.transport_unavailable();now+=1000;auto probe=next(c,now);TEST_ASSERT_EQUAL(0x93,probe.address);c.complete(now,response(probe));
 fw=seek(c,0xd0,now);c.complete(now,response(fw));TEST_ASSERT_TRUE(c.model().firmware.available);
}
void successful_alarm_ack_prioritizes_authoritative_readback(){
 ModbusClient c;c.begin(0,persist);uint32_t now=0;
 auto alarm=seek(c,0x70,now);auto active=response(alarm);
 active.words[1]=16;active.words[5]=23;active.words[10]=16;c.complete(now,active);
 auto write=accept_open(c,now,Command::AlarmAck,16);
 TEST_ASSERT_EQUAL(16,write.function);TEST_ASSERT_EQUAL(1,write.words[1]);
 c.complete(now,response(write));
 TEST_ASSERT_EQUAL_UINT32(0,c.model().alarm_acknowledged_mask);
 auto query=seek(c,0x100,now);c.complete(now,terminal(write,query,1,16));
 TEST_ASSERT_EQUAL(int(CommandState::ReadingBack),int(c.command().state));
 TEST_ASSERT_EQUAL_UINT32(0,c.model().alarm_acknowledged_mask);
 Model ui;adapt_real_app_model(c.model(),now,ui);TEST_ASSERT_FALSE(ui.alarm_horn_acknowledged);
 auto readback=next(c,now);
 TEST_ASSERT_EQUAL(4,readback.function);TEST_ASSERT_EQUAL(0x70,readback.address);TEST_ASSERT_EQUAL(11,readback.count);
 auto acknowledged=response(readback);acknowledged.words[1]=16;acknowledged.words[3]=16;
 acknowledged.words[5]=19;acknowledged.words[10]=16;c.complete(now,acknowledged);
 TEST_ASSERT_EQUAL(int(CommandState::Success),int(c.command().state));
 adapt_real_app_model(c.model(),now,ui);
 TEST_ASSERT_EQUAL(16,ui.active);TEST_ASSERT_EQUAL(16,ui.muted);
 TEST_ASSERT_TRUE(ui.alarm_horn_acknowledged);TEST_ASSERT_FALSE(ui.alarm_ack_enabled);
 auto normal=next(c,now);TEST_ASSERT_EQUAL(0xd0,normal.address);
}
void alarm_ack_display_state_transitions_and_partial_ack(){
 AppModel m;TankMetadata t;Model ui;
 uint16_t w[11]={0,16,0,0,1,23,0,0,0,0,16};
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,1,m,t));
 adapt_real_app_model(m,1,ui);
 TEST_ASSERT_TRUE(ui.alarm_ack_enabled);TEST_ASSERT_FALSE(ui.alarm_horn_acknowledged);
 w[3]=16;w[5]=19;
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,2,m,t));
 adapt_real_app_model(m,2,ui);
 TEST_ASSERT_EQUAL(16,ui.active);TEST_ASSERT_TRUE(ui.alarm_horn_acknowledged);TEST_ASSERT_FALSE(ui.alarm_ack_enabled);
 w[1]=w[10]=17;w[4]=2;w[5]=23;
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,3,m,t));
 adapt_real_app_model(m,3,ui);
 TEST_ASSERT_EQUAL(17,ui.active);TEST_ASSERT_EQUAL(16,ui.muted);
 TEST_ASSERT_TRUE(ui.alarm_ack_enabled);TEST_ASSERT_FALSE(ui.alarm_horn_acknowledged);
 w[10]=16;
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,4,m,t));
 adapt_real_app_model(m,4,ui);
 TEST_ASSERT_EQUAL(17,ui.active);TEST_ASSERT_TRUE(ui.alarm_horn_acknowledged);TEST_ASSERT_FALSE(ui.alarm_ack_enabled);
 w[10]=17;w[5]=7;
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,5,m,t));
 adapt_real_app_model(m,5,ui);
 TEST_ASSERT_FALSE(ui.alarm_ack_enabled);TEST_ASSERT_FALSE(ui.alarm_horn_acknowledged);
}
void invalid_alarm_status_never_displays_acknowledged(){
 AppModel m;TankMetadata t;Model ui;
 uint16_t w[11]={0,16,0,16,1,19,0,0,0,0,16};
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,1,m,t));
 adapt_real_app_model(m,1,ui);TEST_ASSERT_TRUE(ui.alarm_horn_acknowledged);
 for(uint16_t quality=1;quality<=3;++quality){
  w[6]=quality;
  TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,quality+1,m,t));
  adapt_real_app_model(m,quality+1,ui);
  TEST_ASSERT_EQUAL(16,ui.active);TEST_ASSERT_EQUAL(16,ui.muted);
  TEST_ASSERT_FALSE(ui.alarm_status_valid);TEST_ASSERT_FALSE(ui.alarm_horn_acknowledged);TEST_ASSERT_FALSE(ui.alarm_ack_enabled);
 }
 w[1]=w[3]=w[10]=0;w[5]=17;w[6]=0;
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,5,m,t));
 adapt_real_app_model(m,5,ui);TEST_ASSERT_FALSE(ui.alarm_horn_acknowledged);
}
void individual_alarm_texts_follow_authoritative_bits(){
 const char* const active[]={"FEUER IM MOTORRAUM!","MOTORÖLDRUCK ZU NIEDRIG!","ABGAS ZU HEISS!","MOTOR ZU HEISS!","WASSER IN DER BILGE!"};
 const char* const acknowledged[]={"FEUER QUITTIERT","MOTORÖLDRUCKALARM QUITTIERT","ABGASTEMPERATUR WARNUNG QUITTIERT","ÜBERTEMPERATUR QUITTIERT","BILGENALARM QUITTIERT"};
 const uint32_t colors[]={0xC62828,0xE69F00,0xC62828,0xC62828,0x087CC4};
 for(unsigned i=0;i<5;++i){
  AppModel m;TankMetadata t;Model ui;const uint16_t bit=1u<<i;
  uint16_t w[11]={0,bit,0,0,1,23,0,0,0,0,bit};
  TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,1,m,t));
  adapt_real_app_model(m,1,ui);
  TEST_ASSERT_EQUAL_STRING(active[i],alarm_display_text(ui,static_cast<Alarm>(i)));
  TEST_ASSERT_EQUAL_STRING("HORN QUITTIEREN",alarm_ack_button_text(ui));
  TEST_ASSERT_EQUAL_HEX32(colors[i],alarm_display_color(static_cast<Alarm>(i)));
  TEST_ASSERT_TRUE(ui.alarm_ack_enabled);TEST_ASSERT_FALSE(ui.alarm_horn_acknowledged);
  w[3]=bit;w[5]=19;
  TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,2,m,t));
  adapt_real_app_model(m,2,ui);
  TEST_ASSERT_EQUAL_STRING(active[i],alarm_display_text(ui,static_cast<Alarm>(i)));
  TEST_ASSERT_EQUAL_STRING(acknowledged[i],alarm_ack_button_text(ui));
  TEST_ASSERT_EQUAL_HEX32(colors[i],alarm_display_color(static_cast<Alarm>(i)));
  TEST_ASSERT_TRUE(ui.alarm_horn_acknowledged);TEST_ASSERT_FALSE(ui.alarm_ack_enabled);
  for(uint16_t quality=1;quality<=3;++quality){
   w[6]=quality;
   TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,3,m,t));
   adapt_real_app_model(m,3,ui);
   TEST_ASSERT_EQUAL(bit,ui.active);TEST_ASSERT_EQUAL(bit,ui.muted);
   TEST_ASSERT_EQUAL_STRING(active[i],alarm_display_text(ui,static_cast<Alarm>(i)));
   TEST_ASSERT_EQUAL_STRING("VERALTET - QUITTIERUNG GESPERRT",alarm_ack_button_text(ui));
   TEST_ASSERT_FALSE(ui.alarm_horn_acknowledged);TEST_ASSERT_FALSE(ui.alarm_ack_enabled);
  }
  w[6]=0;
  TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,4,m,t));
  adapt_real_app_model(m,4,ui);
  TEST_ASSERT_EQUAL_STRING(active[i],alarm_display_text(ui,static_cast<Alarm>(i)));
  TEST_ASSERT_EQUAL_STRING(acknowledged[i],alarm_ack_button_text(ui));
  w[1]=w[3]=w[10]=0;w[5]=17;
  TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,5,m,t));
  adapt_real_app_model(m,5,ui);
  TEST_ASSERT_NULL(alarm_display_text(ui,static_cast<Alarm>(i)));
  TEST_ASSERT_EQUAL_STRING("HORN QUITTIEREN",alarm_ack_button_text(ui));
 }
}
void multiple_alarm_texts_remain_independent(){
 AppModel m;TankMetadata t;Model ui;
 uint16_t w[11]={0,17,0,16,2,23,0,0,0,0,17};
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,1,m,t));
 adapt_real_app_model(m,1,ui);
 TEST_ASSERT_EQUAL_STRING("WASSER IN DER BILGE!",alarm_display_text(ui,Alarm::Bilge));
 TEST_ASSERT_EQUAL_STRING("FEUER IM MOTORRAUM!",alarm_display_text(ui,Alarm::Fire));
 TEST_ASSERT_EQUAL_STRING("HORN QUITTIEREN",alarm_ack_button_text(ui));
 TEST_ASSERT_TRUE(ui.alarm_ack_enabled);TEST_ASSERT_FALSE(ui.alarm_horn_acknowledged);
 w[3]=17;w[5]=19;
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,2,m,t));
 adapt_real_app_model(m,2,ui);
 TEST_ASSERT_EQUAL_STRING("WASSER IN DER BILGE!",alarm_display_text(ui,Alarm::Bilge));
 TEST_ASSERT_EQUAL_STRING("FEUER IM MOTORRAUM!",alarm_display_text(ui,Alarm::Fire));
 TEST_ASSERT_EQUAL_STRING("HORN QUITTIERT",alarm_ack_button_text(ui));
 TEST_ASSERT_TRUE(ui.alarm_horn_acknowledged);TEST_ASSERT_FALSE(ui.alarm_ack_enabled);
 w[1]=w[10]=21;w[4]=3;w[5]=23;
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,3,m,t));
 adapt_real_app_model(m,3,ui);
 TEST_ASSERT_EQUAL_STRING("WASSER IN DER BILGE!",alarm_display_text(ui,Alarm::Bilge));
 TEST_ASSERT_EQUAL_STRING("FEUER IM MOTORRAUM!",alarm_display_text(ui,Alarm::Fire));
 TEST_ASSERT_EQUAL_STRING("ABGAS ZU HEISS!",alarm_display_text(ui,Alarm::Exhaust));
 TEST_ASSERT_EQUAL_STRING("HORN QUITTIEREN",alarm_ack_button_text(ui));
 TEST_ASSERT_TRUE(ui.alarm_ack_enabled);TEST_ASSERT_FALSE(ui.alarm_horn_acknowledged);
 w[1]=w[10]=20;w[3]=16;w[4]=4;
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,4,m,t));
 adapt_real_app_model(m,4,ui);
 TEST_ASSERT_NULL(alarm_display_text(ui,Alarm::Fire));
 TEST_ASSERT_EQUAL_STRING("WASSER IN DER BILGE!",alarm_display_text(ui,Alarm::Bilge));
 TEST_ASSERT_EQUAL_STRING("ABGAS ZU HEISS!",alarm_display_text(ui,Alarm::Exhaust));
 w[1]=w[10]=31;w[5]=23;w[4]=5;
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,5,m,t));
 adapt_real_app_model(m,5,ui);
 for(unsigned i=0;i<5;++i)TEST_ASSERT_NOT_NULL(alarm_display_text(ui,static_cast<Alarm>(i)));
}
void single_alarm_ack_text_requires_confirmed_acknowledged_bit(){
 AppModel m;TankMetadata t;Model ui;
 uint16_t w[11]={0,16,0,0,1,23,0,0,0,0,0};
 TEST_ASSERT_TRUE(decode_modbus_block(PollBlock::Alarms,w,11,1,m,t));
 adapt_real_app_model(m,1,ui);
 TEST_ASSERT_FALSE(ui.alarm_ack_enabled);
 TEST_ASSERT_EQUAL_STRING("WASSER IN DER BILGE!",alarm_display_text(ui,Alarm::Bilge));
 TEST_ASSERT_EQUAL_STRING("HORN QUITTIEREN",alarm_ack_button_text(ui));
}
int main(){
 UNITY_BEGIN();
 RUN_TEST(single_alarm_ack_text_requires_confirmed_acknowledged_bit);
 RUN_TEST(individual_alarm_texts_follow_authoritative_bits);RUN_TEST(multiple_alarm_texts_remain_independent);
 RUN_TEST(successful_alarm_ack_prioritizes_authoritative_readback);
 RUN_TEST(alarm_ack_display_state_transitions_and_partial_ack);RUN_TEST(invalid_alarm_status_never_displays_acknowledged);
 RUN_TEST(independent_firmware_protocol_boot_and_local_build);RUN_TEST(firmware_unknown_hash_and_invalid_metadata);
 RUN_TEST(firmware_unavailable_on_failure_reboot_and_simulation);RUN_TEST(optional_firmware_legacy_exception_and_rediscovery);
 RUN_TEST(words_and_ages);RUN_TEST(decoder_quality_and_zero);RUN_TEST(navigation_signed_and_utc);
 RUN_TEST(tanks_environment_wind_and_float);RUN_TEST(sea_status_and_history);
 RUN_TEST(scheduler_all_blocks_and_no_overlap);RUN_TEST(retry_and_link_down_recovery);
 RUN_TEST(exceptions_reachability_and_block_stale);RUN_TEST(alarm_real_cache);
 RUN_TEST(session_and_fc16_not_success);RUN_TEST(lost_write_inspects_and_identical_retry);
 RUN_TEST(unknown_and_boot_change);RUN_TEST(stale_callback_and_persistence_exhaustion);
 RUN_TEST(tank_metadata_and_point_flags);
 RUN_TEST(capabilities_skip_only_genuine_unavailable);RUN_TEST(real_client_alarm_stale_history_and_recovery);
 RUN_TEST(busy_exception_one_retry_and_invalid_version);RUN_TEST(all_command_paths_and_exact_keys);
 RUN_TEST(sequence_65535_no_wrap_and_session_monotonic);
 RUN_TEST(full_response_deadline_no_serial_simulation);
 RUN_TEST(submit_during_poll_does_not_skip_boot_preparation);
 RUN_TEST(fc16_busy_retry_stable_key_and_rejection);RUN_TEST(fc16_busy_then_accepted_and_open_busy);
 RUN_TEST(rpm_quality_age_consistency_and_data_error);RUN_TEST(n2k_activity_age_boundaries);
 RUN_TEST(full_range_command_conversion);RUN_TEST(initialization_persistence_and_start_supervision);
 RUN_TEST(unsent_retry_preserves_uncertain_previous_write);
 RUN_TEST(long_uptime_initial_and_capability_refresh);RUN_TEST(long_uptime_command_result_and_readback_refresh);
 RUN_TEST(wrapped_future_zero_poll_intervals_wait);RUN_TEST(wrapped_future_zero_result_interval_wait);
 RUN_TEST(long_uptime_recovery_and_boot_refresh);RUN_TEST(timestamp_metadata_units_preserve_old_enum_values);
 RUN_TEST(failed_persist_forbids_reallocation_until_restart);
 RUN_TEST(result_only_reboot_cancels_uncertain_replay);RUN_TEST(uncertain_retry_exceptions_do_not_reject_original);
 RUN_TEST(uncertain_open_retry_busy_stays_unknown);
 return UNITY_END();
}
