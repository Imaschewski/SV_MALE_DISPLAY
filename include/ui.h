#pragma once
#include "app_types.h"
namespace svmale {void ui_init();void ui_set_model(const Model&);void ui_tick();}
namespace svmale {
inline const char* alarm_display_text(const Model& model,Alarm alarm){
 const uint8_t bit=1u<<static_cast<uint8_t>(alarm);
 if(!(model.active&bit))return nullptr;
 static const char* const active[]={
  "FEUER IM MOTORRAUM!","MOTORÖLDRUCK ZU NIEDRIG!","ABGAS ZU HEISS!",
  "MOTOR ZU HEISS!","WASSER IN DER BILGE!"};
 return active[static_cast<uint8_t>(alarm)];
}
inline const char* alarm_ack_button_text(const Model& model){
 if(!model.alarm_status_valid)return "VERALTET - QUITTIERUNG GESPERRT";
 if(!model.active||!model.alarm_horn_acknowledged)return "HORN QUITTIEREN";
 if(model.active&(model.active-1))return "HORN QUITTIERT";
 if(!(model.active&model.muted))return "HORN QUITTIEREN";
 static const char* const acknowledged[]={
  "FEUER QUITTIERT","MOTORÖLDRUCKALARM QUITTIERT","ABGASTEMPERATUR WARNUNG QUITTIERT",
  "ÜBERTEMPERATUR QUITTIERT","BILGENALARM QUITTIERT"};
 unsigned alarm=0;
 while(!(model.active&(1u<<alarm)))++alarm;
 return acknowledged[alarm];
}
inline uint32_t alarm_display_color(Alarm alarm){
 return alarm==Alarm::Bilge?0x087CC4:(alarm==Alarm::Oil?0xE69F00:0xC62828);
}
}
