/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright © 2014-2019 by The qTox Project Contributors
 * Copyright © 2024-2026 The TokTok team.
 */


#pragma once

#include <functional>
#include <memory>

class IAudioControl;
class IAudioSettings;
class Audio
{
public:
    using Factory = std::function<std::unique_ptr<IAudioControl>(IAudioSettings&)>;

    static std::unique_ptr<IAudioControl> makeAudio(IAudioSettings& settings);
    static void setFactory(Factory factory);
    static void setDefaultFactory(Factory factory);
};
