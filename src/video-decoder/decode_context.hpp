#pragma once

#include "center_logger.hpp"
#include "vd_def.hpp"
#include <cstdint>
#include <memory>
#include <spdlog/logger.h>
#include <spdlog/spdlog.h>

namespace VideoDecoder {
    static auto context_logger = CenterLogger::getLogger("DecoderContext");
    struct DecoderContext{
        SP_AVFormatContext ctx;
        SP_AVPacketPtr pkt;
        int video_stream_id;
        SP_AVCodecContext codecctx;
        SP_AVFrame frame;
        SP_AVFrame rgb_frame;
        SP_AVBuffer buffer;
        int num_bytes;
        SP_SwsContext swsctx;
        DecoderContext(
            SP_AVFormatContext &v_ctx,
            SP_AVCodecContext &v_codecctx,
            SP_SwsContext &v_swsctx,
            SP_AVFrame &v_frame,
            SP_AVFrame &v_rgb_frame,
            SP_AVPacketPtr &v_pkt,
            SP_AVBuffer &v_buffer,
            int v_video_stream_id,
            int v_num_bytes){

            ctx = std::move(v_ctx);
            codecctx = std::move(v_codecctx);
            swsctx = std::move(v_swsctx);
            frame = std::move(v_frame);
            rgb_frame = std::move(v_rgb_frame);
            pkt = std::move(v_pkt);
            buffer = std::move(v_buffer);
            video_stream_id = v_video_stream_id;
            num_bytes = v_num_bytes;
        }
        DecoderContext() = delete;
        void getTarget(SP_AVBuffer &target){
            target.reset((uint8_t*)av_malloc(num_bytes));
            if(!target.get()){
                context_logger->error("Cannot allocate buffer for a video frame.");
            }
        }
        void decodeFrame(uint8_t **target){
            bool new_frame = false;
            int res;
            while (res = av_read_frame(ctx.get(), pkt.get()),res >= 0) {
                if (pkt->stream_index == video_stream_id) {
                    if (avcodec_send_packet(codecctx.get(), pkt.get()) < 0) {
                        context_logger->error("Error while sending packet to codec");
                        av_packet_unref(pkt.get());
                        continue;
                    }
                    int ret = avcodec_receive_frame(codecctx.get(), frame.get());
                    if (ret == 0 && frame->data[0]) {
                        sws_scale(swsctx.get(),
                            frame->data, frame->linesize,
                            0, codecctx->height,
                            rgb_frame->data, rgb_frame->linesize);
                        if (rgb_frame->data[0]) {
                            new_frame = true;
                        }
                        else {
                            context_logger->error("Invalid video frame data");
                        }
                        av_packet_unref(pkt.get());
                        break;
                    }
                    else if (ret < 0 && ret != AVERROR(EAGAIN)) {
                        char err_buf[128];
                        av_make_error_string(err_buf, 128, ret);
                        context_logger->error("Error while receving frame: {}",err_buf);
                    }
                }
                av_packet_unref(pkt.get());
            }

            if (!new_frame && (res < 0)) {
                av_seek_frame(ctx.get(), video_stream_id, 0, AVSEEK_FLAG_BACKWARD);
                avcodec_flush_buffers(codecctx.get());
                return;
            }
            // if(!target.get() || target.get() == nullptr){
               // getTarget(target);
            // }
            // memcpy(target.get(), rgb_frame->data[0], num_bytes);
            *target = rgb_frame->data[0];
        }
    }; 
}