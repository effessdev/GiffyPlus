#include "media/MediaSource.h"

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libavutil/imgutils.h>
}

#include <algorithm>
#include <cstring>

namespace ve {

MediaSource::MediaSource(std::string path) : path_(std::move(path)) {
    openFile();
}

MediaSource::~MediaSource() {
    closeFile();
}

bool MediaSource::openFile() {
    if (avformat_open_input(&formatCtx_, path_.c_str(), nullptr, nullptr) < 0) {
        formatCtx_ = nullptr;
        return false;
    }
    if (avformat_find_stream_info(formatCtx_, nullptr) < 0) {
        closeFile();
        return false;
    }

    for (unsigned i = 0; i < formatCtx_->nb_streams; ++i) {
        if (formatCtx_->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            videoStreamIndex_ = static_cast<int>(i);
            break;
        }
    }
    if (videoStreamIndex_ < 0) {
        closeFile();
        return false;
    }

    AVStream* stream = formatCtx_->streams[videoStreamIndex_];
    const AVCodec* decoder = avcodec_find_decoder(stream->codecpar->codec_id);
    if (!decoder) {
        closeFile();
        return false;
    }

    codecCtx_ = avcodec_alloc_context3(decoder);
    avcodec_parameters_to_context(codecCtx_, stream->codecpar);
    if (avcodec_open2(codecCtx_, decoder, nullptr) < 0) {
        closeFile();
        return false;
    }

    nativeWidth_ = codecCtx_->width;
    nativeHeight_ = codecCtx_->height;

    if (formatCtx_->duration > 0) {
        durationSec_ = static_cast<double>(formatCtx_->duration) / AV_TIME_BASE;
    } else if (stream->duration > 0) {
        durationSec_ = stream->duration * av_q2d(stream->time_base);
    }

    AVRational fr = stream->avg_frame_rate.num ? stream->avg_frame_rate : stream->r_frame_rate;
    if (fr.num > 0 && fr.den > 0) frameRate_ = av_q2d(fr);

    return true;
}

void MediaSource::closeFile() {
    if (swsCtx_) { sws_freeContext(swsCtx_); swsCtx_ = nullptr; }
    if (codecCtx_) { avcodec_free_context(&codecCtx_); codecCtx_ = nullptr; }
    if (formatCtx_) { avformat_close_input(&formatCtx_); formatCtx_ = nullptr; }
    videoStreamIndex_ = -1;
}

bool MediaSource::getFrameAtSec(double timeSec, int maxDecodeWidth, DecodedFrame& out) {
    std::lock_guard<std::mutex> lock(decodeMutex_);
    if (!isOpen()) return false;

    AVStream* stream = formatCtx_->streams[videoStreamIndex_];
    int64_t ts = static_cast<int64_t>(timeSec / av_q2d(stream->time_base));

    // Seek backward to the nearest keyframe at/before the target, then
    // decode forward until we reach it - standard accurate-seek pattern.
    avcodec_flush_buffers(codecCtx_);
    if (av_seek_frame(formatCtx_, videoStreamIndex_, ts, AVSEEK_FLAG_BACKWARD) < 0) {
        return false;
    }

    AVPacket* packet = av_packet_alloc();
    AVFrame* frame = av_frame_alloc();
    bool got = false;

    while (av_read_frame(formatCtx_, packet) >= 0) {
        if (packet->stream_index != videoStreamIndex_) {
            av_packet_unref(packet);
            continue;
        }
        if (avcodec_send_packet(codecCtx_, packet) == 0) {
            while (avcodec_receive_frame(codecCtx_, frame) == 0) {
                double frameTime = frame->pts * av_q2d(stream->time_base);
                if (frameTime >= timeSec || frame->pts == AV_NOPTS_VALUE) {
                    int dstW = maxDecodeWidth > 0 && maxDecodeWidth < nativeWidth_
                                   ? maxDecodeWidth
                                   : nativeWidth_;
                    int dstH = maxDecodeWidth > 0 && maxDecodeWidth < nativeWidth_
                                   ? static_cast<int>(static_cast<double>(nativeHeight_) * dstW / nativeWidth_)
                                   : nativeHeight_;
                    dstH = std::max(1, dstH - (dstH % 2)); // keep even for yuv420

                    swsCtx_ = sws_getCachedContext(
                        swsCtx_, frame->width, frame->height,
                        static_cast<AVPixelFormat>(frame->format),
                        dstW, dstH, AV_PIX_FMT_RGBA,
                        SWS_BILINEAR, nullptr, nullptr, nullptr);

                    out.width = dstW;
                    out.height = dstH;
                    out.rgba.assign(static_cast<size_t>(dstW) * dstH * 4, 0);
                    uint8_t* dstData[4] = { out.rgba.data(), nullptr, nullptr, nullptr };
                    int dstLinesize[4] = { dstW * 4, 0, 0, 0 };

                    sws_scale(swsCtx_, frame->data, frame->linesize, 0, frame->height,
                              dstData, dstLinesize);

                    out.presentedTimeSec = frameTime;
                    got = true;
                    break;
                }
            }
        }
        av_packet_unref(packet);
        if (got) break;
    }

    av_frame_free(&frame);
    av_packet_free(&packet);
    return got;
}

// --- MediaSourceCache --------------------------------------------------

MediaSourceCache& MediaSourceCache::instance() {
    static MediaSourceCache c;
    return c;
}

std::shared_ptr<MediaSource> MediaSourceCache::get(const std::string& path) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& s : sources_) {
        if (s->path() == path) return s;
    }
    auto src = std::make_shared<MediaSource>(path);
    sources_.push_back(src);
    return src;
}

void MediaSourceCache::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    sources_.clear();
}

} // namespace ve
