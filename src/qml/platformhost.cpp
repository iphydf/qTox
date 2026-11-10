/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#include "platformhost.h"

#include "callaudio.h"

#include "audio/audio.h"
#include "audio/iaudiosettings.h"
#include "src/model/notificationdata.h"
#include "src/video/cameradevice.h"
#include "src/video/framerotation.h"
#include "src/video/videoframe.h"
#include "src/video/videomode.h"

#include <QBuffer>
#include <QDebug>
#include <QHostAddress>
#include <QHostInfo>
#include <QImage>
#include <QMetaObject>
#include <QRemoteObjectHostBase>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <tuple>
#include <utility>

extern "C"
{
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wold-style-cast"
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#pragma GCC diagnostic pop
}

namespace {
/**
 * @brief Minimal in-memory IAudioSettings for the host audio backend.
 *
 * The real settings live in the Tox service process and are forwarded via
 * setAudioOutputVolume / setAudioInputGain / setAudioInputThreshold.
 */
class HostAudioSettings final : public IAudioSettings
{
public:
    QString getInDev() const override
    {
        return {};
    }
    void setInDev(const QString& deviceSpecifier) override
    {
        std::ignore = deviceSpecifier;
    }

    bool getAudioInDevEnabled() const override
    {
        return true;
    }
    void setAudioInDevEnabled(bool enabled) override
    {
        std::ignore = enabled;
    }

    QString getOutDev() const override
    {
        return {};
    }
    void setOutDev(const QString& deviceSpecifier) override
    {
        std::ignore = deviceSpecifier;
    }

    bool getAudioOutDevEnabled() const override
    {
        return true;
    }
    void setAudioOutDevEnabled(bool enabled) override
    {
        std::ignore = enabled;
    }

    qreal getAudioInGainDecibel() const override
    {
        return 0;
    }
    void setAudioInGainDecibel(qreal dB) override
    {
        std::ignore = dB;
    }

    qreal getAudioThreshold() const override
    {
        return 0;
    }
    void setAudioThreshold(qreal percent) override
    {
        std::ignore = percent;
    }

    int getOutVolume() const override
    {
        return 100;
    }
    int getOutVolumeMin() const override
    {
        return 0;
    }
    int getOutVolumeMax() const override
    {
        return 100;
    }
    void setOutVolume(int volume) override
    {
        std::ignore = volume;
    }

    int getAudioBitrate() const override
    {
        return 64;
    }
    void setAudioBitrate(int bitrate) override
    {
        std::ignore = bitrate;
    }

    bool getEnableTestSound() const override
    {
        return false;
    }
    void setEnableTestSound(bool newValue) override
    {
        std::ignore = newValue;
    }

    QMetaObject::Connection connectTo_inDevChanged(QObject* /*receiver*/,
                                                   Slot_inDevChanged /*slot*/) const override
    {
        return {};
    }
    QMetaObject::Connection
    connectTo_audioInDevEnabledChanged(QObject* /*receiver*/,
                                       Slot_audioInDevEnabledChanged /*slot*/) const override
    {
        return {};
    }
    QMetaObject::Connection connectTo_outDevChanged(QObject* /*receiver*/,
                                                    Slot_outDevChanged /*slot*/) const override
    {
        return {};
    }
    QMetaObject::Connection
    connectTo_audioOutDevEnabledChanged(QObject* /*receiver*/,
                                        Slot_audioOutDevEnabledChanged /*slot*/) const override
    {
        return {};
    }
    QMetaObject::Connection
    connectTo_audioInGainDecibelChanged(QObject* /*receiver*/,
                                        Slot_audioInGainDecibelChanged /*slot*/) const override
    {
        return {};
    }
    QMetaObject::Connection connectTo_audioThresholdChanged(QObject* /*receiver*/,
                                                            Slot_audioThresholdChanged /*slot*/) const override
    {
        return {};
    }
    QMetaObject::Connection connectTo_outVolumeChanged(QObject* /*receiver*/,
                                                       Slot_outVolumeChanged /*slot*/) const override
    {
        return {};
    }
    QMetaObject::Connection connectTo_audioBitrateChanged(QObject* /*receiver*/,
                                                          Slot_audioBitrateChanged /*slot*/) const override
    {
        return {};
    }
    QMetaObject::Connection connectTo_enableTestSoundChanged(QObject* /*receiver*/,
                                                             Slot_enableTestSoundChanged /*slot*/) const override
    {
        return {};
    }
};

std::optional<IAudioSink::Sound> parseSound(int value)
{
    switch (static_cast<IAudioSink::Sound>(value)) {
    case IAudioSink::Sound::NewMessage:
    case IAudioSink::Sound::Test:
    case IAudioSink::Sound::IncomingCall:
    case IAudioSink::Sound::OutgoingCall:
    case IAudioSink::Sound::CallEnd:
        return static_cast<IAudioSink::Sound>(value);
    }
    return std::nullopt;
}

INotifier::Actions parseActions(int value)
{
    switch (static_cast<INotifier::Actions>(value)) {
    case INotifier::Actions::None:
    case INotifier::Actions::Reply:
    case INotifier::Actions::AnswerOrDecline:
        return static_cast<INotifier::Actions>(value);
    }
    return INotifier::Actions::None;
}
} // namespace

PlatformHost::NotifierListener::NotifierListener(PlatformHost& host_)
    : host{host_}
{
}

PlatformHost::NotifierListener::~NotifierListener() = default;

void PlatformHost::NotifierListener::replied(const QString& tag, const QString& text)
{
    emit host.notificationReplied(tag, text);
}

void PlatformHost::NotifierListener::declined(const QString& tag)
{
    emit host.notificationDeclined(tag);
}

void PlatformHost::NotifierListener::opened()
{
    emit host.notificationOpened();
}

PlatformHost::PlatformHost(INotifier& notifier_, QRemoteObjectHostBase& host_, QObject* parent)
    : PlatformHostSimpleSource(parent)
    , notifier{notifier_}
    , host{host_}
    , audioSettings{std::make_unique<HostAudioSettings>()}
    , audio{Audio::makeAudio(*audioSettings)}
{
    notifier.setListener(&notifierListener);
    setAudioOutputReady(audio != nullptr && audio->isOutputReady());
    populateCameras();
    host.enableRemoting(this);
}

PlatformHost::~PlatformHost()
{
    closeCamera();
    host.disableRemoting(this);
    notifier.setListener(nullptr);
    audioSource.reset();
    audioSinks.clear();
    audio.reset();
}

void PlatformHost::populateCameras()
{
    QStringList devices;
    QStringList modes;
    for (const auto& [id, description] : CameraDevice::getDeviceList()) {
        if (id == CameraDevice::NONE) {
            continue;
        }
        devices.append(id);
        devices.append(description);
        for (const VideoMode& mode : CameraDevice::getVideoModes(id)) {
            modes.append(QStringLiteral("%1:%2x%3@%4")
                             .arg(id)
                             .arg(mode.width)
                             .arg(mode.height)
                             .arg(static_cast<double>(mode.fps)));
        }
    }
    setCameraDevices(devices);
    setCameraModes(modes);
}

void PlatformHost::showNotification(const QString& tag, const QString& title,
                                    const QString& message, const QByteArray& pngIcon, int actions)
{
    NotificationData data;
    data.title = title;
    data.message = message;
    if (!pngIcon.isEmpty()) {
        data.image.loadFromData(pngIcon, "PNG");
    }
    notifier.show(tag, data, parseActions(actions));
}

void PlatformHost::cancelNotification(const QString& tag)
{
    notifier.cancel(tag);
}

void PlatformHost::showStatus(const QString& status)
{
    notifier.showStatus(status);
}

void PlatformHost::setRecording(bool microphone, bool camera)
{
    notifier.setRecording(microphone, camera);
}

void PlatformHost::setInCall(bool inCall)
{
    CallAudio::setInCall(inCall);
}

void PlatformHost::setLoudspeaker(bool on)
{
    CallAudio::setLoudspeaker(on);
}

void PlatformHost::setAudioOutputVolume(double volume)
{
    if (audio != nullptr) {
        audio->setOutputVolume(volume);
    }
}

void PlatformHost::setAudioInputGain(double dB)
{
    if (audio != nullptr) {
        audio->setInputGain(dB);
    }
}

void PlatformHost::setAudioInputThreshold(double normalizedThreshold)
{
    if (audio != nullptr) {
        audio->setInputThreshold(normalizedThreshold);
    }
}

void PlatformHost::openAudioSink(int sinkId)
{
    if (audio == nullptr) {
        emit audioSinkInvalidated(sinkId);
        return;
    }
    auto sink = audio->makeSink();
    if (sink == nullptr) {
        emit audioSinkInvalidated(sinkId);
        return;
    }
    sink->connectTo_finishedPlaying(this, [this, sinkId] { emit audioSinkFinished(sinkId); });
    sink->connectTo_invalidated(this, [this, sinkId] {
        audioSinks.erase(sinkId);
        emit audioSinkInvalidated(sinkId);
    });
    audioSinks[sinkId] = std::move(sink);
}

void PlatformHost::closeAudioSink(int sinkId)
{
    audioSinks.erase(sinkId);
}

void PlatformHost::playAudioBuffer(int sinkId, const QByteArray& pcm, int samples, int channels,
                                   int sampleRate)
{
    const auto it = audioSinks.find(sinkId);
    if (it == audioSinks.end() || it->second == nullptr || samples <= 0 || channels <= 0
        || sampleRate <= 0) {
        return;
    }
    const qsizetype expectedBytes =
        static_cast<qsizetype>(samples) * channels * static_cast<qsizetype>(sizeof(int16_t));
    if (pcm.size() < expectedBytes) {
        return;
    }
    it->second->playAudioBuffer(reinterpret_cast<const int16_t*>(pcm.constData()), samples,
                                static_cast<unsigned>(channels), sampleRate);
}

void PlatformHost::playMono16Sound(int sinkId, int sound)
{
    const auto it = audioSinks.find(sinkId);
    const auto parsed = parseSound(sound);
    if (it == audioSinks.end() || it->second == nullptr || !parsed.has_value()) {
        return;
    }
    it->second->playMono16Sound(*parsed);
}

void PlatformHost::startAudioLoop(int sinkId)
{
    const auto it = audioSinks.find(sinkId);
    if (it != audioSinks.end() && it->second != nullptr) {
        it->second->startLoop();
    }
}

void PlatformHost::stopAudioLoop(int sinkId)
{
    const auto it = audioSinks.find(sinkId);
    if (it != audioSinks.end() && it->second != nullptr) {
        it->second->stopLoop();
    }
}

void PlatformHost::setAudioInputActive(bool active)
{
    if (!active) {
        audioSource.reset();
        return;
    }
    if (audioSource != nullptr || audio == nullptr) {
        return;
    }
    audioSource = audio->makeSource();
    if (audioSource == nullptr) {
        emit audioInputInvalidated();
        return;
    }
    connect(audioSource.get(), &IAudioSource::frameAvailable, this,
            [this](const QList<int16_t>& pcm, uint8_t channels, uint32_t sampleRate) {
                const auto bytes = pcm.size() * static_cast<qsizetype>(sizeof(int16_t));
                emit audioFrameAvailable({reinterpret_cast<const char*>(pcm.constData()), bytes},
                                         static_cast<int>(pcm.size() / channels), channels,
                                         static_cast<int>(sampleRate));
            });
    connect(
        audioSource.get(), &IAudioSource::volumeAvailable, this,
        [this](qreal value) {
            QMetaObject::invokeMethod(
                this, [this, value] { emit audioVolumeAvailable(value); }, Qt::QueuedConnection);
        },
        Qt::DirectConnection);
    connect(
        audioSource.get(), &IAudioSource::invalidated, this,
        [this] {
            audioSource.reset();
            emit audioInputInvalidated();
        },
        Qt::QueuedConnection);
}

void PlatformHost::openCamera(const QString& deviceName, int width, int height, double fps)
{
    closeCamera();
    cameraStop.store(false);
    cameraThread = std::thread(
        [this, deviceName, width, height, fps] { streamCamera(deviceName, width, height, fps); });
}

void PlatformHost::closeCamera()
{
    cameraStop.store(true);
    if (cameraThread.joinable()) {
        cameraThread.join();
    }
}

void PlatformHost::streamCamera(const QString& deviceName, int width, int height, double fps)
{
    const auto fail = [this] {
        QMetaObject::invokeMethod(this, [this] { emit cameraFailed(); }, Qt::QueuedConnection);
    };

    const float requestedFps = fps > 0.0 ? static_cast<float>(fps) : 15.0f;
    CameraDevice* device =
        CameraDevice::open(deviceName, VideoMode{width, height, 0, 0, requestedFps});
    if (device == nullptr) {
        qWarning() << "PlatformHost: failed to open camera" << deviceName;
        fail();
        return;
    }

    int videoStreamIndex = -1;
    for (unsigned i = 0; i < device->context->nb_streams; ++i) {
        if (device->context->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            videoStreamIndex = static_cast<int>(i);
            break;
        }
    }
    if (videoStreamIndex == -1) {
        device->close();
        fail();
        return;
    }

    const AVStream* const videoStream = device->context->streams[videoStreamIndex];
    const AVCodecParameters* const cparams = videoStream->codecpar;
#if LIBAVCODEC_VERSION_INT >= AV_VERSION_INT(60, 31, 102)
    const AVPacketSideData* const displayMatrix =
        av_packet_side_data_get(cparams->coded_side_data, cparams->nb_coded_side_data,
                                AV_PKT_DATA_DISPLAYMATRIX);
    const FrameOrientation orientation = frameOrientation(
        displayMatrix != nullptr ? reinterpret_cast<const int32_t*>(displayMatrix->data) : nullptr);
#else
    const FrameOrientation orientation = frameOrientation(reinterpret_cast<const int32_t*>(
        av_stream_get_side_data(videoStream, AV_PKT_DATA_DISPLAYMATRIX, nullptr)));
#endif

    const AVCodec* const codec = avcodec_find_decoder(cparams->codec_id);
    AVCodecContext* cctx = codec != nullptr ? avcodec_alloc_context3(codec) : nullptr;
    if (cctx == nullptr || avcodec_parameters_to_context(cctx, cparams) < 0
        || avcodec_open2(cctx, codec, nullptr) < 0) {
        avcodec_free_context(&cctx);
        device->close();
        fail();
        return;
    }

    const double targetFps = std::clamp(fps > 0.0 ? fps : 15.0, 1.0, 15.0);
    const auto minInterval = std::chrono::microseconds{static_cast<int64_t>(1'000'000.0 / targetFps)};
    auto lastSent = std::chrono::steady_clock::time_point{};

    AVPacket* packet = av_packet_alloc();
    while (!cameraStop.load() && packet != nullptr) {
        if (av_read_frame(device->context, packet) != 0) {
            break;
        }
        if (packet->stream_index == videoStreamIndex && avcodec_send_packet(cctx, packet) == 0) {
            AVFrame* frame = av_frame_alloc();
            if (frame != nullptr && avcodec_receive_frame(cctx, frame) == 0) {
                const auto now = std::chrono::steady_clock::now();
                if (now - lastSent >= minInterval) {
                    lastSent = now;
                    if (!orientation.isUpright()) {
                        AVFrame* const upright = orientFrame(*frame, orientation);
                        av_frame_free(&frame);
                        frame = upright;
                    }
                    if (frame != nullptr) {
                        // Both avcodec_receive_frame() and orientFrame() return refcounted
                        // AVFrames whose buffers are freed by av_frame_free().
                        const auto vf = VideoFrame::fromAVFrameUntracked(0, frame, false);
                        frame = nullptr;
                        const QImage image = vf->toQImage();
                        QByteArray jpeg;
                        QBuffer buffer{&jpeg};
                        if (!image.isNull() && buffer.open(QIODevice::WriteOnly)
                            && image.save(&buffer, "JPEG", 80)) {
                            QMetaObject::invokeMethod(
                                this, [this, data = std::move(jpeg)] { emit cameraFrame(data); },
                                Qt::QueuedConnection);
                        }
                    }
                }
            }
            av_frame_free(&frame);
        }
        av_packet_unref(packet);
    }

    av_packet_free(&packet);
    avcodec_free_context(&cctx);
    device->close();
}

QStringList PlatformHost::resolveHost(const QString& hostName)
{
    if (hostName.isEmpty()) {
        return {};
    }
    const QHostInfo info = QHostInfo::fromName(hostName);
    if (info.error() != QHostInfo::NoError) {
        return {};
    }
    QStringList result;
    for (const QHostAddress& address : info.addresses()) {
        result.append(address.toString());
    }
    return result;
}
