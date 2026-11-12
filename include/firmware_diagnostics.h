#pragma once
#include "app_types.h"
#include "firmware_build.h"
#include <cstdio>

namespace svmale {
inline void format_firmware_diagnostics(const Model& model,char* output,size_t size){
 char firmware[40]="nicht verfügbar",build[40]="nicht verfügbar";
 char protocol[48]="Protokoll: nicht verfügbar",boot[48]="Boot-ID nicht verfügbar";
 if(!model.synthetic_data&&model.halmet){
  std::snprintf(protocol,sizeof(protocol),"Protokoll: Modbus V%u.%u",model.protocol_major,model.protocol_minor);
  std::snprintf(boot,sizeof(boot),"Boot-ID %lu",static_cast<unsigned long>(model.boot_id));
  if(model.firmware.available){
   std::snprintf(firmware,sizeof(firmware),"%u.%u.%u",model.firmware.major,model.firmware.minor,model.firmware.patch);
   if(model.firmware.git_known)
    std::snprintf(build,sizeof(build),"%07lx%s",static_cast<unsigned long>(model.firmware.git_hash),model.firmware.dirty?"-dirty":"");
   else std::snprintf(build,sizeof(build),"unknown");
  }
 }
 char state[12]="--";
 if(!model.synthetic_data&&model.diagnostic_valid)
  std::snprintf(state,sizeof(state),"%u",model.communication_state);
 std::snprintf(output,size,
  "DISPLAY\nFirmware " FIRMWARE_VERSION_STRING "\nBuild " FIRMWARE_BUILD_ID
  "\nHALMET\nFirmware %s\nBuild %s\nKOMMUNIKATION\n%s\n%s / STATUS %s / DATENFEHLER %lu",
  firmware,build,protocol,boot,state,static_cast<unsigned long>(model.data_errors));
}
}
