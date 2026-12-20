#pragma once


#include "center_logger.hpp"
#include "vd_def.hpp"
#include <cstdint>
#include <libavcodec/defs.h>
#include <libavfilter/avfilter.h>
#include <libavutil/avutil.h>
#include <libavutil/frame.h>
#include <memory>
#include <spdlog/logger.h>
#include <spdlog/spdlog.h>

namespace VideoDecoder {
    static auto context_logger = CenterLogger::getLogger("DecoderContext");
    struct DecoderContext{
        bool hardware = false;
        virtual ~DecoderContext() = default;
        virtual void decodeFrame(uint8_t **target,bool discard=false) = 0;
    };
    struct SoftwareDecoderContext : public DecoderContext{
        SP_AVFormatContext ctx;
        SP_AVPacketPtr pkt;
        int video_stream_id;
        SP_AVCodecContext codecctx;
        SP_AVFrame frame;
        SP_AVFrame rgb_frame;
        SP_AVBuffer buffer;
        int num_bytes;
        SP_SwsContext swsctx;

        int64_t current_pts = 0;
        double frame_delay = 0.0;
        SoftwareDecoderContext(
            bool v_hardware,
            SP_AVFormatContext &v_ctx,
            SP_AVCodecContext &v_codecctx,
            SP_SwsContext &v_swsctx,
            SP_AVFrame &v_frame,
            SP_AVFrame &v_rgb_frame,
            SP_AVPacketPtr &v_pkt,
            SP_AVBuffer &v_buffer,
            int v_video_stream_id,
            int v_num_bytes){

            hardware = v_hardware;
            ctx = std::move(v_ctx);
            codecctx = std::move(v_codecctx);
            swsctx = std::move(v_swsctx);
            frame = std::move(v_frame);
            rgb_frame = std::move(v_rgb_frame);
            pkt = std::move(v_pkt);
            buffer = std::move(v_buffer);
            video_stream_id = v_video_stream_id;
            num_bytes = v_num_bytes;

            frame_delay = (double)ctx->streams[video_stream_id]->avg_frame_rate.den /
                ctx->streams[video_stream_id]->avg_frame_rate.num;
        }
        SoftwareDecoderContext() = delete;
        ~SoftwareDecoderContext() override = default;
        void getTarget(SP_AVBuffer &target){
            target.reset((uint8_t*)av_malloc(num_bytes));
            if(!target.get()){
                context_logger->error("Cannot allocate buffer for a video frame.");
            }
        }
        void decodeFrame(uint8_t **target,bool discard=false) override{
            bool new_frame = false;
            int res;
            while (res = av_read_frame(ctx.get(), pkt.get()),res >= 0) {
                if (pkt->stream_index == video_stream_id) {        
                    if (avcodec_send_packet(codecctx.get(), pkt.get()) < 0) {
                        context_logger->error("Error while sending packet to codec");
                        av_packet_unref(pkt.get());
                        continue;
                    }
                    av_frame_unref(frame.get());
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
                av_frame_unref(frame.get());
                av_seek_frame(ctx.get(), video_stream_id, 0, AVSEEK_FLAG_BACKWARD);
                avcodec_flush_buffers(codecctx.get());
                return;
            }
            *target = rgb_frame->data[0];
        }
    }; 

    struct HardwareDecoderContext : public DecoderContext{
        bool hardware_scale = false;

        SP_AVFormatContext ctx;
        SP_AVPacketPtr pkt;
        int video_stream_id;
        SP_AVCodecContext codecctx;
        SP_AVFrame frame;
        SP_AVFrame rgb_frame;
        SP_AVBuffer buffer;
        int num_bytes;
        SP_SwsContext swsctx;

        int64_t current_pts = 0;
        double frame_delay = 0.0;

        SP_AVFilterGraph filter_graph;
        SP_AVFrame sv_frame;
        AVFilterContext *buffersrc_ctx;
        AVFilterContext *buffersink_ctx;
        HardwareDecoderContext(bool v_hardware,bool v_hardware_scale,
            SP_AVFormatContext &v_ctx, SP_AVCodecContext &v_codecctx, SP_SwsContext &v_swsctx,
            SP_AVFrame &v_frame, SP_AVFrame &v_rgb_frame, SP_AVFrame &v_sv_frame,
            SP_AVPacketPtr &v_pkt, SP_AVBuffer &v_buffer,
            SP_AVFilterGraph &v_filter_graph,
            AVFilterContext* v_buffersrc_ctx,AVFilterContext* v_buffersink_ctx,
            int v_video_stream_id, int v_num_bytes)
            {

            hardware = v_hardware;
            ctx = std::move(v_ctx);
            codecctx = std::move(v_codecctx);
            swsctx = std::move(v_swsctx);
            frame = std::move(v_frame);
            rgb_frame = std::move(v_rgb_frame);
            pkt = std::move(v_pkt);
            buffer = std::move(v_buffer);
            video_stream_id = v_video_stream_id;
            num_bytes = v_num_bytes;

            frame_delay = (double)ctx->streams[video_stream_id]->avg_frame_rate.den /
                ctx->streams[video_stream_id]->avg_frame_rate.num;
            
            hardware_scale = v_hardware_scale;
            sv_frame = std::move(v_sv_frame);
            filter_graph = std::move(v_filter_graph);

            buffersrc_ctx = v_buffersrc_ctx;
            buffersink_ctx = v_buffersink_ctx;
        }
        HardwareDecoderContext() = delete;
        ~HardwareDecoderContext() override = default;

        void decodeFrame(uint8_t **target,bool discard=false) override{
            // std::clog << "Using hardware decoding" << std::endl;
            bool new_frame = false;
            int res;
            while (res = av_read_frame(ctx.get(), pkt.get()),res >= 0) {
                if (pkt->stream_index == video_stream_id) {        
                    if (avcodec_send_packet(codecctx.get(), pkt.get()) < 0) {
                        context_logger->error("Error while sending packet to codec");
                        av_packet_unref(pkt.get());
                        continue;
                    }
                    av_frame_unref(frame.get());
                    int ret = avcodec_receive_frame(codecctx.get(), frame.get());
                    if (ret == 0 && frame->data[0]) {
                        if (hardware && frame->format == AV_PIX_FMT_D3D11){
                            if(!hardware_scale){
                                int ret = av_hwframe_transfer_data(sv_frame.get(), frame.get(), 0);
                                if (ret < 0) {
                                    spdlog::error("Error: av_hwframe_transfer_data failed: {}", ret);
                                    av_packet_unref(pkt.get());
                                    continue;
                                }
                                sws_scale(swsctx.get(), sv_frame->data, sv_frame->linesize,
                                        0, codecctx->height,
                                        rgb_frame->data, rgb_frame->linesize);
                                av_frame_unref(sv_frame.get());
                            }else{    
                                int ret = av_buffersrc_add_frame_flags(buffersrc_ctx, frame.get(), AV_BUFFERSRC_FLAG_KEEP_REF);
                                if (ret < 0) {
                                    context_logger->error("av_buffersrc_add_frame_flags failed: {}", ret);
                                    av_frame_unref(frame.get());
                                    av_packet_unref(pkt.get());
                                    continue;
                                }
                                av_frame_unref(frame.get());  // 送入后释放原始硬件帧引用
                                // 从 sink 取出处理后的帧（已经是 CPU 可读的 NV12，目标分辨率）
                                ret = av_buffersink_get_frame(buffersink_ctx, sv_frame.get());
                                if (ret < 0) {
                                    // EAGAIN 表示滤镜图暂时没有输出，继续读包
                                    av_frame_unref(sv_frame.get());
                                    av_packet_unref(pkt.get());
                                    continue;
                                }
                                sws_scale(swsctx.get(), sv_frame->data, sv_frame->linesize,
                                        0, sv_frame->height,
                                        rgb_frame->data, rgb_frame->linesize);
                                av_frame_unref(sv_frame.get());
                            }
                        }
                        else{
                            sws_scale(swsctx.get(),
                                frame->data, frame->linesize,
                                0, codecctx->height,
                                rgb_frame->data, rgb_frame->linesize);
                        }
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
                av_frame_unref(frame.get());
                av_frame_unref(sv_frame.get());
                av_seek_frame(ctx.get(), video_stream_id, 0, AVSEEK_FLAG_BACKWARD);
                avcodec_flush_buffers(codecctx.get());
                return;
            }
            *target = rgb_frame->data[0];
        }
    };
}