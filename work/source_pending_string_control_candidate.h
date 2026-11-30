#pragma once
#include <vector>
#include <string>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <stdexcept>

// Tested pending controls with no bounds, callbacks, queue or ICvar service.
// Native CRT handles ordinary ASCII/C-locale scans; no original runtime ABI.
struct SourcePendingStringControlCandidate {
    uint32_t stage=0,capacity=0;int32_t integer=0;float number=0;
    std::vector<uint8_t> bytes;
    void convert(const char* value) {
        int r=0,g=0,b=0,a=255;int count=sscanf_s(value,"%i %i %i %i",&r,&g,&b,&a);
        if(count>=3&&uint32_t(r)<=255&&uint32_t(g)<=255&&uint32_t(b)<=255&&uint32_t(a)<=255){
            uint32_t packed=uint32_t(r)|(uint32_t(g)<<8)|(uint32_t(b)<<16)|(uint32_t(a)<<24);
            std::memcpy(&integer,&packed,4);number=float(integer);return;
        }
        number=float(std::strtod(value,nullptr));
        if(!std::isfinite(number))throw std::invalid_argument("finite control domain required");
        integer=number>=-2147483648.0f&&number<2147483648.0f?int32_t(number):INT32_MIN;
    }
    void construct(const std::string& initial) {
        if(stage)throw std::invalid_argument("fresh pending control required");
        capacity=uint32_t(initial.size()+1);bytes.assign(initial.begin(),initial.end());bytes.push_back(0);
        convert(initial.c_str());stage=1;
    }
    void set(const std::string& value) {
        if(stage!=1)throw std::invalid_argument("live pending control required");
        convert(value.c_str());
        if(value.size()+1>capacity){capacity=uint32_t(value.size()+1);bytes.assign(capacity,0xa5);}
        std::memcpy(bytes.data(),value.c_str(),value.size()+1);
    }
    void retire(){if(stage!=1)throw std::invalid_argument("live pending control required");bytes.clear();stage=2;}
};
