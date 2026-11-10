/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#include "remotehost.h"

#include "callaudio.h"
#include "rep_platformhost_replica.h"

#include "audio/audio.h"
#include "audio/iaudiocontrol.h"
#include "audio/iaudiosettings.h"
#include "audio/iaudiosink.h"
#include "audio/iaudiosource.h"
#include "audio/src/backend/voicegate.h"
#include "src/model/notificationdata.h"
#include "src/platform/camera/remote.h"
#include "src/video/videomode.h"
#include "util/network.h"

#include <QBuffer>
#include <QDebug>
#include <QHash>
#include <QHostAddress>
#include <QMetaObject>
#include <QMutex>
#include <QMutexLocker>
#include <QRecursiveMutex>
#include <QRemoteObjectPendingReply>
#include <QThread>

#include <atomic>
#include <cstdint>
#include <cstring>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace {
std::atomic_int nextAudioSinkId{1};
} // namespace

class RemoteAudio;

class RemoteAudioSink final : public QObject, public IAudioSink
{
    Q_OBJECT

public:
    RemoteAudioSink(RemoteAudio& audio_, int id_);
    ~RemoteAudioSink() override;

    void playAudioBuffer(const int16_t* data, int samples, unsigned channels,
                         int sampleRate) const override;
    void playMono16Sound(const Sound& sound) override;
    void startLoop() override;
    void stopLoop() override;
    explicit operator bool() const override;

    void notifyFinished();
    void kill();

    SIGNAL_IMPL(RemoteAudioSink, finishedPlaying)
    SIGNAL_IMPL(RemoteAudioSink, invalidated)

private:
    RemoteAudio& audio;
    const int id;
    mutable QMutex mutex;
    bool killed = false;
};

class RemoteAudioSource final : public IAudioSource
{
    Q_OBJECT

public:
    explicit RemoteAudioSource(RemoteAudio& audio_);
    ~RemoteAudioSource() override;

    explicit operator bool() const override;
    void kill();

private:
    RemoteAudio& audio;
    mutable QMutex mutex;
    bool killed = false;
};

class RemoteAudio final : public IAudioControl
{
    Q_OBJECT

public:
    RemoteAudio(RemoteHost& host_, IAudioSettings& settings_);
    ~RemoteAudio() override;

    void setOutputVolume(qreal volume_) override;
    qreal maxOutputVolume() const override;
    qreal minOutputVolume() const override;

    qreal minInputGain() const override;
    qreal maxInputGain() const override;
    qreal inputGain() const override;
    void setInputGain(qreal dB) override;

    qreal minInputThreshold() const override;
    qreal maxInputThreshold() const override;
    qreal getInputThreshold() const override;
    void setInputThreshold(qreal percent) override;

    void reinitInput(const QString& inDevDesc) override;
    bool reinitOutput(const QString& outDevDesc) override;
    bool isOutputReady() const override;
    QStringList outDeviceNames() override;
    QStringList inDeviceNames() override;

    std::unique_ptr<IAudioSink> makeSink() override;
    std::unique_ptr<IAudioSource> makeSource() override;

    void destroySink(int id, RemoteAudioSink& sink);
    void destroySource(RemoteAudioSource& source);
    void post(std::function<void(PlatformHostReplica&)> action);

private:
    void onFrameAvailable(const QByteArray& pcm, int sampleCount, int channels, int sampleRate);
    void onVolumeAvailable(double value);
    void onInputInvalidated();

    RemoteHost& host;
    IAudioSettings& settings;
    std::atomic<qreal> volume{1.0};
    std::atomic<qreal> gain{0.0};
    std::atomic<qreal> threshold{0.0};

    QRecursiveMutex lock;
    std::unordered_map<int, RemoteAudioSink*> sinks;
    std::unordered_set<RemoteAudioSource*> sources;
};

RemoteAudioSink::RemoteAudioSink(RemoteAudio& audio_, int id_)
    : audio{audio_}
    , id{id_}
{
}

RemoteAudioSink::~RemoteAudioSink()
{
    audio.destroySink(id, *this);
}

void RemoteAudioSink::playAudioBuffer(const int16_t* data, int samples, unsigned channels,
                                      int sampleRate) const
{
    {
        const QMutexLocker<QMutex> locker{&mutex};
        if (killed) {
            return;
        }
    }
    if (data == nullptr || samples <= 0 || channels == 0 || sampleRate <= 0) {
        return;
    }
    const qsizetype bytes = static_cast<qsizetype>(samples) * static_cast<qsizetype>(channels)
                            * static_cast<qsizetype>(sizeof(int16_t));
    QByteArray copy{reinterpret_cast<const char*>(data), bytes};
    const int sinkId = id;
    const auto chans = static_cast<int>(channels);
    audio.post([sinkId, pcm = std::move(copy), samples, chans, sampleRate](PlatformHostReplica& rep) {
        rep.playAudioBuffer(sinkId, pcm, samples, chans, sampleRate);
    });
}

void RemoteAudioSink::playMono16Sound(const Sound& sound)
{
    {
        const QMutexLocker<QMutex> locker{&mutex};
        if (killed) {
            return;
        }
    }
    const int sinkId = id;
    const int soundId = static_cast<int>(sound);
    audio.post([sinkId, soundId](PlatformHostReplica& rep) { rep.playMono16Sound(sinkId, soundId); });
}

void RemoteAudioSink::startLoop()
{
    const int sinkId = id;
    audio.post([sinkId](PlatformHostReplica& rep) { rep.startAudioLoop(sinkId); });
}

void RemoteAudioSink::stopLoop()
{
    const int sinkId = id;
    audio.post([sinkId](PlatformHostReplica& rep) { rep.stopAudioLoop(sinkId); });
}

RemoteAudioSink::operator bool() const
{
    const QMutexLocker<QMutex> locker{&mutex};
    return !killed;
}

void RemoteAudioSink::notifyFinished()
{
    emit finishedPlaying();
}

void RemoteAudioSink::kill()
{
    {
        const QMutexLocker<QMutex> locker{&mutex};
        killed = true;
    }
    emit invalidated();
}

RemoteAudioSource::RemoteAudioSource(RemoteAudio& audio_)
    : audio{audio_}
{
}

RemoteAudioSource::~RemoteAudioSource()
{
    audio.destroySource(*this);
}

RemoteAudioSource::operator bool() const
{
    const QMutexLocker<QMutex> locker{&mutex};
    return !killed;
}

void RemoteAudioSource::kill()
{
    {
        const QMutexLocker<QMutex> locker{&mutex};
        killed = true;
    }
    emit invalidated();
}

RemoteAudio::RemoteAudio(RemoteHost& host_, IAudioSettings& settings_)
    : host{host_}
    , settings{settings_}
{
    setOutputVolume(static_cast<qreal>(settings.getOutVolume()) * 0.01);
    setInputGain(settings.getAudioInGainDecibel());
    setInputThreshold(settings.getAudioThreshold());

    const auto& rep = host.replica();
    connect(&rep, &PlatformHostReplica::audioSinkFinished, this, [this](int sinkId) {
        const QMutexLocker<QRecursiveMutex> locker{&lock};
        const auto it = sinks.find(sinkId);
        if (it != sinks.end()) {
            it->second->notifyFinished();
        }
    });
    connect(&rep, &PlatformHostReplica::audioSinkInvalidated, this, [this](int sinkId) {
        RemoteAudioSink* sink = nullptr;
        {
            const QMutexLocker<QRecursiveMutex> locker{&lock};
            const auto it = sinks.find(sinkId);
            if (it != sinks.end()) {
                sink = it->second;
                sinks.erase(it);
            }
        }
        if (sink != nullptr) {
            sink->kill();
        }
    });
    connect(&rep, &PlatformHostReplica::audioFrameAvailable, this, &RemoteAudio::onFrameAvailable);
    connect(&rep, &PlatformHostReplica::audioVolumeAvailable, this, &RemoteAudio::onVolumeAvailable);
    connect(&rep, &PlatformHostReplica::audioInputInvalidated, this, &RemoteAudio::onInputInvalidated);
}

RemoteAudio::~RemoteAudio()
{
    host.post([](PlatformHostReplica& rep) { rep.setAudioInputActive(false); });
}

void RemoteAudio::setOutputVolume(qreal volume_)
{
    const qreal clamped = qBound(minOutputVolume(), volume_, maxOutputVolume());
    volume.store(clamped);
    host.post([clamped](PlatformHostReplica& rep) { rep.setAudioOutputVolume(clamped); });
}

qreal RemoteAudio::maxOutputVolume() const
{
    return 1;
}

qreal RemoteAudio::minOutputVolume() const
{
    return 0;
}

qreal RemoteAudio::minInputGain() const
{
    return VoiceGate::minGain;
}

qreal RemoteAudio::maxInputGain() const
{
    return VoiceGate::maxGain;
}

qreal RemoteAudio::inputGain() const
{
    return gain.load();
}

void RemoteAudio::setInputGain(qreal dB)
{
    const qreal clamped = qBound(minInputGain(), dB, maxInputGain());
    gain.store(clamped);
    host.post([clamped](PlatformHostReplica& rep) { rep.setAudioInputGain(clamped); });
}

qreal RemoteAudio::minInputThreshold() const
{
    return VoiceGate::minThreshold;
}

qreal RemoteAudio::maxInputThreshold() const
{
    return VoiceGate::maxThreshold;
}

qreal RemoteAudio::getInputThreshold() const
{
    return threshold.load();
}

void RemoteAudio::setInputThreshold(qreal percent)
{
    const qreal clamped = qBound(minInputThreshold(), percent, maxInputThreshold());
    threshold.store(clamped);
    host.post([clamped](PlatformHostReplica& rep) { rep.setAudioInputThreshold(clamped); });
}

void RemoteAudio::reinitInput(const QString& inDevDesc)
{
    std::ignore = inDevDesc;
    QMutexLocker<QRecursiveMutex> locker{&lock};
    const auto killed = sources;
    sources.clear();
    locker.unlock();
    host.post([](PlatformHostReplica& rep) { rep.setAudioInputActive(false); });
    for (auto* source : killed) {
        source->kill();
    }
}

bool RemoteAudio::reinitOutput(const QString& outDevDesc)
{
    std::ignore = outDevDesc;
    QMutexLocker<QRecursiveMutex> locker{&lock};
    const auto killed = sinks;
    sinks.clear();
    locker.unlock();
    for (const auto& [sinkId, sink] : killed) {
        host.post([sinkId](PlatformHostReplica& rep) { rep.closeAudioSink(sinkId); });
        sink->kill();
    }
    return isOutputReady();
}

bool RemoteAudio::isOutputReady() const
{
    return settings.getAudioOutDevEnabled() && host.isAudioOutputReady();
}

QStringList RemoteAudio::outDeviceNames()
{
    return {};
}

QStringList RemoteAudio::inDeviceNames()
{
    return {};
}

std::unique_ptr<IAudioSink> RemoteAudio::makeSink()
{
    if (!settings.getAudioOutDevEnabled()) {
        return {};
    }
    const int sinkId = nextAudioSinkId.fetch_add(1);
    auto sink = std::make_unique<RemoteAudioSink>(*this, sinkId);
    {
        const QMutexLocker<QRecursiveMutex> locker{&lock};
        sinks.emplace(sinkId, sink.get());
    }
    host.post([sinkId](PlatformHostReplica& rep) { rep.openAudioSink(sinkId); });
    return sink;
}

void RemoteAudio::destroySink(int id, RemoteAudioSink& sink)
{
    bool existed = false;
    {
        const QMutexLocker<QRecursiveMutex> locker{&lock};
        const auto it = sinks.find(id);
        if (it != sinks.end() && it->second == &sink) {
            sinks.erase(it);
            existed = true;
        }
    }
    if (existed) {
        host.post([id](PlatformHostReplica& rep) { rep.closeAudioSink(id); });
    }
}

std::unique_ptr<IAudioSource> RemoteAudio::makeSource()
{
    if (!settings.getAudioInDevEnabled()) {
        return {};
    }
    auto source = std::make_unique<RemoteAudioSource>(*this);
    bool activate = false;
    {
        const QMutexLocker<QRecursiveMutex> locker{&lock};
        activate = sources.empty();
        sources.insert(source.get());
    }
    if (activate) {
        host.post([](PlatformHostReplica& rep) { rep.setAudioInputActive(true); });
    }
    return source;
}

void RemoteAudio::destroySource(RemoteAudioSource& source)
{
    bool deactivate = false;
    {
        const QMutexLocker<QRecursiveMutex> locker{&lock};
        if (sources.erase(&source) == 0) {
            return;
        }
        deactivate = sources.empty();
    }
    if (deactivate) {
        host.post([](PlatformHostReplica& rep) { rep.setAudioInputActive(false); });
    }
}

void RemoteAudio::post(std::function<void(PlatformHostReplica&)> action)
{
    host.post(std::move(action));
}

void RemoteAudio::onFrameAvailable(const QByteArray& pcm, int sampleCount, int channels, int sampleRate)
{
    if (sampleCount <= 0 || channels <= 0 || sampleRate <= 0) {
        return;
    }
    const size_t totalSamples = static_cast<size_t>(sampleCount) * static_cast<size_t>(channels);
    const size_t expectedBytes = totalSamples * sizeof(int16_t);
    if (std::cmp_less(pcm.size(), expectedBytes)) {
        return;
    }
    QList<int16_t> frame(static_cast<qsizetype>(totalSamples));
    std::memcpy(frame.data(), pcm.constData(), expectedBytes);

    const QMutexLocker<QRecursiveMutex> locker{&lock};
    for (auto* source : sources) {
        emit source->frameAvailable(frame, static_cast<uint8_t>(channels),
                                    static_cast<uint32_t>(sampleRate));
    }
}

void RemoteAudio::onVolumeAvailable(double value)
{
    const QMutexLocker<QRecursiveMutex> locker{&lock};
    for (auto* source : sources) {
        emit source->volumeAvailable(value);
    }
}

void RemoteAudio::onInputInvalidated()
{
    QMutexLocker<QRecursiveMutex> locker{&lock};
    const auto killed = sources;
    sources.clear();
    locker.unlock();
    for (auto* source : killed) {
        source->kill();
    }
}

class RemoteHost::RemoteNotifier final : public INotifier
{
public:
    explicit RemoteNotifier(RemoteHost& host_)
        : host{host_}
    {
    }
    ~RemoteNotifier() override;

    void setListener(IListener* listener_) override
    {
        listener = listener_;
    }

    void show(const QString& tag, const NotificationData& data, Actions actions) override
    {
        QByteArray png;
        if (!data.image.isNull()) {
            QBuffer buffer{&png};
            buffer.open(QIODevice::WriteOnly);
            data.image.save(&buffer, "PNG");
        }
        const int actionId = static_cast<int>(actions);
        host.post([tag, title = data.title, message = data.message, pngData = std::move(png),
                   actionId](PlatformHostReplica& rep) {
            rep.showNotification(tag, title, message, pngData, actionId);
        });
    }

    void cancel(const QString& tag) override
    {
        host.post([tag](PlatformHostReplica& rep) { rep.cancelNotification(tag); });
    }

    void showStatus(const QString& status) override
    {
        host.post([status](PlatformHostReplica& rep) { rep.showStatus(status); });
    }

    void setRecording(bool microphone, bool camera_) override
    {
        host.post([microphone, camera_](PlatformHostReplica& rep) {
            rep.setRecording(microphone, camera_);
        });
    }

    void onReplied(const QString& tag, const QString& text) const
    {
        if (listener != nullptr) {
            listener->replied(tag, text);
        }
    }

    void onDeclined(const QString& tag) const
    {
        if (listener != nullptr) {
            listener->declined(tag);
        }
    }

    void onOpened() const
    {
        if (listener != nullptr) {
            listener->opened();
        }
    }

private:
    RemoteHost& host;
    IListener* listener = nullptr;
};

class RemoteHost::RemoteCallAudio final : public CallAudio::Handler
{
public:
    explicit RemoteCallAudio(RemoteHost& host_)
        : host{host_}
    {
    }
    ~RemoteCallAudio() override;

    void setInCall(bool inCall) override
    {
        host.post([inCall](PlatformHostReplica& rep) { rep.setInCall(inCall); });
    }

    void setLoudspeaker(bool on) override
    {
        host.post([on](PlatformHostReplica& rep) { rep.setLoudspeaker(on); });
    }

private:
    RemoteHost& host;
};

class RemoteHost::RemoteCameraBackend final : public remote::Backend
{
public:
    explicit RemoteCameraBackend(RemoteHost& host_)
        : host{host_}
    {
    }
    ~RemoteCameraBackend() override;

    void update(const QStringList& rawDevices, const QStringList& rawModes)
    {
        QVector<QPair<QString, QString>> parsedDevices;
        for (qsizetype i = 0; i + 1 < rawDevices.size(); i += 2) {
            parsedDevices.append({rawDevices[i], rawDevices[i + 1]});
        }

        QHash<QString, QVector<VideoMode>> parsedModes;
        for (const QString& entry : rawModes) {
            const qsizetype colon = entry.indexOf(QLatin1Char(':'));
            const qsizetype xPos = entry.indexOf(QLatin1Char('x'), colon + 1);
            const qsizetype atPos = entry.indexOf(QLatin1Char('@'), xPos + 1);
            if (colon <= 0 || xPos <= colon + 1 || atPos <= xPos + 1) {
                continue;
            }
            bool okW = false;
            bool okH = false;
            bool okFps = false;
            const int w = entry.mid(colon + 1, xPos - colon - 1).toInt(&okW);
            const int h = entry.mid(xPos + 1, atPos - xPos - 1).toInt(&okH);
            const float fps = entry.mid(atPos + 1).toFloat(&okFps);
            if (okW && okH && okFps && w > 0 && h > 0) {
                parsedModes[entry.left(colon)].append(VideoMode{w, h, 0, 0, fps});
            }
        }

        const QMutexLocker<QMutex> locker{&mutex};
        devices = std::move(parsedDevices);
        modes = std::move(parsedModes);
    }

    QVector<QPair<QString, QString>> getDeviceList() override
    {
        const QMutexLocker<QMutex> locker{&mutex};
        return devices;
    }

    QVector<VideoMode> getDeviceModes(const QString& devName) override
    {
        const QMutexLocker<QMutex> locker{&mutex};
        return modes.value(devName);
    }

    bool openCamera(const QString& devName, int width, int height, double fps) override
    {
        host.post([devName, width, height, fps](PlatformHostReplica& rep) {
            rep.openCamera(devName, width, height, fps);
        });
        return true;
    }

    void closeCamera() override
    {
        host.post([](PlatformHostReplica& rep) { rep.closeCamera(); });
    }

private:
    RemoteHost& host;
    QMutex mutex;
    QVector<QPair<QString, QString>> devices;
    QHash<QString, QVector<VideoMode>> modes;
};

RemoteHost::RemoteNotifier::~RemoteNotifier() = default;
RemoteHost::RemoteCallAudio::~RemoteCallAudio() = default;
RemoteHost::RemoteCameraBackend::~RemoteCameraBackend() = default;

RemoteHost::RemoteHost(const QUrl& hostUrl, QObject* parent)
    : QObject{parent}
    , remoteNotifier{std::make_unique<RemoteNotifier>(*this)}
    , callAudio{std::make_unique<RemoteCallAudio>(*this)}
    , camera{std::make_unique<RemoteCameraBackend>(*this)}
{
    node.connectToNode(hostUrl);
    hostReplica.reset(node.acquire<PlatformHostReplica>());

    connect(hostReplica.get(), &PlatformHostReplica::initialized, this, [this] {
        wasValid = true;
        audioReady.store(hostReplica->audioOutputReady());
        updateCameras();
    });
    connect(hostReplica.get(), &PlatformHostReplica::stateChanged, this,
            [this](QRemoteObjectReplica::State state, QRemoteObjectReplica::State oldState) {
                std::ignore = oldState;
                if (state == QRemoteObjectReplica::Valid) {
                    wasValid = true;
                } else if (wasValid && state == QRemoteObjectReplica::Suspect) {
                    emit disconnected();
                }
            });
    connect(hostReplica.get(), &PlatformHostReplica::audioOutputReadyChanged, this,
            [this](bool ready) { audioReady.store(ready); });
    connect(hostReplica.get(), &PlatformHostReplica::cameraDevicesChanged, this,
            [this] { updateCameras(); });
    connect(hostReplica.get(), &PlatformHostReplica::cameraModesChanged, this,
            [this] { updateCameras(); });
    connect(hostReplica.get(), &PlatformHostReplica::cameraFrame, this,
            [](const QByteArray& jpeg) { remote::pushFrame(jpeg); });
    connect(hostReplica.get(), &PlatformHostReplica::cameraFailed, this, [] { remote::failOpen(); });
    connect(hostReplica.get(), &PlatformHostReplica::notificationReplied, this,
            [this](const QString& tag, const QString& text) { remoteNotifier->onReplied(tag, text); });
    connect(hostReplica.get(), &PlatformHostReplica::notificationDeclined, this,
            [this](const QString& tag) { remoteNotifier->onDeclined(tag); });
    connect(hostReplica.get(), &PlatformHostReplica::notificationOpened, this,
            [this] { remoteNotifier->onOpened(); });

    CallAudio::setHandler(callAudio.get());
    remote::setBackend(camera.get());
    Audio::setFactory([this](IAudioSettings& settings) -> std::unique_ptr<IAudioControl> {
        return std::make_unique<RemoteAudio>(*this, settings);
    });
    NetworkUtil::setHostLookup([this](const QString& hostName) { return lookupHost(hostName); });
}

RemoteHost::~RemoteHost()
{
    NetworkUtil::setHostLookup({});
    Audio::setFactory({});
    remote::setBackend(nullptr);
    CallAudio::setHandler(nullptr);
}

bool RemoteHost::waitForReady(int timeoutMs)
{
    if (!hostReplica->waitForSource(timeoutMs)) {
        return false;
    }
    wasValid = true;
    audioReady.store(hostReplica->audioOutputReady());
    updateCameras();
    return true;
}

INotifier& RemoteHost::notifier()
{
    return *remoteNotifier;
}

PlatformHostReplica& RemoteHost::replica()
{
    return *hostReplica;
}

bool RemoteHost::isAudioOutputReady() const
{
    return audioReady.load();
}

void RemoteHost::post(std::function<void(PlatformHostReplica&)> action)
{
    if (QThread::currentThread() == thread()) {
        if (hostReplica != nullptr) {
            action(*hostReplica);
        }
        return;
    }
    QMetaObject::invokeMethod(
        this,
        [this, fn = std::move(action)] {
            if (hostReplica != nullptr) {
                fn(*hostReplica);
            }
        },
        Qt::QueuedConnection);
}

QHostInfo RemoteHost::lookupHost(const QString& hostName)
{
    QHostInfo info;
    info.setHostName(hostName);
    if (hostName.isEmpty()) {
        return info;
    }
    QHostAddress direct;
    if (direct.setAddress(hostName)) {
        info.setAddresses({direct});
        return info;
    }

    QStringList resolved;
    const auto query = [this, &hostName, &resolved] {
        if (hostReplica == nullptr || !hostReplica->isInitialized()) {
            return;
        }
        auto reply = hostReplica->resolveHost(hostName);
        if (reply.waitForFinished(5000)) {
            resolved = reply.returnValue();
        }
    };
    if (QThread::currentThread() == thread()) {
        query();
    } else {
        QMetaObject::invokeMethod(this, query, Qt::BlockingQueuedConnection);
    }

    QList<QHostAddress> addresses;
    for (const QString& text : resolved) {
        QHostAddress addr;
        if (addr.setAddress(text)) {
            addresses.append(addr);
        }
    }
    if (addresses.isEmpty()) {
        info.setError(QHostInfo::HostNotFound);
        info.setErrorString(QStringLiteral("Host not found"));
    } else {
        info.setAddresses(addresses);
    }
    return info;
}

void RemoteHost::updateCameras()
{
    if (hostReplica != nullptr) {
        camera->update(hostReplica->cameraDevices(), hostReplica->cameraModes());
    }
}

#include "remotehost.moc"
