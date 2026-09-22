#include "protocol.h"
namespace svmale {uint16_t crc16(const uint8_t*d,size_t n,uint16_t c){while(n--){c^=(uint16_t)(*d++)<<8;for(uint8_t i=0;i<8;i++)c=(c&0x8000)?(uint16_t)((c<<1)^0x1021):(uint16_t)(c<<1);}return c;}}
