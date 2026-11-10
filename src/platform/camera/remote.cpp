/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#include "remote.h" // IWYU pragma: keep

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <mutex>

extern "C"
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wold-style-cast"
#include <libavformat/avformat.h>
#include <libavutil/parseutils.h>
#pragma GCC diagnostic pop
}

namespace {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wold-style-cast"
constexpr int avErrorEof = AVERROR_EOF;
#pragma GCC diagnostic pop
constexpr int ioBufferSize = 64 * 1024;
constexpr auto openTimeout = std::chrono::seconds{5};
constexpr auto frameTimeout = std::chrono::seconds{2};

struct RemoteCameraState
{
    std::mutex mutex;
    std::condition_variable cv;
    remote::Backend* backend = nullptr;
    QByteArray pendingFrame;
    bool active = false;
    bool failed = false;
    bool closing = false;
};

RemoteCameraState& cameraState()
{
    static RemoteCameraState state;
    return state;
}

struct FrameReader
{
    QByteArray current;
    qsizetype offset = 0;
};

int readPacket(void* opaque, uint8_t* buf, int bufSize)
{
    auto& reader = *static_cast<FrameReader*>(opaque);
    auto& state = cameraState();

    while (reader.offset >= reader.current.size()) {
        std::unique_lock<std::mutex> lock{state.mutex};
        const bool ready = state.cv.wait_for(lock, frameTimeout, [&state] {
            return !state.pendingFrame.isEmpty() || state.closing || state.failed;
        });
        if (state.closing || state.failed) {
            return avErrorEof;
        }
        if (!ready || state.pendingFrame.isEmpty()) {
            return AVERROR(EIO);
        }
        reader.current = std::move(state.pendingFrame);
        state.pendingFrame.clear();
        reader.offset = 0;
    }

    const qsizetype remaining = reader.current.size() - reader.offset;
    const auto len = static_cast<int>(std::min<qsizetype>(bufSize, remaining));
    std::memcpy(buf, reader.current.constData() + reader.offset, static_cast<size_t>(len));
    reader.offset += len;
    return len;
}

void freeIo(AVIOContext* io)
{
    if (io != nullptr) {
        delete static_cast<FrameReader*>(io->opaque);
        av_freep(&io->buffer);
        avio_context_free(&io);
    }

    auto& state = cameraState();
    remote::Backend* backend = nullptr;
    {
        const std::scoped_lock<std::mutex> lock{state.mutex};
        state.active = false;
        state.closing = true;
        state.pendingFrame.clear();
        backend = state.backend;
    }
    state.cv.notify_all();
    if (backend != nullptr) {
        backend->closeCamera();
    }
}
} // namespace

namespace remote {
Backend::~Backend() = default;

void setBackend(Backend* backend)
{
    auto& state = cameraState();
    {
        const std::scoped_lock<std::mutex> lock{state.mutex};
        state.backend = backend;
        if (backend == nullptr) {
            state.closing = true;
            state.active = false;
            state.pendingFrame.clear();
        }
    }
    state.cv.notify_all();
}

bool isActive()
{
    auto& state = cameraState();
    const std::scoped_lock<std::mutex> lock{state.mutex};
    return state.backend != nullptr;
}

void pushFrame(const QByteArray& jpeg)
{
    if (jpeg.isEmpty()) {
        return;
    }
    auto& state = cameraState();
    {
        const std::scoped_lock<std::mutex> lock{state.mutex};
        if (!state.active || state.closing) {
            return;
        }
        state.pendingFrame = jpeg;
    }
    state.cv.notify_one();
}

void failOpen()
{
    auto& state = cameraState();
    {
        const std::scoped_lock<std::mutex> lock{state.mutex};
        state.failed = true;
    }
    state.cv.notify_all();
}

QVector<QPair<QString, QString>> getDeviceList()
{
    auto& state = cameraState();
    Backend* backend = nullptr;
    {
        const std::scoped_lock<std::mutex> lock{state.mutex};
        backend = state.backend;
    }
    return backend != nullptr ? backend->getDeviceList() : QVector<QPair<QString, QString>>{};
}

QVector<VideoMode> getDeviceModes(const QString& devName)
{
    auto& state = cameraState();
    Backend* backend = nullptr;
    {
        const std::scoped_lock<std::mutex> lock{state.mutex};
        backend = state.backend;
    }
    return backend != nullptr ? backend->getDeviceModes(devName) : QVector<VideoMode>{};
}

AVFormatContext* openCamera(const QString& devName, AVDictionary** options)
{
    const AVDictionaryEntry* framerate = av_dict_get(*options, "framerate", nullptr, 0);
    double fps = 15.0;
    if (framerate != nullptr) {
        bool ok = false;
        const double parsed = QString::fromUtf8(framerate->value).toDouble(&ok);
        if (ok && parsed > 0.0) {
            fps = parsed;
        }
    }
    int width = 0;
    int height = 0;
    const AVDictionaryEntry* videoSize = av_dict_get(*options, "video_size", nullptr, 0);
    if (videoSize != nullptr && av_parse_video_size(&width, &height, videoSize->value) < 0) {
        width = 0;
        height = 0;
    }
    // The MJPEG demuxer does not accept video_size.
    av_dict_set(options, "video_size", nullptr, 0);

    auto& state = cameraState();
    Backend* backend = nullptr;
    {
        const std::scoped_lock<std::mutex> lock{state.mutex};
        backend = state.backend;
        if (backend == nullptr) {
            return nullptr;
        }
        state.pendingFrame.clear();
        state.active = true;
        state.failed = false;
        state.closing = false;
    }

    if (!backend->openCamera(devName, width, height, fps)) {
        const std::scoped_lock<std::mutex> lock{state.mutex};
        state.active = false;
        return nullptr;
    }

    {
        std::unique_lock<std::mutex> lock{state.mutex};
        const bool gotFrame = state.cv.wait_for(lock, openTimeout, [&state] {
            return !state.pendingFrame.isEmpty() || state.failed || state.closing;
        });
        if (!gotFrame || state.pendingFrame.isEmpty() || state.failed || state.closing) {
            state.active = false;
            state.closing = true;
            lock.unlock();
            backend->closeCamera();
            return nullptr;
        }
    }

    auto* const reader = new FrameReader{};
    auto* const buffer = static_cast<unsigned char*>(av_malloc(ioBufferSize));
    AVIOContext* io =
        avio_alloc_context(buffer, ioBufferSize, 0, reader, readPacket, nullptr, nullptr);
    AVFormatContext* context = avformat_alloc_context();
    context->pb = io;
    if (avformat_open_input(&context, nullptr, av_find_input_format("mjpeg"), options) < 0) {
        freeIo(io);
        return nullptr;
    }
    return context;
}

void closeCamera(AVFormatContext** context)
{
    {
        auto& state = cameraState();
        const std::scoped_lock<std::mutex> lock{state.mutex};
        state.closing = true;
        state.active = false;
    }
    cameraState().cv.notify_all();

    AVIOContext* io = (*context)->pb;
    avformat_close_input(context);
    freeIo(io);
}
} // namespace remote
