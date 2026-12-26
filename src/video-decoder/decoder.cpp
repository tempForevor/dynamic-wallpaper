#include "decoder.hpp"

#include "center_logger.hpp"
#include "decode_context.hpp"
#include "vd_def.hpp"
#include <cstdint>
// #include <iostream>
#include <memory>
#include <spdlog/spdlog.h>

extern "C" {
    #include <libavcodec/avcodec.h>
    #include <libavcodec/codec.h>
    #include <libavformat/avformat.h>
    #include <libavutil/avutil.h>
    #include <libavcodec/packet.h>
    #include <libavutil/frame.h>
    #include <libavutil/imgutils.h>
    #include <libavutil/pixfmt.h>
    #include <libswscale/swscale.h>
    #include <libavutil/buffer.h>
    #include <libavutil/log.h>
    #include <libavutil/mem.h>
}
namespace VideoDecoder {
    static auto logger = CenterLogger::getLogger("VideoDecoder");

    // Since functions from 'c' has coding problems,
    // So we choose to return true permantally. XD
    // As ffmpeg will do the checks for us. XD
    bool file_exist(std::string path){
        return true;
        FILE* testFile = nullptr;
        errno_t err = fopen_s(&testFile, path.c_str(), "rb");
        if (err != 0 || !testFile) {
            fclose(testFile);
            return false;
        }
        fclose(testFile);
        return true;
    }
    AVPixelFormat get_hw_format(AVCodecContext* ctx, const enum AVPixelFormat* pix_fmts) {
        for (const AVPixelFormat* p = pix_fmts; *p != -1; p++) {
            if (*p == AV_PIX_FMT_D3D11) {
                return *p;
            }
        }
        return AV_PIX_FMT_NONE;
    }
    // result must be nullptr
    int decode(std::string path,int screenWid,int screenHig,double &delay,std::unique_ptr<DecoderContext> &result){
        bool hardware = false;
        
        logger->info("Loading Video {}",path);
        // Initializing Environment Info
        SP_AVFormatContext ctx{nullptr};
        {
            AVFormatContext *raw = nullptr;
            if(avformat_open_input(&raw, path.c_str(), nullptr, nullptr)<0){
                logger->error("Error while calling avformat_open_input() to path {}",path);
                return -1;
            }
            ctx.reset(raw);
        }
        if(avformat_find_stream_info(ctx.get(), nullptr)<0){
            logger->error("Error while calling avformat_find_stream_info() to path {}",path);
            return -1;
        }
        int video_stream_id = -1;
        for(int i=0;i<ctx->nb_streams;i++){
            if(ctx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO){
                video_stream_id = i;
                break;
            }
        }
        if(video_stream_id == -1){
            logger->error("Error file (at path {}) has no video stream",path);
            return -1;
        }
        SP_AVCodecContext codecctx{nullptr};
        AVCodecParameters* codecpar = ctx->streams[video_stream_id]->codecpar;
        const AVCodec *codec = avcodec_find_decoder(codecpar->codec_id);
        if(!codec){
            logger->error("Error while calling avcodec_find_decoder() to path {}",path);
            return -1;
        }
        {
            AVCodecContext *raw = avcodec_alloc_context3(codec);
            if(!raw){
                logger->error("Error while calling avcodec_alloc_context3() to path {}",path);
                return -1;
            }
            codecctx.reset(raw);
        }
        
        SP_AVFilterGraph filter_graph{nullptr};
        AVFilterContext* buffersrc_ctx = nullptr;
        AVFilterContext* buffersink_ctx = nullptr;
        
        AVBufferRef* hw_device_ctx{nullptr};
        if(enable_hardware){
            if(av_hwdevice_ctx_create(&hw_device_ctx, AV_HWDEVICE_TYPE_D3D11VA, nullptr, nullptr, 0) < 0){
                logger->error("D3D11VA device creation failed, fallback to software");
            }else{
                hardware = true;
                codecctx->hw_device_ctx = av_buffer_ref(hw_device_ctx);
                codecctx->get_format = get_hw_format;
            }
        }

        if(avcodec_parameters_to_context(codecctx.get(), codecpar) < 0){
            logger->error("Error while calling avcodec_parameters_to_context() to path {}",path);
            return -1;
        }

        bool overwrite_scale = false;
        if(hardware)do{
            AVBufferRef* hw_frames_ref = av_hwframe_ctx_alloc(hw_device_ctx);
            if(hw_frames_ref == NULL){
                logger->error("D3D11VA hwframe creation failed, fallback to normal scale.");
                break;
            }
            AVHWFramesContext* frames_ctx = (AVHWFramesContext*)hw_frames_ref->data;
            frames_ctx->format = AV_PIX_FMT_D3D11;
            frames_ctx->sw_format = AV_PIX_FMT_NV12;  // D3D11VA 通常用 NV12
            frames_ctx->width = screenWid;   // 目标宽度（半分辨率）
            frames_ctx->height = screenHig;  // 目标高度
            frames_ctx->initial_pool_size = 20; // 表面池大小，按需调整
            // 3. 初始化 frames_ctx
            if(av_hwframe_ctx_init(hw_frames_ref) < 0){
                logger->error("D3D11VA hwframe ctx creation failed, fallback to normal scale.");
                av_buffer_unref(&hw_frames_ref);
                break;
            }
            // 4. 赋给 codecctx
            codecctx->hw_frames_ctx = av_buffer_ref(hw_frames_ref);
            av_buffer_unref(&hw_frames_ref);
            overwrite_scale = true;
        }while(0);
        av_buffer_unref(&hw_device_ctx);

        if(avcodec_open2(codecctx.get(), codec, nullptr) < 0){
            logger->error("Error while calling avcodec_open2() to path {}",path);
            return -1;
        }
        double frame_delay = 1.0;
        if (ctx->streams[video_stream_id]->avg_frame_rate.den != 0) {
            frame_delay = (double)ctx->streams[video_stream_id]->avg_frame_rate.den /
                ctx->streams[video_stream_id]->avg_frame_rate.num;
        }
        delay = frame_delay;
        int width = codecctx->width;
        int height = codecctx->height;
        if(overwrite_scale){
            width = screenWid;
            height = screenHig;
        }

        if (width % 2 != 0) width++;
        if (height % 2 != 0) height++;
        // std::clog << "File at " << path << " has properties : " << std::endl;
        // std::clog << "\tResolution " << width << "x" << height << std::endl;
        // std::clog << "\tFrame Delay : " << frame_delay << std::endl;
        av_dump_format(ctx.get(),0,path.c_str(),0);

        if(hardware&&enable_hardware_scale){
            // 构建滤镜图
            filter_graph.reset(avfilter_graph_alloc());
            if (!filter_graph){
                logger->error("Cannot alloc hardware filter graph");
                return -1;
            }
            // 1. 创建 buffer source，参数来自解码器
            const AVFilter* buffersrc = avfilter_get_by_name("buffer");
            char args[512];
            snprintf(args, sizeof(args),
                "video_size=%dx%d:pix_fmt=%d:time_base=%d/%d:pixel_aspect=%d/%d",
                codecctx->width, codecctx->height, AV_PIX_FMT_D3D11,
                ctx->streams[video_stream_id]->time_base.num, ctx->streams[video_stream_id]->time_base.den,
                codecctx->sample_aspect_ratio.num, codecctx->sample_aspect_ratio.den);
            int ret = avfilter_graph_create_filter(&buffersrc_ctx, buffersrc, "in",
                args, nullptr, filter_graph.get());
            if (ret < 0) {
                logger->error("Cannot create hardware graph filter buffer source");
                return -1;
            }
            // 2. 创建 buffer sink
            const AVFilter* buffersink = avfilter_get_by_name("buffersink");
            ret = avfilter_graph_create_filter(&buffersink_ctx, buffersink, "out",
                nullptr, nullptr, filter_graph.get());
            if (ret < 0) {
                logger->error("Cannot create hardware graph filter buffer sink");
                return -1;
            }
            // 3. 构建滤镜链描述字符串
            // 目标分辨率用 monitorInfo.width/height
            char filter_desc[256];
            snprintf(filter_desc, sizeof(filter_desc),
                "scale_d3d11=w=%d:h=%d:format=nv12,hwdownload,format=nv12",
                screenWid, screenHig);
            // 4. 解析并连接滤镜链
            AVFilterInOut* raw_outputs = avfilter_inout_alloc();
            AVFilterInOut* raw_inputs = avfilter_inout_alloc();
            SP_AVFilterInOut outputs{raw_outputs};
            SP_AVFilterInOut inputs{raw_inputs};
            outputs->name = av_strdup("in");
            outputs->filter_ctx = buffersrc_ctx;
            outputs->pad_idx = 0;
            outputs->next = nullptr;
            inputs->name = av_strdup("out");
            inputs->filter_ctx = buffersink_ctx;
            inputs->pad_idx = 0;
            inputs->next = nullptr;
            ret = avfilter_graph_parse_ptr(filter_graph.get(), filter_desc,
                &raw_inputs, &raw_outputs, nullptr);
            if (ret < 0) {
                logger->error("Cannot parse hardware graph filter ptr");
                return -1;
            }
            // 5. 配置滤镜图
            ret = avfilter_graph_config(filter_graph.get(), nullptr);
            if (ret < 0) {
                logger->error("Cannot config hardware graph filter");
                return -1;
            }
        }

        SP_SwsContext swsctx{nullptr};
        {
            SwsContext *raw = sws_getContext(
                width,height,hardware?AV_PIX_FMT_NV12:codecctx->pix_fmt,
                screenWid,screenHig,AV_PIX_FMT_RGB24,
                SWS_FAST_BILINEAR,nullptr,nullptr,nullptr);
            if(!raw){
                logger->error("Error while calling sws_getContext() to path {}",path);
                return -1;
            }
            swsctx.reset(raw);
        }
        SP_AVFrame frame{av_frame_alloc()};
        if(!frame.get()){
            logger->error("Error while allocating frame to path {}",path);
            return -1;
        }
        SP_AVFrame rgb_frame{av_frame_alloc()};
        if(!rgb_frame.get()){
            logger->error("Error while allocating rgb frame to path {}",path);
            return -1;
        }
        SP_AVFrame sv_frame{av_frame_alloc()};// For hardware
        if(!sv_frame.get()){
            logger->error("[hardware]Error while allocating sv frame to path {}",path);
            return -1;
        }
        int num_bytes = av_image_get_buffer_size(AV_PIX_FMT_RGB24,screenWid,screenHig,1);
        if(num_bytes < 0){
            logger->error("Error while calculating buffer size to path {}",path);
            return -1;
        }
        SP_AVBuffer buffer{(uint8_t*)av_malloc(num_bytes)};
        if(!buffer.get()){
            logger->error("Error while allocating buffer to path {}",path);
            return -1;
        }
        if(av_image_fill_arrays(rgb_frame->data, rgb_frame->linesize, buffer.get(), AV_PIX_FMT_RGB24, screenWid, screenHig, 1) < 0){
            logger->error("Error while filling rgb image arrays to buffer to path {}",path);
            return -1;
        }
        logger->info("Finished initializing for loading video {}",path);
        // Receiving Data
        SP_AVPacketPtr pkt{av_packet_alloc()};
        if(!pkt.get()){
            logger->error("Error while allocating avpacket");
            return -1;
        }
        if(hardware){
            result.reset(new HardwareDecoderContext(
                hardware,enable_hardware_scale,
                ctx,codecctx,swsctx,
                frame,rgb_frame,sv_frame,
                pkt,buffer,
                filter_graph,buffersrc_ctx,buffersink_ctx,
                video_stream_id,num_bytes
            ));
        }else{
            result.reset(new SoftwareDecoderContext(
                hardware,
                ctx,codecctx,swsctx,
                frame,rgb_frame,
                pkt,buffer,
                video_stream_id,num_bytes
            ));
        }
        logger->info("Video {} Loaded",path);
        return 5;
    }
}