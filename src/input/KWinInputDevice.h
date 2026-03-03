#pragma once

#include "input.h"
#include <inputactions/input/InputDevice.h>

namespace InputActions
{

class KWinInputBackend;

class KWinInputDevice : public InputDevice
{
public:
    static std::unique_ptr<KWinInputDevice> tryCreate(KWinInputBackend *backend, KWin::InputDevice *device);

    KWin::InputDevice *kwinDevice() const { return m_kwinDevice; }

private:
    KWinInputDevice(KWinInputBackend *backend, KWin::InputDevice *device);

    KWin::InputDevice *m_kwinDevice;
    KWinInputBackend *m_backend;
};

}