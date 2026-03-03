#include "KWinInputDevice.h"
#include "KWinInputBackend.h"
#include "input_event.h"

namespace InputActions
{

KWinInputDevice::KWinInputDevice(KWinInputBackend *backend, KWin::InputDevice *device)
    : InputDevice(device->name())
    , m_kwinDevice(device)
    , m_backend(backend)
{
}

std::unique_ptr<KWinInputDevice> KWinInputDevice::tryCreate(KWinInputBackend *backend, KWin::InputDevice *device)
{
    return std::unique_ptr<KWinInputDevice>(new KWinInputDevice(backend, device));
}


}