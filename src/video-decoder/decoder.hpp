#pragma once

#include <string>
#include "decode_context.hpp"

namespace VideoDecoder {
    bool file_exist(std::string path);

    int decode(std::string path,int screenWid,int screenHig,double &delay,std::unique_ptr<DecoderContext> &result);
}