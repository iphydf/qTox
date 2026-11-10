/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2026 The TokTok team.
 */

#include "callaudio.h"

#include <QtGlobal>

#include <atomic>

#ifdef Q_OS_ANDROID
#include <QJniObject>

#include <QtCore/qcoreapplication_platform.h>
#else
#include <tuple>
#endif

namespace {
std::atomic<CallAudio::Handler*> customHandler{nullptr};
} // namespace

CallAudio::Handler::~Handler() = default;

void CallAudio::setHandler(Handler* handler)
{
    customHandler.store(handler);
}

void CallAudio::setInCall(bool inCall)
{
    if (Handler* const handler = customHandler.load()) {
        handler->setInCall(inCall);
        return;
    }
#ifdef Q_OS_ANDROID
    QJniObject::callStaticMethod<void>("io/github/qtox/qtox/CallAudio", "setInCall",
                                       "(Landroid/content/Context;Z)V",
                                       QNativeInterface::QAndroidApplication::context().object(),
                                       jboolean{inCall});
#else
    std::ignore = inCall;
#endif
}

void CallAudio::setLoudspeaker(bool on)
{
    if (Handler* const handler = customHandler.load()) {
        handler->setLoudspeaker(on);
        return;
    }
#ifdef Q_OS_ANDROID
    QJniObject::callStaticMethod<void>("io/github/qtox/qtox/CallAudio", "setLoudspeaker",
                                       "(Landroid/content/Context;Z)V",
                                       QNativeInterface::QAndroidApplication::context().object(),
                                       jboolean{on});
#else
    std::ignore = on;
#endif
}
