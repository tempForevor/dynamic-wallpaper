#pragma once

#include <cstdint>
#include <memory>
extern "C"{
    #include <libavformat/avformat.h>
    #include <libavcodec/codec.h>
    #include <libavcodec/avcodec.h>
    #include <libavcodec/codec_par.h>
    #include <libavcodec/packet.h>
    #include <libavutil/frame.h>
    #include <libavutil/mem.h>
    #include <libswscale/swscale.h>
}

namespace VideoDecoder {

    struct AVFormatContextDeleter{
        void operator()(AVFormatContext *ctx){
            if(ctx == nullptr)return;
            avformat_close_input(&ctx);
            ctx = nullptr;
        }
    };
    using SP_AVFormatContext = std::unique_ptr<AVFormatContext,AVFormatContextDeleter>;
    struct AVCodecContextDeleter{
        void operator()(AVCodecContext *ctx){
            if(ctx == nullptr)return;
            avcodec_free_context(&ctx);
            ctx = nullptr;
        }
    }; 
    using SP_AVCodecContext = std::unique_ptr<AVCodecContext,AVCodecContextDeleter>;
    struct SwsContextDeleter{
        void operator()(SwsContext *ctx){
            if(ctx == nullptr)return;
            sws_freeContext(ctx);
            ctx = nullptr;
        }
    };
    using SP_SwsContext = std::unique_ptr<SwsContext,SwsContextDeleter>;
    struct AVFrameDeleter{
        void operator()(AVFrame *frame){
            if(frame == nullptr)return;
            av_frame_free(&frame);
            frame = nullptr;
        }
    };
    using SP_AVFrame = std::unique_ptr<AVFrame,AVFrameDeleter>;
    struct AVBufferDeleter{
        void operator()(uint8_t *buffer){
            if(buffer == nullptr)return;
            av_free(buffer);
            buffer = nullptr;
        }
    };
    using SP_AVBuffer = std::unique_ptr<uint8_t,AVBufferDeleter>;
    struct AVPacketDeleter{
        void operator()(AVPacket *pkt){
            if(pkt == nullptr)return;
            av_packet_free(&pkt);
            pkt = nullptr;
        }
    };
    using SP_AVPacketPtr = std::unique_ptr<AVPacket,AVPacketDeleter>;
}