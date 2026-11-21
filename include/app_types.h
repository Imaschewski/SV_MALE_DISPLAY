#pragma once
#include <stdint.h>
#include <math.h>
namespace svmale {
enum class Alarm:uint8_t{Fire=0,Oil=1,Exhaust=2,EngineTemp=3,Bilge=4,None=255};
enum class Page:uint8_t{Home,Charts,Weather,Tanks,Engine,Settings,System};
enum class BacklightMode:uint8_t{Off,On,Auto};
enum class ThemeMode:uint8_t{Auto,Day,Night};
enum class ValueValidity:uint8_t{Unknown,Valid,Invalid,Stale,Unavailable};
enum class SeaStateTrend:uint8_t{Unknown,Increasing,Stable,Decreasing};
enum class SeaStateStatus:uint8_t{Unknown,NotEnoughData,Valid,InputStale,InvalidInput,Rebuilding};
inline ValueValidity measurement_quality_from_halmet(uint16_t code){
	switch(code){
	case 0:return ValueValidity::Valid;
	case 1:return ValueValidity::Invalid;
	case 2:return ValueValidity::Unavailable;
	case 3:return ValueValidity::Stale;
	default:return ValueValidity::Unknown;
	}
}
inline SeaStateTrend sea_state_trend_from_halmet(uint16_t code){
	switch(code){
	case 0:return SeaStateTrend::Unknown;
	case 1:return SeaStateTrend::Increasing;
	case 2:return SeaStateTrend::Stable;
	case 3:return SeaStateTrend::Decreasing;
	default:return SeaStateTrend::Unknown;
	}
}
inline SeaStateStatus sea_state_status_from_halmet(uint16_t code){
	switch(code){
	case 0:return SeaStateStatus::NotEnoughData;
	case 1:return SeaStateStatus::Valid;
	case 2:return SeaStateStatus::InputStale;
	case 3:return SeaStateStatus::InvalidInput;
	case 4:return SeaStateStatus::Rebuilding;
	default:return SeaStateStatus::Unknown;
	}
}
enum class ValueSource:uint8_t{Unknown,Synthetic,UartApplication,HalmetModbus};
enum class LinkState:uint8_t{Unavailable,Fresh,Stale,Down};
enum class ValueUnit:uint8_t{Unspecified,TimeOfDay,Degrees,Knots,Meters,Rpm,Hours,Percent,Liters,Hectopascals,Celsius,Seconds,Dimensionless,Ohms,Volts,Milliseconds,Minutes};
struct ValueMetadata{
	ValueUnit unit;
	ValueValidity validity;
	ValueSource source;
	uint64_t timestamp_ms;
	bool has_timestamp;
	uint32_t source_age_s=UINT32_MAX;
	LinkState link=LinkState::Unavailable;
	ValueValidity source_validity=ValueValidity::Unknown;
	ValueMetadata():unit(ValueUnit::Unspecified),validity(ValueValidity::Unavailable),source(ValueSource::Unknown),timestamp_ms(0),has_timestamp(false){}
	ValueMetadata(ValueUnit value_unit,ValueValidity value_validity,ValueSource value_source,uint64_t value_timestamp_ms,bool value_has_timestamp):unit(value_unit),validity(value_validity),source(value_source),timestamp_ms(value_timestamp_ms),has_timestamp(value_has_timestamp){}
};
template<typename T>
class AppValue{
public:
	AppValue():value_{},metadata_(){}
	AppValue(const T& value,const ValueMetadata& metadata):value_(value),metadata_(metadata){}
	bool available()const{return metadata_.validity==ValueValidity::Valid&&metadata_.unit!=ValueUnit::Unspecified&&metadata_.source!=ValueSource::Unknown&&metadata_.has_timestamp&&(metadata_.source!=ValueSource::HalmetModbus||metadata_.link==LinkState::Fresh);}
	bool try_get(T& value)const{if(!available())return false;value=value_;return true;}
	const ValueMetadata& metadata()const{return metadata_;}
	bool age_ms(uint64_t now_ms,uint64_t& age)const{if(!metadata_.has_timestamp||now_ms<metadata_.timestamp_ms)return false;age=now_ms-metadata_.timestamp_ms;return true;}
private:
	T value_;
	ValueMetadata metadata_;
};
struct TimeOfDay{uint8_t hours;uint8_t minutes;};
struct GeoPosition{float latitude_degrees;float longitude_degrees;};
struct FirmwareMetadata{
	uint16_t major=0,minor=0,patch=0;
	uint32_t git_hash=0;
	bool git_known=false,dirty=false,available=false;
};
struct AppModel{
	ValueSource source=ValueSource::Unknown;
	FirmwareMetadata firmware;
	uint16_t protocol_major=0,protocol_minor=0;
	uint32_t boot_id=0,capabilities=0;
	uint32_t modbus_uptime_s=0,data_errors=0;
	uint16_t communication_state=0,last_terminal_sequence=0,last_terminal_result=0;
	bool diagnostic_valid=false;
	uint16_t halmet_flags=0,alarm_generation=0,alarm_flags=0;
	ValueMetadata utc_metadata,offset_metadata,n2k_metadata,alarm_metadata;
	AppValue<float> engine_running;
	uint32_t alarm_acknowledgeable_mask=0;
	bool real_alarm_cached=false;
	AppValue<float> diesel_capacity_liters,freshwater_capacity_liters;
	uint16_t diesel_configuration_flags=0,freshwater_configuration_flags=0;
	AppValue<float> rpm_factor,raw_rpm;
	uint32_t rpm_revision=0;
	uint64_t utc_timestamp_ms=0;
	bool utc_time_valid=false;
	uint32_t utc_received_ms=0;
	bool n2k_status_active=false;
	bool n2k_status_valid=false;
	uint32_t n2k_status_received_ms=0;
	bool halmet_status_valid=false;
	uint32_t halmet_status_received_ms=0;
	uint32_t alarm_active_mask=0;
	uint32_t alarm_acknowledged_mask=0;
	bool alarm_status_valid=false;
	uint32_t alarm_status_received_ms=0;
	int16_t local_utc_offset_minutes=0;
	bool local_utc_offset_valid=false;
	AppValue<TimeOfDay> time;
	AppValue<GeoPosition> position;
	AppValue<float> sog_knots;
	AppValue<float> depth_meters;
	AppValue<float> wind_speed_knots;
	AppValue<float> wind_gust_knots;
	AppValue<float> true_wind_angle_degrees;
	AppValue<float> true_wind_direction_degrees;
	AppValue<float> engine_rpm;
	AppValue<float> engine_hours;
	AppValue<float> engine_exhaust_temperature_celsius;
	AppValue<float> diesel_percent;
	AppValue<float> diesel_liters;
	AppValue<float> freshwater_percent;
	AppValue<float> freshwater_liters;
	AppValue<float> pressure_hectopascals;
	AppValue<float> outside_temperature_celsius;
	AppValue<float> humidity_percent;
	AppValue<float> wave_height_m;
	AppValue<float> significant_wave_height_m;
	AppValue<float> wave_period_s;
	SeaStateTrend sea_state_trend=SeaStateTrend::Unknown;
	SeaStateStatus sea_state_status=SeaStateStatus::Unknown;
	// Upstream ages, not receipt times; UINT32_MAX means no valid time reference.
	uint32_t sea_state_age_s=UINT32_MAX;
	uint32_t roll_age_s=UINT32_MAX;
	AppValue<float> heave_m;
	AppValue<float> roll_degrees;
};
struct Model{
	FirmwareMetadata firmware;
	uint16_t protocol_major=0,protocol_minor=0;
	uint32_t boot_id=0,modbus_uptime_s=0,data_errors=0;
	uint16_t communication_state=0;
	bool diagnostic_valid=false;
	AppValue<float> rpm_factor,raw_rpm;
	uint32_t rpm_revision=0;
	float diesel_capacity=NAN,fresh_capacity=NAN;
	uint16_t diesel_configuration_flags=0,fresh_configuration_flags=0;
	bool real_alarm_cached=false,alarm_ack_enabled=false,alarm_horn_acknowledged=false;
	int16_t local_utc_offset_minutes=0;
	bool local_utc_offset_valid=false;
	int64_t local_timestamp_ms=0;
	AppValue<float> wave_height_m;
	AppValue<float> significant_wave_height_m;
	AppValue<float> wave_period_s;
	SeaStateTrend sea_state_trend=SeaStateTrend::Unknown;
	SeaStateStatus sea_state_status=SeaStateStatus::Unknown;
	uint32_t sea_state_age_s=UINT32_MAX;
	uint32_t roll_age_s=UINT32_MAX;
	AppValue<float> heave_m;
	AppValue<float> roll_degrees;
char time[6]="--:--";char lat[20]="--° --.---' -";char lon[20]="---° --.---' -";uint64_t utc_timestamp_ms=0;float latitude_degrees=0.0f,longitude_degrees=0.0f;char local_time[6]="--:--";float sog=0,depth=0,tws=0,gust=0,twa=0,twd=0,pressure=1013.2f,outside=0,humidity=0,water=0,diesel=150,fresh=150,diesel_percent=0,fresh_percent=0,rpm=0,hours=0,exhaust_temperature=0;ValueValidity depth_validity=ValueValidity::Unavailable,tws_validity=ValueValidity::Unavailable,twd_validity=ValueValidity::Unavailable;uint8_t active=0,muted=0,meteo_valid=0;bool gps=false,n2k=false,halmet=false,rpm_signal=false,position_valid=false,utc_time_valid=false,local_time_valid=false,synthetic_data=false,gust_simulated=false,alarm_status_valid=false;char halmet_fw[12]="--";};
}
