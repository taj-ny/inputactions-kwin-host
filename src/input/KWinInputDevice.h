#pragma once

#include "input.h"
#include <inputactions/input/InputDevice.h>

namespace InputActions
{

class KWinInput;

class KWinInputDevice : public InputDevice
{
public:
    static std::unique_ptr<KWinInputDevice> tryCreate(KWinInput *input, KWin::InputDevice *device);

    KWin::InputDevice *kwinDevice() const { return m_kwinDevice; }

private:
    KWinInputDevice(KWinInput *input, KWin::InputDevice *device);

    KWin::InputDevice *m_kwinDevice;
    KWinInput *m_input;
};

}