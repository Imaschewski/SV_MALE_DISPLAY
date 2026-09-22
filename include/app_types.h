#pragma once
#include <stdint.h>
namespace svmale {
enum class Alarm:uint8_t{Fire=0,Oil=1,Exhaust=2,EngineTemp=3,Bilge=4,None=255};
enum class Page:uint8_t{Home,Charts,Weather,Tanks,Engine,Settings,System};
enum class BacklightMode:uint8_t{Off,On,Auto};
enum class ThemeMode:uint8_t{Auto,Day,Night};
struct Model{char time[6]="--:--";char lat[20]="--° --.---' -";char lon[20]="---° --.---' -";float tws=0,gust=0,twa=0,twd=0,pressure=1013.2f,outside=0,humidity=0,water=0,diesel=150,fresh=150,rpm=0,hours=0;uint8_t active=0,muted=0;bool gps=false,n2k=false,halmet=false,rpm_signal=false;char halmet_fw[12]="--";};
}
