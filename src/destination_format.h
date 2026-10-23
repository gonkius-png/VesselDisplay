#pragma once
#include <Arduino.h>
#include "port_names.h"

static String destinationText(const char* raw)
{
    String original=raw;original.trim();String code;
    for(unsigned i=0;i<original.length();i++){
        char c=original[i];if(c==' ')continue;
        if(c>='a' && c<='z')c-=32;code+=c;
    }
    // Accept exactly two registered ports separated by >. Other free text stays intact.
    if(code.length()==11 && code[5]=='>'){
        String origin=code.substring(0,5),destination=code.substring(6);
        if(findPort(origin.c_str()) && findPort(destination.c_str()))code=destination;
    }
    const PortEntry* port=code.length()==5?findPort(code.c_str()):nullptr;
    if(!port)return original;
    const char* name=reinterpret_cast<const char*>(PORT_NAMES+port->offset);
    return code+" - "+String(name)+", "+PORT_COUNTRIES[port->country];
}

