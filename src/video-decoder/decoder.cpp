#include "decoder.hpp"

#include "decode_context.hpp"
#include "vd_def.hpp"
#include <cstdint>
#include <iostream>
#include <libavutil/mem.h>
#include <memory>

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
}
namespace VideoDecoder {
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
    // result must be nullptr
    int decode(std::string path,int screenWid,int screenHig,double &delay,std::unique_ptr<DecoderContext> &result){
        std::clog << "Loading Video " << path << std::endl;
        // Initializing Environment Info
        SP_AVFormatContext ctx{nullptr};
        {
            AVFormatContext *raw = nullptr;
            if(avformat_open_input(&raw, path.c_str(), nullptr, nullptr)<0){
                std::cerr << "Error while calling avformat_open_input() to path " << path << std::endl;
                return -1;
            }
            ctx.reset(raw);
        }
        std::clog << "Opened Video file : " << path << std::endl;
        if(avformat_find_stream_info(ctx.get(), nullptr)<0){
            std::cerr << "Error while calling avformat_find_stream_info() to path " << path << std::endl;
            return -1;
        }
        std::clog << "Found Stream Info" << std::endl;
        int video_stream_id = -1;
        for(int i=0;i<ctx->nb_streams;i++){
            if(ctx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO){
                video_stream_id = i;
                break;
            }
        }
        if(video_stream_id == -1){
            std::cerr << "Error file (at path " << path << ") has no video stream" << std::endl;
            return -1;
        }
        SP_AVCodecContext codecctx{nullptr};
        AVCodecParameters* codecpar = ctx->streams[video_stream_id]->codecpar;
        const AVCodec *codec = avcodec_find_decoder(codecpar->codec_id);
        if(!codec){
            std::cerr << "Error while calling avcodec_find_decoder() to path " << path << std::endl;
            return -1;
        }
        {
            AVCodecContext *raw = avcodec_alloc_context3(codec);
            if(!raw){
                std::cerr << "Error while calling avcodec_alloc_context3() to path " << path << std::endl;
                return -1;
            }
            codecctx.reset(raw);
        }
        std::clog << "Allocated Codec Context" << std::endl;
        if(avcodec_parameters_to_context(codecctx.get(), codecpar) < 0){
            std::cerr << "Error while calling avcodec_parameters_to_context() to path " << path << std::endl;
            return -1;
        }
        if(avcodec_open2(codecctx.get(), codec, nullptr) < 0){
            std::cerr << "Error while calling avcodec_open2() to path " << path << std::endl;
            return -1;
        }
        std::clog << "Opened Codec" << std::endl;
        double frame_delay = 1.0;
        if (ctx->streams[video_stream_id]->avg_frame_rate.den != 0) {
            frame_delay = (double)ctx->streams[video_stream_id]->avg_frame_rate.den /
                ctx->streams[video_stream_id]->avg_frame_rate.num;
        }
        delay = frame_delay;
        int width = codecctx->width;
        int height = codecctx->height;
        if (width % 2 != 0) width++;
        if (height % 2 != 0) height++;
        std::clog << "File at " << path << " has properties : " << std::endl;
        std::clog << "\tResolution " << width << "x" << height << std::endl;
        std::clog << "\tFrame Delay : " << frame_delay << std::endl;
        SP_SwsContext swsctx{nullptr};
        {
            SwsContext *raw = sws_getContext(
                width,height,codecctx->pix_fmt,
                screenWid,screenHig,AV_PIX_FMT_RGB24,
                SWS_BICUBIC,nullptr,nullptr,nullptr);
            if(!raw){
                std::cerr << "Error while calling sws_getContext() to path " << path << std::endl;
                return -1;
            }
            swsctx.reset(raw);
        }
        std::clog << "Created Scaling Context" << std::endl;
        SP_AVFrame frame{av_frame_alloc()};
        if(!frame.get()){
            std::cerr << "Error while allocating frame to path " << path << std::endl;
            return -1;
        }
        SP_AVFrame rgb_frame{av_frame_alloc()};
        if(!rgb_frame.get()){
            std::cerr << "Error while allocating rgb frame to path " << path << std::endl;
            return -1;
        }
        int num_bytes = av_image_get_buffer_size(AV_PIX_FMT_RGB24,screenWid,screenHig,1);
        if(num_bytes < 0){
            std::cerr << "Error while calculating buffer size to path " << path << std::endl;
            return -1;
        }
        SP_AVBuffer buffer{(uint8_t*)av_malloc(num_bytes)};
        if(!buffer.get()){
            std::cerr << "Error while allocating buffer to path " << path << std::endl;
            return -1;
        }
        if(av_image_fill_arrays(rgb_frame->data, rgb_frame->linesize, buffer.get(), AV_PIX_FMT_RGB24, screenWid, screenHig, 1) < 0){
            std::cerr << "Error while filling rgb image arrays to buffer to path " << path << std::endl;
            return -1;
        }
        std::clog << "Finished initializing for loading video " << std::endl;
        // Receiving Data
        SP_AVPacketPtr pkt{av_packet_alloc()};
        if(!pkt.get()){
            std::cerr << "Error while allocating avpacket" << std::endl;
            return -1;
        }
        result.reset(new DecoderContext(
            ctx,codecctx,swsctx,frame,rgb_frame,pkt,buffer,video_stream_id,num_bytes
        ));
        std::clog << "Video " << path << " Loaded" << std::endl;
        return 5;
    }
}