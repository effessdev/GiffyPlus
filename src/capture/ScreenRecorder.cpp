#include "capture/ScreenRecorder.h"
#include "app/Settings.h"

extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
#include <libavutil/opt.h>
}

#include <filesystem>
#include <ctime>
#include <cstdio>

namespace fs = std::filesystem;

namespace ve {

ScreenRecorder::ScreenRecorder() : capture_(createScreenCapture()) {}
ScreenRecorder::~ScreenRecorder() {
    if (state_.load() == RecorderState::Recording) stop();
}

static std::string makeRecordingPath() {
    auto& folderOpt = Settings::instance().recordingFolder();
    fs::path dir = folderOpt ? fs::path(*folderOpt) : fs::temp_directory_path();
    std::error_code ec;
    fs::create_directories(dir, ec);

    std::time_t now = std::time(nullptr);
    std::tm tmv{};
#if defined(_WIN32)
    localtime_s(&tmv, &now);
#else
    localtime_r(&now, &tmv);
#endif
    char buf[64];
    std::strftime(buf, sizeof(buf), "recording_%Y%m%d_%H%M%S.mp4", &tmv);
    return (dir / buf).string();
}

bool ScreenRecorder::start(double fps) {
    if (!canRecord()) return false;
    if (state_.load() == RecorderState::Recording) return false;

    if (!capture_->start()) return false;

    outputPath_ = makeRecordingPath();
    stopRequested_ = false;
    state_ = RecorderState::Recording;
    startTime_ = std::chrono::steady_clock::now();

    thread_ = std::thread([this, fps]() { captureLoop(fps); });
    return true;
}

double ScreenRecorder::elapsedSec() const {
    if (state_.load() != RecorderState::Recording) return 0.0;
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - startTime_).count();
}

std::optional<std::string> ScreenRecorder::stop() {
    if (state_.load() != RecorderState::Recording) return std::nullopt;
    stopRequested_ = true;
    if (thread_.joinable()) thread_.join();
    capture_->stop();
    state_ = RecorderState::Stopped;
    return outputPath_;
}

void ScreenRecorder::discard(const std::string& path) {
    std::error_code ec;
    fs::remove(path, ec);
}

void ScreenRecorder::captureLoop(double fps) {
    std::vector<uint8_t> frame;
    int w = 0, h = 0;
    if (!capture_->grabFrame(frame, w, h) || w <= 0 || h <= 0) {
        return; // couldn't even get a first frame - bail, file stays empty/absent
    }
    w -= w % 2;
    h -= h % 2;

    AVFormatContext* fmt = nullptr;
    avformat_alloc_output_context2(&fmt, nullptr, "mp4", outputPath_.c_str());
    if (!fmt) return;

    const AVCodec* codec = avcodec_find_encoder_by_name("libx264");
    if (!codec) codec = avcodec_find_encoder(AV_CODEC_ID_H264);
    if (!codec) { avformat_free_context(fmt); return; }

    AVStream* stream = avformat_new_stream(fmt, nullptr);
    AVCodecContext* enc = avcodec_alloc_context3(codec);
    enc->width = w;
    enc->height = h;
    enc->time_base = AVRational{1, static_cast<int>(fps)};
    enc->framerate = AVRational{static_cast<int>(fps), 1};
    enc->pix_fmt = AV_PIX_FMT_YUV420P;
    enc->gop_size = static_cast<int>(fps) * 2;
    if (fmt->oformat->flags & AVFMT_GLOBALHEADER) enc->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;

    AVDictionary* opts = nullptr;
    av_dict_set(&opts, "preset", "ultrafast", 0); // real-time capture, not final quality
    av_dict_set(&opts, "crf", "20", 0);
    if (avcodec_open2(enc, codec, &opts) < 0) {
        av_dict_free(&opts);
        avcodec_free_context(&enc);
        avformat_free_context(fmt);
        return;
    }
    av_dict_free(&opts);

    avcodec_parameters_from_context(stream->codecpar, enc);
    stream->time_base = enc->time_base;

    if (!(fmt->oformat->flags & AVFMT_NOFILE)) {
        if (avio_open(&fmt->pb, outputPath_.c_str(), AVIO_FLAG_WRITE) < 0) {
            avcodec_free_context(&enc);
            avformat_free_context(fmt);
            return;
        }
    }
    if (avformat_write_header(fmt, nullptr) < 0) {
        avcodec_free_context(&enc);
        if (!(fmt->oformat->flags & AVFMT_NOFILE)) avio_closep(&fmt->pb);
        avformat_free_context(fmt);
        return;
    }

    SwsContext* sws = sws_getContext(w, h, AV_PIX_FMT_RGBA, w, h, AV_PIX_FMT_YUV420P,
                                      SWS_FAST_BILINEAR, nullptr, nullptr, nullptr);
    AVFrame* avframe = av_frame_alloc();
    avframe->format = AV_PIX_FMT_YUV420P;
    avframe->width = w;
    avframe->height = h;
    av_frame_get_buffer(avframe, 0);
    AVPacket* packet = av_packet_alloc();

    auto encodeFrame = [&](AVFrame* f) {
        if (avcodec_send_frame(enc, f) < 0) return;
        while (avcodec_receive_packet(enc, packet) == 0) {
            av_packet_rescale_ts(packet, enc->time_base, stream->time_base);
            packet->stream_index = stream->index;
            av_interleaved_write_frame(fmt, packet);
            av_packet_unref(packet);
        }
    };

    int64_t pts = 0;
    auto nextFrameDue = std::chrono::steady_clock::now();
    const auto frameInterval = std::chrono::duration<double>(1.0 / fps);

    while (!stopRequested_.load()) {
        std::this_thread::sleep_until(nextFrameDue);
        nextFrameDue += std::chrono::duration_cast<std::chrono::steady_clock::duration>(frameInterval);

        if (!capture_->grabFrame(frame, w, h)) continue;

        const uint8_t* srcData[4] = { frame.data(), nullptr, nullptr, nullptr };
        int srcLinesize[4] = { w * 4, 0, 0, 0 };
        av_frame_make_writable(avframe);
        sws_scale(sws, srcData, srcLinesize, 0, h, avframe->data, avframe->linesize);
        avframe->pts = pts++;
        encodeFrame(avframe);
    }

    encodeFrame(nullptr); // flush
    av_write_trailer(fmt);

    sws_freeContext(sws);
    av_frame_free(&avframe);
    av_packet_free(&packet);
    avcodec_free_context(&enc);
    if (!(fmt->oformat->flags & AVFMT_NOFILE)) avio_closep(&fmt->pb);
    avformat_free_context(fmt);
}

} // namespace ve
