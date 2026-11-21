#include "app_model_adapter.h"
#include "meteo_history.h"
#include "modbus_client.h"
#include <cmath>
#include <cstdio>
#include <ctime>
namespace svmale {
namespace {
bool value(const AppValue<float>&s,float&v){if(s.try_get(v)&&std::isfinite(v))return true;v=NAN;return false;}
AppValue<float> sea(const AppValue<float>&s,SeaStateStatus status){
 ValueMetadata md=s.metadata();
 if(status==SeaStateStatus::InputStale)md.validity=ValueValidity::Stale;
 else if(status==SeaStateStatus::InvalidInput)md.validity=ValueValidity::Invalid;
 else if(status==SeaStateStatus::Unknown)md.validity=ValueValidity::Unknown;
 return AppValue<float>([&](){float f=NAN;s.try_get(f);return f;}(),md);
}
void coordinate(float v,bool lon,char*out,size_t n){
 float a=std::fabs(v);unsigned d=unsigned(a);
 std::snprintf(out,n,lon?"%03u°%06.3f' %c":"%02u°%06.3f' %c",d,(a-d)*60,lon?(v<0?'W':'E'):(v<0?'S':'N'));
}
}
void adapt_real_app_model(const AppModel&a,uint32_t now,Model&m){
 m=Model{};m.synthetic_data=false;
 m.firmware=a.firmware;m.protocol_major=a.protocol_major;m.protocol_minor=a.protocol_minor;
 m.boot_id=a.boot_id;m.modbus_uptime_s=a.modbus_uptime_s;
 m.data_errors=a.data_errors;m.communication_state=a.communication_state;
 m.diagnostic_valid=a.diagnostic_valid;
 m.rpm_factor=a.rpm_factor;m.raw_rpm=a.raw_rpm;m.rpm_revision=a.rpm_revision;
 m.utc_timestamp_ms=a.utc_timestamp_ms+uint32_t(now-a.utc_received_ms);
 m.utc_time_valid=a.utc_time_valid&&m.utc_timestamp_ms<=253402300799999ULL;
 m.local_utc_offset_minutes=a.local_utc_offset_minutes;m.local_utc_offset_valid=a.local_utc_offset_valid;
 if(m.utc_time_valid&&m.local_utc_offset_valid){
  int64_t local=int64_t(m.utc_timestamp_ms)+int64_t(a.local_utc_offset_minutes)*60000;
  if(local>=0&&local<=253402300799999LL){
   time_t seconds=local/1000;tm parts={};
#if defined(_WIN32)
   const tm *decoded=std::gmtime(&seconds);
   if(decoded)parts=*decoded;
#else
   const tm *decoded=gmtime_r(&seconds,&parts);
#endif
   if(decoded&&strftime(m.local_time,sizeof(m.local_time),"%H:%M",&parts)==5){
    m.local_time_valid=true;m.local_timestamp_ms=local;
   }
  }
 }
 GeoPosition p;
 m.position_valid=a.position.try_get(p);
 if(m.position_valid){m.latitude_degrees=p.latitude_degrees;m.longitude_degrees=p.longitude_degrees;coordinate(p.latitude_degrees,false,m.lat,sizeof(m.lat));coordinate(p.longitude_degrees,true,m.lon,sizeof(m.lon));}
 else{m.latitude_degrees=m.longitude_degrees=NAN;snprintf(m.lat,sizeof(m.lat),"--");snprintf(m.lon,sizeof(m.lon),"--");}
 m.gps=m.position_valid;m.n2k=a.n2k_status_valid&&a.n2k_status_active;m.halmet=a.halmet_status_valid;
 m.alarm_status_valid=a.alarm_status_valid;m.real_alarm_cached=a.real_alarm_cached;
 m.active=a.real_alarm_cached?a.alarm_active_mask:0;m.muted=a.real_alarm_cached?a.alarm_acknowledged_mask:0;
 m.alarm_ack_enabled=a.alarm_status_valid&&(a.alarm_flags&16)&&(a.alarm_active_mask&a.alarm_acknowledgeable_mask&~a.alarm_acknowledged_mask);
 m.alarm_horn_acknowledged=a.alarm_status_valid&&a.alarm_active_mask&&
  !(a.alarm_active_mask&a.alarm_acknowledgeable_mask&~a.alarm_acknowledged_mask);
 m.depth_validity=a.depth_meters.metadata().link==LinkState::Stale?ValueValidity::Stale:a.depth_meters.metadata().validity;
 m.tws_validity=a.wind_speed_knots.metadata().link==LinkState::Stale?ValueValidity::Stale:a.wind_speed_knots.metadata().validity;
 m.twd_validity=a.true_wind_direction_degrees.metadata().link==LinkState::Stale?ValueValidity::Stale:a.true_wind_direction_degrees.metadata().validity;
 value(a.sog_knots,m.sog);value(a.depth_meters,m.depth);
 if(value(a.wind_speed_knots,m.tws))m.meteo_valid|=METEO_VALID_TWS;
 if(value(a.wind_gust_knots,m.gust))m.meteo_valid|=METEO_VALID_GUST;
 if(value(a.true_wind_angle_degrees,m.twa))m.meteo_valid|=METEO_VALID_TWA;
 if(value(a.true_wind_direction_degrees,m.twd))m.meteo_valid|=METEO_VALID_TWD;
 if(value(a.pressure_hectopascals,m.pressure))m.meteo_valid|=METEO_VALID_PRESSURE;
 if(value(a.outside_temperature_celsius,m.outside))m.meteo_valid|=METEO_VALID_TEMPERATURE;
 if(value(a.humidity_percent,m.humidity))m.meteo_valid|=METEO_VALID_HUMIDITY;
 value(a.engine_rpm,m.rpm);value(a.engine_hours,m.hours);value(a.engine_exhaust_temperature_celsius,m.exhaust_temperature);
 value(a.diesel_liters,m.diesel);value(a.diesel_percent,m.diesel_percent);value(a.diesel_capacity_liters,m.diesel_capacity);
 value(a.freshwater_liters,m.fresh);value(a.freshwater_percent,m.fresh_percent);value(a.freshwater_capacity_liters,m.fresh_capacity);
 m.diesel_configuration_flags=a.diesel_configuration_flags;m.fresh_configuration_flags=a.freshwater_configuration_flags;
 m.wave_height_m=sea(a.wave_height_m,a.sea_state_status);m.significant_wave_height_m=sea(a.significant_wave_height_m,a.sea_state_status);m.wave_period_s=sea(a.wave_period_s,a.sea_state_status);
 m.sea_state_status=a.sea_state_status;m.sea_state_trend=a.sea_state_trend;
 m.sea_state_age_s=displayed_source_age(a.wave_height_m.metadata(),now);m.roll_age_s=displayed_source_age(a.roll_degrees.metadata(),now);
 m.roll_degrees=a.roll_degrees;
}
}
