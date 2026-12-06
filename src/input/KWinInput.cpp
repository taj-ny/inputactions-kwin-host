#include "KWinInput.h"
#include "KWinInputDevice.h"
#include "input_event.h"
#include <core/inputdevice.h>
#include <inputactions/input/InputEvent.h>
#include <linux/input-event-codes.h>

namespace InputActions
{

KWinInput::KWinInput()
    : InputEventFilter(KWin::InputFilterOrder::LockScreen)
    , m_input(KWin::input())
    , m_cursor(KWin::Cursors::self()->mouse())
{
    m_input->installInputEventFilter(this);
}

KWinInput::~KWinInput()
{
    reset();
    if (auto *input = KWin::input()) {
        input->uninstallInputEventFilter(this);
    }
}

void KWinInput::doInitialize()
{
    connect(m_input, &KWin::InputRedirection::deviceAdded, this, &KWinInput::kwinDeviceAdded);
    connect(m_input, &KWin::InputRedirection::deviceRemoved, this, &KWinInput::kwinDeviceRemoved);
    for (auto *device : KWin::input()->devices()) {
        kwinDeviceAdded(device);
    }

    connect(m_cursor, &KWin::Cursor::posChanged, this, &KWinInput::onCursorPositionChanged);
    m_currentCursorPosition = m_previousCursorPosition = m_cursor->pos();
}

void KWinInput::reset()
{
    disconnect(m_input, nullptr, this, nullptr);
    disconnect(m_cursor, nullptr, this, nullptr);
    for (auto &device : m_devices) {
        removeDevice(device.get());
    }
    m_devices.clear();
    Input::reset();
}

void KWinInput::doEmitSyntheticEvent(const InputEvent &event)
{
    auto *device = dynamic_cast<KWinInputDevice *>(event.sender().get())->kwinDevice();
    const auto timestamp = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now().time_since_epoch());

    if (const auto *keyboardKeyEvent = dynamic_cast<const KeyboardKeyEvent *>(&event)) {
        Q_EMIT device->keyChanged(keyboardKeyEvent->key(),
                                  keyboardKeyEvent->state() ? KWin::KeyboardKeyState::Pressed : KWin::KeyboardKeyState::Released,
                                  timestamp,
                                  device);
    } else if (const auto *pointerButtonEvent = dynamic_cast<const PointerButtonEvent *>(&event)) {
        Q_EMIT device->pointerButtonChanged(pointerButtonEvent->button(),
                                            pointerButtonEvent->state() ? KWin::PointerButtonState::Pressed : KWin::PointerButtonState::Released,
                                            timestamp,
                                            device);
    } else if (dynamic_cast<const PointerFrameEvent *>(&event)) {
        Q_EMIT device->pointerFrame(device);
    } else if (const auto *pointerMotionEvent = dynamic_cast<const PointerMotionEvent *>(&event)) {
        Q_EMIT device->pointerMotion(pointerMotionEvent->delta(), pointerMotionEvent->deltaUnaccelerated(), timestamp, device);
    }
}

bool KWinInput::keyboardKey(KWin::KeyboardKeyEvent *event)
{
    return Input::keyboardKey(findDevice(event->device), event->nativeScanCode, event->state == KWin::KeyboardKeyState::Pressed);
}

bool KWinInput::pointerButton(KWin::PointerButtonEvent *event)
{
    m_lastPointerDevice = event->device;
    return Input::pointerButton(findDevice(event->device), event->nativeButton, event->state == KWin::PointerButtonState::Pressed);
}

bool KWinInput::pointerFrame()
{
    return Input::pointerFrame(findDevice(m_lastPointerDevice));
}

bool KWinInput::pointerMotion(KWin::PointerMotionEvent *event)
{
    m_lastPointerDevice = event->device;
    if (event->delta.isNull()) {
        return false; // TODO absolute
    }

    return Input::pointerMotion(findDevice(event->device), event->delta, event->deltaUnaccelerated);
}

void KWinInput::kwinDeviceAdded(KWin::InputDevice *kwinDevice)
{
    auto device = KWinInputDevice::tryCreate(this, kwinDevice);
    if (!device) {
        return;
    }

    Input::addDevice(device.get());
    m_devices.push_back(std::move(device));
}

void KWinInput::kwinDeviceRemoved(const KWin::InputDevice *kwinDevice)
{
    for (auto it = m_devices.begin(); it != m_devices.end(); it++) {
        const auto *device = it->get();
        if (device->kwinDevice() == kwinDevice) {
            removeDevice(device);
            m_devices.erase(it);
            return;
        }
    }
}

std::shared_ptr<KWinInputDevice> KWinInput::findDevice(KWin::InputDevice *kwinDevice)
{
    for (const auto &device : m_devices) {
        if (device->kwinDevice() == kwinDevice) {
            return device;
        }
    }
    return {};
}

void KWinInput::onCursorPositionChanged(const QPointF &newPosition)
{
    m_previousCursorPosition = m_currentCursorPosition;
    m_currentCursorPosition = newPosition;
}

}