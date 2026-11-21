#include "modbus_client.h"
#include <cmath>
#include <cstring>
#include <algorithm>
namespace svmale {
const PollDefinition MODBUS_POLLS[unsigned(PollBlock::Count)]={
 {0,12,5000,0},{0x10,11,1000,(1u<<4)|(1u<<6)},{0x20,11,5000,1u<<5},
 {0x30,9,500,1},{0x40,9,5000,2},{0x50,15,5000,4},{0x60,15,5000,8},
 {0x70,11,500,1u<<15},{0x80,16,1000,0x780},{0x90,5,5000,0},
 {0xa0,14,500,(1u<<13)|(1u<<14)},{0xb0,12,1000,1u<<11},{0xc0,5,1000,1u<<12},
 {0x100,14,100,0},{0x200,28,500,0},{0x230,12,500,0},{0xd0,6,5000,0}};
uint32_t modbus_u32(const uint16_t*w){return(uint32_t(w[0])<<16)|w[1];}
uint64_t modbus_u64(const uint16_t*w){return(uint64_t(modbus_u32(w))<<32)|modbus_u32(w+2);}
float modbus_float(const uint16_t*w){uint32_t b=modbus_u32(w);float v;memcpy(&v,&b,4);return v;}
uint32_t modbus_float_bits(float v){uint32_t b;memcpy(&b,&v,4);return b;}
bool encode_command_quantity(double value,double scale,uint32_t& argument){
 if(!std::isfinite(value)||value<0||!std::isfinite(scale)||scale<=0)return false;
 const double scaled=value*scale;
 if(!std::isfinite(scaled)||scaled<0||scaled>double(UINT32_MAX))return false;
 const int64_t rounded=std::llround(scaled);
 if(rounded<0||uint64_t(rounded)>=UINT32_MAX)return false;
 argument=uint32_t(rounded);return true;
}
uint32_t displayed_source_age(const ValueMetadata&m,uint32_t now){
 if(m.source_age_s==UINT32_MAX)return UINT32_MAX;
 uint64_t age=uint64_t(m.source_age_s)+uint32_t(now-uint32_t(m.timestamp_ms))/1000;
 return uint32_t(std::min<uint64_t>(age,UINT32_MAX-1));
}
namespace {
AppValue<float> sample(float v,ValueUnit unit,uint16_t q,uint32_t age,uint32_t now,bool numeric,bool& ok){
 ValueMetadata m(unit,measurement_quality_from_halmet(q),ValueSource::HalmetModbus,now,true);
 m.source_age_s=age;m.link=LinkState::Fresh;m.source_validity=measurement_quality_from_halmet(q);
 if(q>3||(q==0&&(!numeric||age==UINT32_MAX))){m.validity=ValueValidity::Invalid;ok=false;}
 return AppValue<float>(v,m);
}
AppValue<float> u16(const uint16_t*w,ValueUnit unit,float scale,uint32_t now,bool&ok,float max=INFINITY){
 return sample(w[0]*scale,unit,w[1],modbus_u32(w+2),now,w[0]!=0xffff&&w[0]*scale<=max,ok);
}
AppValue<float> i16(const uint16_t*w,ValueUnit unit,float scale,uint32_t now,bool&ok,float min=-INFINITY,float max=INFINITY){
 float v=int16_t(w[0])*scale;
 return sample(v,unit,w[1],modbus_u32(w+2),now,w[0]!=0x8000&&v>=min&&v<=max,ok);
}
AppValue<float> u32(const uint16_t*w,ValueUnit unit,float scale,uint32_t now,bool&ok){
 uint32_t v=modbus_u32(w);
 return sample(v*scale,unit,w[2],modbus_u32(w+3),now,v!=UINT32_MAX,ok);
}
bool available(const AppValue<float>&v){return v.available();}
}
bool decode_modbus_block(PollBlock block,const uint16_t*w,size_t n,uint32_t now,AppModel&m,TankMetadata&t){
 if(block==PollBlock::Firmware)m.firmware={};
 if(n!=MODBUS_POLLS[unsigned(block)].count)return false;
 bool ok=true;m.source=ValueSource::HalmetModbus;
 switch(block){
 case PollBlock::Metadata:{
  m.protocol_major=w[0];m.protocol_minor=w[1];
  m.boot_id=modbus_u32(w+4);m.capabilities=modbus_u32(w+6);m.halmet_flags=w[2];
  m.halmet_status_valid=w[0]==2&&w[1]==0&&w[3]==0&&!(w[2]&~0x8019)&&!(m.capabilities&~0xfffffu);
  m.halmet_status_received_ms=now;
  const uint32_t age=modbus_u32(w+10);
  const bool activity_age=w[8]==0||(w[8]==1&&age<5)||(w[8]==2&&age>=5);
  m.n2k_status_valid=m.halmet_status_valid&&w[8]<=2&&w[9]==0&&activity_age;
  m.n2k_status_active=w[8]==1;
  m.n2k_status_received_ms=now;
  m.n2k_metadata=ValueMetadata(ValueUnit::Dimensionless,measurement_quality_from_halmet(w[9]),ValueSource::HalmetModbus,now,true);
  m.n2k_metadata.source_age_s=modbus_u32(w+10);m.n2k_metadata.link=LinkState::Fresh;
  m.n2k_metadata.source_validity=measurement_quality_from_halmet(w[9]);
  if(w[8]>2||w[9]>3||(w[9]==0&&!activity_age))m.n2k_metadata.validity=ValueValidity::Invalid;
  ok=m.halmet_status_valid&&w[8]<=2&&w[9]<=3&&(w[9]!=0||activity_age);break;}
 case PollBlock::Firmware:
  m.firmware.major=w[0];m.firmware.minor=w[1];m.firmware.patch=w[2];
  m.firmware.git_hash=modbus_u32(w+3);m.firmware.git_known=w[5]&1;m.firmware.dirty=w[5]&2;
  ok=!(w[5]&~3)&&m.firmware.git_hash<=0x0fffffffu&&
   (m.firmware.git_known||(!m.firmware.git_hash&&!m.firmware.dirty));
  m.firmware.available=ok;break;
 case PollBlock::Navigation:{
  int32_t lat=int32_t(modbus_u32(w)),lon=int32_t(modbus_u32(w+2));
  ValueMetadata md(ValueUnit::Degrees,measurement_quality_from_halmet(w[4]),ValueSource::HalmetModbus,now,true);
  md.link=LinkState::Fresh;md.source_age_s=modbus_u32(w+5);md.source_validity=measurement_quality_from_halmet(w[4]);
  if(w[4]>3||(w[4]==0&&(lat==INT32_MIN||lon==INT32_MIN||lat< -900000000||lat>900000000||lon< -1800000000||lon>1800000000||md.source_age_s==UINT32_MAX))){md.validity=ValueValidity::Invalid;ok=false;}
  m.position=AppValue<GeoPosition>({lat*1e-7f,lon*1e-7f},md);
  m.sog_knots=u16(w+7,ValueUnit::Knots,.01f,now,ok);break;}
 case PollBlock::Utc:
  m.utc_timestamp_ms=modbus_u64(w);m.utc_received_ms=now;
  m.utc_time_valid=w[4]==0&&modbus_u32(w+5)!=UINT32_MAX&&m.utc_timestamp_ms<=253402300799999ULL;
  m.local_utc_offset_minutes=int16_t(w[7]);
  m.local_utc_offset_valid=w[8]==0&&modbus_u32(w+9)!=UINT32_MAX&&w[7]!=0x8000&&abs(int(m.local_utc_offset_minutes))<=1440;
  m.utc_metadata=ValueMetadata(ValueUnit::Milliseconds,measurement_quality_from_halmet(w[4]),ValueSource::HalmetModbus,now,true);
  m.utc_metadata.source_age_s=modbus_u32(w+5);m.utc_metadata.link=LinkState::Fresh;
  m.utc_metadata.source_validity=measurement_quality_from_halmet(w[4]);
  m.offset_metadata=ValueMetadata(ValueUnit::Minutes,measurement_quality_from_halmet(w[8]),ValueSource::HalmetModbus,now,true);
  m.offset_metadata.source_age_s=modbus_u32(w+9);m.offset_metadata.link=LinkState::Fresh;
  m.offset_metadata.source_validity=measurement_quality_from_halmet(w[8]);
  if(w[4]>3||(w[4]==0&&!m.utc_time_valid))m.utc_metadata.validity=ValueValidity::Invalid;
  if(w[8]>3||(w[8]==0&&!m.local_utc_offset_valid))m.offset_metadata.validity=ValueValidity::Invalid;
  ok=w[4]<=3&&w[8]<=3&&(w[4]!=0||m.utc_time_valid)&&(w[8]!=0||m.local_utc_offset_valid);break;
 case PollBlock::Rpm:{
  m.engine_rpm=u32(w,ValueUnit::Rpm,.1f,now,ok);
  m.engine_running=u16(w+5,ValueUnit::Dimensionless,1,now,ok,1);
  if(w[2]!=w[6]||modbus_u32(w+3)!=modbus_u32(w+7)||
     (w[6]==0&&!m.engine_rpm.available())){
   auto md=m.engine_running.metadata();md.validity=ValueValidity::Invalid;
   m.engine_running=AppValue<float>(NAN,md);ok=false;
  }
  break;}
 case PollBlock::Hours:
  m.engine_hours=u32(w,ValueUnit::Hours,.01f,now,ok);
  m.engine_exhaust_temperature_celsius=i16(w+5,ValueUnit::Celsius,.1f,now,ok);break;
 case PollBlock::Diesel:case PollBlock::Water:{
  auto liters=u32(w,ValueUnit::Liters,.01f,now,ok);
  auto pct=u16(w+5,ValueUnit::Percent,.01f,now,ok,100);
  auto capacity=u32(w+9,ValueUnit::Liters,.01f,now,ok);
  if(w[14]&~3){capacity=sample(NAN,ValueUnit::Liters,1,modbus_u32(w+12),now,false,ok);ok=false;}
  if(block==PollBlock::Diesel){m.diesel_liters=liters;m.diesel_percent=pct;m.diesel_capacity_liters=capacity;m.diesel_configuration_flags=w[14];}
  else{m.freshwater_liters=liters;m.freshwater_percent=pct;m.freshwater_capacity_liters=capacity;m.freshwater_configuration_flags=w[14];}break;}
 case PollBlock::Alarms:{
  uint32_t active=modbus_u32(w),ack=modbus_u32(w+2),can=modbus_u32(w+9);
  bool numeric=!(active&~31u)&&!(ack&~active)&&!(can&~active)&&!(w[5]&~31)&&
   bool(w[5]&2)==bool(active)&&bool(w[5]&4)==bool(active&~ack);
  m.alarm_status_valid=w[6]==0&&modbus_u32(w+7)!=UINT32_MAX&&numeric&&(w[5]&1);
  if(m.alarm_status_valid){
   m.alarm_active_mask=active;m.alarm_acknowledged_mask=ack;m.alarm_acknowledgeable_mask=can;
   m.alarm_generation=w[4];m.alarm_flags=w[5];m.real_alarm_cached=true;
  }
  m.alarm_metadata=ValueMetadata(ValueUnit::Dimensionless,measurement_quality_from_halmet(w[6]),ValueSource::HalmetModbus,now,true);
  m.alarm_metadata.source_age_s=modbus_u32(w+7);m.alarm_metadata.link=LinkState::Fresh;
  m.alarm_metadata.source_validity=measurement_quality_from_halmet(w[6]);
  if(w[6]>3||(w[6]==0&&!m.alarm_status_valid))m.alarm_metadata.validity=ValueValidity::Invalid;
  m.alarm_status_received_ms=now;ok=w[6]<=3&&(w[6]!=0||m.alarm_status_valid);break;}
 case PollBlock::Wind:
  m.wind_speed_knots=u16(w,ValueUnit::Knots,.01f,now,ok);
  m.true_wind_angle_degrees=u16(w+4,ValueUnit::Degrees,.1f,now,ok,359.9f);
  m.true_wind_direction_degrees=u16(w+8,ValueUnit::Degrees,.1f,now,ok,359.9f);
  m.wind_gust_knots=u16(w+12,ValueUnit::Knots,.01f,now,ok);break;
 case PollBlock::Diagnostic:
  m.last_terminal_sequence=w[0];m.last_terminal_result=w[1];
  m.communication_state=w[2];m.modbus_uptime_s=modbus_u32(w+3);
  ok=w[1]<=13&&w[2]<=3;m.diagnostic_valid=ok;break;
 case PollBlock::Sea:{
  m.sea_state_status=sea_state_status_from_halmet(w[4]);m.sea_state_trend=sea_state_trend_from_halmet(w[3]);
  m.sea_state_age_s=modbus_u32(w+5);m.roll_age_s=modbus_u32(w+12);
  m.wave_height_m=sample(w[0]*.01f,ValueUnit::Meters,w[8],m.sea_state_age_s,now,w[0]!=0xffff,ok);
  m.significant_wave_height_m=sample(w[1]*.01f,ValueUnit::Meters,w[9],m.sea_state_age_s,now,w[1]!=0xffff,ok);
  m.wave_period_s=sample(w[2]*.1f,ValueUnit::Seconds,w[10],m.sea_state_age_s,now,w[2]!=0xffff&&w[2]>0,ok);
  m.roll_degrees=sample(int16_t(w[7])*.1f,ValueUnit::Degrees,w[11],m.roll_age_s,now,w[7]!=0x8000&&abs(int(int16_t(w[7])))<=1800,ok);
  if(w[3]>3||w[4]>4)ok=false;break;}
 case PollBlock::Outside:
  m.pressure_hectopascals=u16(w,ValueUnit::Hectopascals,.1f,now,ok);
  m.outside_temperature_celsius=i16(w+4,ValueUnit::Celsius,.1f,now,ok);
  m.humidity_percent=u16(w+8,ValueUnit::Percent,.01f,now,ok,100);break;
 case PollBlock::Depth:m.depth_meters=u32(w,ValueUnit::Meters,.01f,now,ok);break;
 case PollBlock::RpmMetadata:
  m.rpm_factor=sample(modbus_float(w),ValueUnit::Dimensionless,w[2],modbus_u32(w+3),now,std::isfinite(modbus_float(w))&&modbus_float(w)>0,ok);
  m.raw_rpm=u32(w+5,ValueUnit::Rpm,.1f,now,ok);m.rpm_revision=modbus_u32(w+10);break;
 case PollBlock::Tank:
  t.target=w[0];t.state=w[1];t.next=w[2];t.mask=w[3];t.id=modbus_u32(w+4);t.owner=modbus_u32(w+6);
  t.capacity=modbus_u32(w+8)==UINT32_MAX?NAN:modbus_u32(w+8)*.01f;
  t.raw=sample(modbus_float(w+10),w[15]==1?ValueUnit::Ohms:w[15]==2?ValueUnit::Volts:ValueUnit::Unspecified,w[12],modbus_u32(w+13),now,std::isfinite(modbus_float(w+10))&&w[15]>=1&&w[15]<=2,ok);
  t.unit=w[15];for(int i=0;i<4;++i){t.points[i]=modbus_float(w+16+2*i);if((t.mask&(1<<i))&&!std::isfinite(t.points[i]))ok=false;}
  t.revision=modbus_u32(w+24);t.result=w[26];t.flags=w[27];
  t.valid=(t.target==0||t.target==3||t.target==4)&&t.state<=6&&t.next<=4&&!(t.mask&~15)&&t.unit<=2&&t.result<=13&&!(t.flags&~3)&&ok;
  ok=t.valid;break;
 case PollBlock::Result:ok=w[8]<=2&&w[9]<=13&&w[10]<=6;break;
 default:break;
 }
 return ok;
}
void ModbusClient::begin(uint32_t stored,PersistSession persist,ReportError report){
 stored_=stored;persist_=persist;report_=report;model_.source=ValueSource::HalmetModbus;
 for(auto&p:polls_)p.due_now=true;
 probe_due_now_=true;
 commands_disabled_=!persist;
 if(commands_disabled_){outcome_.state=CommandState::Unavailable;if(report_)report_("session counter unavailable; commands disabled");}
}
void ModbusClient::transport_unavailable(){
 commands_disabled_=true;down_=true;version_=false;busy_=retry_=prepare_=readback_=false;
 probe_due_now_=true;
 outcome_.state=pending_?CommandState::UnknownOutcome:CommandState::Unavailable;stale_all();
 if(report_)report_("transport initialization/supervisor failure; commands disabled");
}
void ModbusClient::stale_all(){
 for(auto&p:polls_){p.link=LinkState::Stale;p.due_now=true;p.absent=false;}
 model_.halmet_status_valid=model_.n2k_status_valid=model_.utc_time_valid=model_.local_utc_offset_valid=model_.alarm_status_valid=false;
 tank_.valid=false;
 model_.firmware.available=false;
}
void ModbusClient::observe_boot_change(uint32_t boot){
 if(pending_||readback_||prepare_){
  outcome_.state=CommandState::BootChanged;outcome_.exception=0;outcome_.result=outcome_.detail=0;outcome_.value=0;
  if(report_)report_("HALMET boot changed; previous outcome cannot be inferred; no automatic replay");
 }
 model_.boot_id=boot;++epoch_;stale_all();version_=false;cursor_=0;
 session_=server_session_=0;sequence_=0;
 pending_=readback_=prepare_=opening_=retry_=lost_write_=false;command_request_={};
}
bool ModbusClient::submit(Command code,uint32_t arg,uint16_t gen){
 if(commands_disabled_){if(!pending_)outcome_.state=CommandState::Unavailable;if(report_)report_("command refused: initialization/persistence failure");return false;}
 if(down_||prepare_||pending_||readback_||busy_&&active_.function==16)return false;
 if(code==Command::SessionOpen||code==Command::SessionClose||code==Command::Nop||
 code==Command::AlarmAck||code==Command::RpmFactor||code==Command::RpmReference||code==Command::Hours||
 (uint16_t(code)>=0x201&&uint16_t(code)<=0x205)||(uint16_t(code)>=0x301&&uint16_t(code)<=0x305)){
  queued_code_=code;queued_argument_=arg;queued_generation_=gen;
  outcome_={};outcome_.code=code;outcome_.state=CommandState::Preparing;
  prepare_=true;prepare_step_=0;return true;
 }return false;
}
void ModbusClient::build_command(Command code,uint32_t arg,uint16_t gen){
 command_request_={};command_request_.function=16;command_request_.address=0x1000;command_request_.count=9;
 uint16_t*w=command_request_.words;
 w[0]=code==Command::SessionOpen?0:++sequence_;w[1]=uint16_t(code);
 w[2]=arg>>16;w[3]=arg;w[4]=model_.boot_id>>16;w[5]=model_.boot_id;w[6]=session_>>16;w[7]=session_;w[8]=gen;
 pending_=true;lost_write_=false;write_retry_=false;command_started_=0;polls_[13].due_now=true;
}
void ModbusClient::start_user_command(uint32_t now){
 prepare_=false;
 if(!version_||!model_.boot_id||(model_.halmet_flags&0x8000)){outcome_.state=CommandState::Unavailable;return;}
 if(!session_||sequence_==65535||queued_code_==Command::SessionOpen){
  uint32_t last=std::max(stored_,server_session_);
  if(last==UINT32_MAX||!persist_||!persist_(last+1)){
   outcome_.state=CommandState::Unavailable;commands_disabled_=true;
   if(report_)report_(last==UINT32_MAX?"session counter exhausted; commands disabled":"session persistence failed; commands disabled");
   return;
  }
  stored_=session_=last+1;sequence_=0;opening_=true;
  build_command(Command::SessionOpen,0,0);
 }else{opening_=false;build_command(queued_code_,queued_argument_,queued_generation_);}
 command_started_=now;outcome_.state=CommandState::Pending;
}
int ModbusClient::preparation_block()const{
 const uint16_t code=uint16_t(queued_code_);
 if(prepare_step_==3){
  if(code==1)return int(PollBlock::Alarms);
  if(code==0x101||code==0x102)return int(PollBlock::RpmMetadata);
  if(code==0x103)return int(PollBlock::Hours);
  if((code&0xff00)==0x200||(code&0xff00)==0x300)return int(PollBlock::Tank);
 }
 if(prepare_step_==4){
  if(code==0x101||code==0x102)return int(PollBlock::Rpm);
  if(code==0x103)return int(PollBlock::RpmMetadata);
  if((code&0xff00)==0x200)return int(PollBlock::Diesel);
  if((code&0xff00)==0x300)return int(PollBlock::Water);
 }
 return -1;
}
bool ModbusClient::next(uint32_t now,ModbusRequest&r){
 if(busy_)return false;
 if(pending_&&uint32_t(now-command_started_)>=10000&&
    !(retry_&&active_.function==16&&!lost_write_))outcome_.state=CommandState::UnknownOutcome;
 if(retry_&&active_.function==16&&(down_||outcome_.state==CommandState::UnknownOutcome))retry_=false;
 if(retry_){
  if(int32_t(now-retry_due_)<0)return false;
  if(active_.function==16&&!lost_write_)command_started_=now;
  retry_=false;busy_=true;active_.token=++token_;active_.epoch=epoch_;r=active_;return true;
 }
 active_={};active_block_=-1;attempt_=0;active_preparation_=false;
 if(down_){if(!probe_due_now_&&int32_t(now-probe_due_)<0)return false;active_.address=0x93;active_.count=2;active_block_=-2;}
 else if(prepare_){
  active_preparation_=true;
  if(prepare_step_==0){active_block_=0;active_.address=0;active_.count=12;}
  else if(prepare_step_==1){active_block_=13;active_.address=0x100;active_.count=14;}
  else if(prepare_step_==2){active_.function=3;active_.address=0x1000;active_.count=9;active_block_=-3;}
  else{active_block_=preparation_block();active_.address=MODBUS_POLLS[active_block_].address;active_.count=MODBUS_POLLS[active_block_].count;}
 }
 else if(pending_&&command_request_.token==0&&!lost_write_){
  active_=command_request_;command_request_.token=1;active_block_=-4;
 }
 else if(readback_&&queued_code_==Command::AlarmAck&&polls_[unsigned(PollBlock::Alarms)].due_now){
  active_block_=int(PollBlock::Alarms);active_.address=MODBUS_POLLS[active_block_].address;active_.count=MODBUS_POLLS[active_block_].count;
 }
 else{
  bool found=false;
  for(unsigned i=0;i<unsigned(PollBlock::Count);++i){
   unsigned b=(cursor_+i)%unsigned(PollBlock::Count);
   if(b==13&&!pending_)continue;
   if(b==14&&!tank_active_&&!readback_)continue;
   if(b==15&&!rpm_active_&&!readback_)continue;
   if(b==unsigned(PollBlock::Firmware)&&(!version_||!model_.boot_id||polls_[0].link!=LinkState::Fresh))continue;
   if(polls_[b].absent&&b!=0)continue;
   if(!polls_[b].due_now&&int32_t(now-polls_[b].due)<0)continue;
   active_block_=b;active_.address=MODBUS_POLLS[b].address;active_.count=MODBUS_POLLS[b].count;
   cursor_=(b+1)%unsigned(PollBlock::Count);found=true;break;
  }
  if(!found)return false;
 }
 active_.token=++token_;active_.epoch=epoch_;busy_=true;r=active_;return true;
}
void ModbusClient::finish_poll(uint32_t now,bool success,bool reachable){
 if(reachable)failures_=0;else if(++failures_>=3){down_=true;version_=false;stale_all();probe_due_=now+1000;probe_due_now_=false;}
 if(active_block_>=0){
  auto&p=polls_[active_block_];p.due=now+MODBUS_POLLS[active_block_].interval;p.due_now=false;
  if(success){p.failures=0;p.link=LinkState::Fresh;p.seen=true;}
  else if(++p.failures>=3)p.link=LinkState::Stale;
 }
 if(active_block_==-2){probe_due_=now+1000;probe_due_now_=false;if(success){down_=false;version_=false;polls_[0].due_now=true;cursor_=0;}}
}
bool ModbusClient::readback_matches(PollBlock b)const{
 uint16_t code=uint16_t(outcome_.code);
 if(code==0x101||code==0x102)return b==PollBlock::RpmMetadata&&model_.rpm_factor.metadata().validity==ValueValidity::Valid&&
  modbus_float_bits([&](){float f=NAN;model_.rpm_factor.try_get(f);return f;}())==outcome_.value;
 if(code==0x103){float h;return b==PollBlock::Hours&&model_.engine_hours.try_get(h)&&fabs(h-outcome_.value*.01f)<.02f;}
 if(code>=0x201&&code<=0x305)return b==PollBlock::Tank&&tank_.valid&&tank_.owner==session_&&tank_.target==(code<0x300?3:4)&&
  ((code&255)==1||tank_.id==modbus_u32(command_request_.words+2))&&
  ((code&255)==1?tank_.id==outcome_.value:(code&255)==4?tank_.state==4&&tank_.revision==outcome_.value:
   (code&255)==5?tank_.state==6:(code&255)==2?(tank_.mask&(1u<<outcome_.value))!=0:
   tank_.next==outcome_.value);
 if(code==1)return b==PollBlock::Alarms&&model_.alarm_status_valid;
 return false;
}
void ModbusClient::process_result(uint32_t now,const uint16_t*w){
 if(!pending_)return;
 const uint16_t*k=command_request_.words;
 bool match=modbus_u32(w)==modbus_u32(k+4)&&modbus_u32(w+2)==modbus_u32(k+6)&&w[4]==k[0]&&w[5]==k[1]&&
  modbus_u32(w+6)==modbus_u32(k+2)&&w[13]==k[8];
 if(!match){
  if(lost_write_&&!write_retry_&&outcome_.state!=CommandState::UnknownOutcome){
   write_retry_=true;retry_=true;active_=command_request_;active_block_=-4;retry_due_=now+50;attempt_=1;
  }return;
 }
 lost_write_=false;
 outcome_.exception=0;
 if(w[8]!=2)return;
 const uint32_t result_value=modbus_u32(w+11);
 const uint16_t code=k[1];
 if(w[9]==1){
  bool valid=true;
  if(code==2)valid=result_value==session_;
  else if(code==1)valid=!(result_value&~modbus_u32(k+2))&&!(result_value&~31u);
  else if(code==0x101||code==0x102){float factor=modbus_float(w+11);valid=std::isfinite(factor)&&factor>0;}
  else if(code==0x103)valid=result_value!=UINT32_MAX;
  else if((code&0xff00)==0x200||(code&0xff00)==0x300){
   if((code&255)==1)valid=result_value!=0;
   if((code&255)==2||(code&255)==3)valid=result_value<=3;
  }
  if(!valid){++data_errors_;return;}
 }
 pending_=false;outcome_.result=w[9];outcome_.detail=w[10];outcome_.value=modbus_u32(w+11);
 if(w[9]!=(k[1]==0?0:1)){outcome_.state=CommandState::Rejected;if(opening_){session_=0;opening_=false;}return;}
 if(opening_){
  opening_=false;
  if(queued_code_==Command::SessionOpen){outcome_.state=CommandState::Success;return;}
  build_command(queued_code_,queued_argument_,queued_generation_);command_started_=now;outcome_.state=CommandState::Pending;return;
 }
 if(queued_code_==Command::SessionClose){session_=0;outcome_.state=CommandState::Success;return;}
 if(queued_code_==Command::Nop){outcome_.state=CommandState::Success;return;}
 readback_=true;outcome_.state=CommandState::ReadingBack;
 for(unsigned b=0;b<unsigned(PollBlock::Count);++b){
  polls_[b].due_now=true;if(b!=unsigned(PollBlock::Firmware))polls_[b].absent=false;
 }
}
void ModbusClient::complete(uint32_t now,const ModbusResponse&r){
 if(!busy_||r.token!=active_.token||r.epoch!=active_.epoch)return;
 busy_=false;
 bool success=r.error==ResponseError::None&&r.count==active_.count;
 bool reachable=success||r.error==ResponseError::Exception;
 bool transient=r.error==ResponseError::Timeout||r.error==ResponseError::Crc||r.error==ResponseError::Frame||
  r.error==ResponseError::Exception&&r.exception==6;
 if(!success&&(active_block_==int(PollBlock::Firmware)||active_block_==int(PollBlock::Metadata)))
  model_.firmware.available=false;
 if(active_block_==int(PollBlock::Firmware)&&r.error==ResponseError::Exception&&r.exception==2){
  finish_poll(now,false,true);
  polls_[active_block_].absent=true;polls_[active_block_].link=LinkState::Unavailable;
  if(report_)report_("HALMET firmware metadata unsupported (optional block, exception 0x02)");
  return;
 }
 if(!success&&active_block_==-4){
  if(r.error==ResponseError::NotStarted){
   if(lost_write_)outcome_.state=CommandState::UnknownOutcome;
   else{pending_=false;outcome_.state=CommandState::Unavailable;session_=0;opening_=false;}
   if(report_)report_(lost_write_?"retry could not start; earlier write outcome remains unknown":"command could not start; no write queued");
  }
  else if(r.error==ResponseError::Exception&&lost_write_){
   retry_=false;outcome_.state=CommandState::UnknownOutcome;outcome_.exception=r.exception;
   outcome_.result=outcome_.detail=0;polls_[13].due_now=true;
   if(report_)report_("retry exception does not resolve original write; outcome unknown, writes blocked");
  }
  else if(r.error==ResponseError::Exception&&r.exception==6&&!write_retry_){
   write_retry_=true;retry_=true;retry_due_=now+50;attempt_=1;
   finish_poll(now,false,true);return;
  }
  else if(r.error==ResponseError::Exception){
   pending_=false;lost_write_=false;retry_=false;outcome_.state=CommandState::Rejected;
   outcome_.exception=r.exception;outcome_.result=outcome_.detail=0;
   session_=0;sequence_=0;opening_=false;
  }
  else{lost_write_=true;polls_[13].due_now=true;}
  finish_poll(now,false,reachable);return;
 }
 if(!success&&transient&&!attempt_){attempt_=1;retry_=true;retry_due_=now+50;if(reachable)failures_=0;return;}
 finish_poll(now,success,reachable);
 if(!success){if(prepare_&&active_preparation_){prepare_=false;outcome_.state=CommandState::Unavailable;}return;}
 if(active_block_==-3){
  server_session_=std::max(server_session_,modbus_u32(r.words+6));++prepare_step_;
  if(preparation_block()<0)start_user_command(now);
  return;
 }
 if(active_block_==-4)return;
 if(active_block_<0)return;
 auto b=PollBlock(active_block_);
 uint32_t oldboot=model_.boot_id,oldcaps=model_.capabilities;
 const bool decoded=decode_modbus_block(b,r.words,r.count,now,model_,tank_);
 if(!decoded)++data_errors_;
 if(b==PollBlock::Firmware&&!decoded&&report_)report_("invalid HALMET firmware metadata");
 if(b==PollBlock::Result&&decoded&&oldboot&&modbus_u32(r.words)&&modbus_u32(r.words)!=oldboot){
  observe_boot_change(modbus_u32(r.words));return;
 }
 uint32_t caps=MODBUS_POLLS[active_block_].capabilities;
 if(decoded&&caps&&polls_[0].seen&&!(model_.capabilities&caps)){
  const uint16_t*w=r.words;bool unavailable=false;
  switch(b){
  case PollBlock::Navigation:unavailable=w[4]==2&&w[8]==2;break;
  case PollBlock::Utc:unavailable=w[4]==2&&w[8]==2;break;
  case PollBlock::Rpm:unavailable=w[2]==2&&w[6]==2;break;
  case PollBlock::Hours:unavailable=w[2]==2&&w[6]==2;break;
  case PollBlock::Diesel:case PollBlock::Water:unavailable=w[2]==2&&w[6]==2;break;
  case PollBlock::Alarms:unavailable=w[6]==2;break;
  case PollBlock::Wind:unavailable=w[1]==2&&w[5]==2&&w[9]==2&&w[13]==2;break;
  case PollBlock::Sea:unavailable=w[8]==2&&w[9]==2&&w[10]==2&&w[11]==2;break;
  case PollBlock::Outside:unavailable=w[1]==2&&w[5]==2&&w[9]==2;break;
  case PollBlock::Depth:unavailable=w[2]==2;break;
  default:break;
  }
  polls_[active_block_].absent=unavailable;
 }
 if(b==PollBlock::Metadata){
  version_=model_.halmet_status_valid;
  if(oldcaps!=model_.capabilities)for(unsigned i=0;i<unsigned(PollBlock::Count);++i){
   if(i!=unsigned(PollBlock::Firmware))polls_[i].absent=false;polls_[i].due_now=true;
  }
  if(oldboot&&oldboot!=model_.boot_id){
   observe_boot_change(model_.boot_id);polls_[0].link=LinkState::Fresh;
  }
 }
 if(prepare_&&active_preparation_){
  if(b==PollBlock::Result)server_session_=std::max(server_session_,modbus_u32(r.words+2));
  ++prepare_step_;
  if(prepare_step_>=3&&preparation_block()<0)start_user_command(now);
  return;
 }
 if(b==PollBlock::Result&&r.words[8]<=2&&r.words[9]<=13&&r.words[10]<=6)process_result(now,r.words);
 if(readback_&&decoded&&readback_matches(b)){readback_=false;outcome_.state=CommandState::Success;}
}
AppModel ModbusClient::model()const{
 AppModel m=model_;
 m.data_errors=data_errors_;
 auto apply=[&](auto&v,PollBlock b){
  auto md=v.metadata();md.link=version_?polls_[unsigned(b)].link:LinkState::Stale;
  if(md.link!=LinkState::Fresh&&md.validity==ValueValidity::Valid)
   md.validity=md.link==LinkState::Unavailable?ValueValidity::Unavailable:ValueValidity::Stale;
  float f=NAN;v.try_get(f);v=AppValue<float>(f,md);
 };
 auto pmd=m.position.metadata();pmd.link=version_?polls_[1].link:LinkState::Stale;
 if(pmd.link!=LinkState::Fresh&&pmd.validity==ValueValidity::Valid)pmd.validity=pmd.link==LinkState::Unavailable?ValueValidity::Unavailable:ValueValidity::Stale;
 GeoPosition p={};m.position.try_get(p);m.position=AppValue<GeoPosition>(p,pmd);
 apply(m.sog_knots,PollBlock::Navigation);
 apply(m.engine_rpm,PollBlock::Rpm);apply(m.engine_running,PollBlock::Rpm);
 apply(m.engine_hours,PollBlock::Hours);apply(m.engine_exhaust_temperature_celsius,PollBlock::Hours);
 apply(m.diesel_liters,PollBlock::Diesel);apply(m.diesel_percent,PollBlock::Diesel);apply(m.diesel_capacity_liters,PollBlock::Diesel);
 apply(m.freshwater_liters,PollBlock::Water);apply(m.freshwater_percent,PollBlock::Water);apply(m.freshwater_capacity_liters,PollBlock::Water);
 apply(m.wind_speed_knots,PollBlock::Wind);apply(m.wind_gust_knots,PollBlock::Wind);apply(m.true_wind_angle_degrees,PollBlock::Wind);apply(m.true_wind_direction_degrees,PollBlock::Wind);
 apply(m.pressure_hectopascals,PollBlock::Outside);apply(m.outside_temperature_celsius,PollBlock::Outside);apply(m.humidity_percent,PollBlock::Outside);
 apply(m.depth_meters,PollBlock::Depth);apply(m.wave_height_m,PollBlock::Sea);apply(m.significant_wave_height_m,PollBlock::Sea);apply(m.wave_period_s,PollBlock::Sea);apply(m.roll_degrees,PollBlock::Sea);
 apply(m.rpm_factor,PollBlock::RpmMetadata);apply(m.raw_rpm,PollBlock::RpmMetadata);
 m.halmet_status_valid=m.halmet_status_valid&&polls_[0].link==LinkState::Fresh&&!down_;
 m.firmware.available=m.firmware.available&&version_&&m.halmet_status_valid&&
  polls_[unsigned(PollBlock::Firmware)].link==LinkState::Fresh&&!down_;
 m.n2k_status_valid=m.n2k_status_valid&&polls_[0].link==LinkState::Fresh&&!down_;
 m.utc_time_valid=m.utc_time_valid&&polls_[2].link==LinkState::Fresh&&!down_;
 m.local_utc_offset_valid=m.local_utc_offset_valid&&polls_[2].link==LinkState::Fresh&&!down_;
 m.alarm_status_valid=m.alarm_status_valid&&polls_[7].link==LinkState::Fresh&&!down_;
 m.diagnostic_valid=m.diagnostic_valid&&polls_[9].link==LinkState::Fresh&&!down_;
 m.n2k_metadata.link=polls_[0].link;m.utc_metadata.link=m.offset_metadata.link=polls_[2].link;
 m.alarm_metadata.link=polls_[7].link;
 return m;
}
}
