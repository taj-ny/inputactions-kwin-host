#include "KWinInput.h"
#include "input_event.h"
#include <inputactions/input/InputDevice.h>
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
    for (auto [kwinDevice, inputActionsDevice] : m_devices) {
        removeDevice(*inputActionsDevice);
        inputActionsDevice->deleteLater();
    }
    m_devices.clear();
    Input::reset();
}

void KWinInput::doEmitSyntheticEvent(const InputEvent &event)
{
    const auto it = std::find_if(m_devices.begin(), m_devices.end(), [sender = &event.sender()](const auto &pair) {
        return sender == pair.second;
    });
    auto *kwinDevice = it->first;

    const auto timestamp = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now().time_since_epoch());

    if (const auto *keyboardKeyEvent = dynamic_cast<const KeyboardKeyEvent *>(&event)) {
        Q_EMIT kwinDevice->keyChanged(keyboardKeyEvent->key(),
                                      keyboardKeyEvent->state() ? KWin::KeyboardKeyState::Pressed : KWin::KeyboardKeyState::Released,
                                      timestamp,
                                      kwinDevice);
    } else if (const auto *pointerButtonEvent = dynamic_cast<const PointerButtonEvent *>(&event)) {
        Q_EMIT kwinDevice->pointerButtonChanged(pointerButtonEvent->button(),
                                                pointerButtonEvent->state() ? KWin::PointerButtonState::Pressed : KWin::PointerButtonState::Released,
                                                timestamp,
                                                kwinDevice);
    } else if (dynamic_cast<const PointerFrameEvent *>(&event)) {
        Q_EMIT kwinDevice->pointerFrame(kwinDevice);
    } else if (const auto *pointerMotionEvent = dynamic_cast<const PointerMotionEvent *>(&event)) {
        Q_EMIT kwinDevice->pointerMotion(pointerMotionEvent->delta(), pointerMotionEvent->deltaUnaccelerated(), timestamp, kwinDevice);
    }
}

bool KWinInput::keyboardKey(KWin::KeyboardKeyEvent *event)
{
    return Input::keyboardKey(*m_devices[event->device], event->nativeScanCode, event->state == KWin::KeyboardKeyState::Pressed);
}

bool KWinInput::pointerButton(KWin::PointerButtonEvent *event)
{
    m_lastPointerDevice = event->device;
    return Input::pointerButton(*m_devices[event->device], event->nativeButton, event->state == KWin::PointerButtonState::Pressed);
}

bool KWinInput::pointerFrame()
{
    return Input::pointerFrame(*m_devices[m_lastPointerDevice]);
}

bool KWinInput::pointerMotion(KWin::PointerMotionEvent *event)
{
    m_lastPointerDevice = event->device;
    if (event->delta.isNull()) {
        return false; // TODO absolute
    }

    return Input::pointerMotion(*m_devices[event->device], event->delta, event->deltaUnaccelerated);
}

void KWinInput::kwinDeviceAdded(KWin::InputDevice *kwinDevice)
{
    auto *device = new InputDevice(kwinDevice->name());
    addDevice(*device);
    m_devices[kwinDevice] = device;
}

void KWinInput::kwinDeviceRemoved(const KWin::InputDevice *kwinDevice)
{
    auto *mutableKwinDevice = const_cast<KWin::InputDevice *>(kwinDevice);
    auto *device = m_devices[mutableKwinDevice];
    removeDevice(*m_devices[mutableKwinDevice]);
    m_devices.erase(mutableKwinDevice);
    device->deleteLater();
}

void KWinInput::onCursorPositionChanged(const QPointF &newPosition)
{
    m_previousCursorPosition = m_currentCursorPosition;
    m_currentCursorPosition = newPosition;
}

}