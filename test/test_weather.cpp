#include "weather_logic.h"
#include <cassert>
#include <cstring>
using namespace svmale;int main(){WeatherTrend w{-4,-1,6,12,25,35,1000,8};assert(strstr(weather_hint(w),"RASCHE"));WeatherTrend g{0,0,0,0,35,44,1010,10};assert(strstr(weather_hint(g),"GALE"));}
