#include "KWinInputDevice.h"
#include "KWinInput.h"
#include "input_event.h"

namespace InputActions
{

KWinInputDevice::KWinInputDevice(KWinInput *input, KWin::InputDevice *device)
    : InputDevice(device->name())
    , m_kwinDevice(device)
    , m_input(input)
{
}

std::unique_ptr<KWinInputDevice> KWinInputDevice::tryCreate(KWinInput *input, KWin::InputDevice *device)
{
    return std::unique_ptr<KWinInputDevice>(new KWinInputDevice(input, device));
}

}