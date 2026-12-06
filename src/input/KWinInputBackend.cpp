#include "KWinInputBackend.h"
#include "KWinInputDevice.h"
#include "input_event.h"
#include <core/inputdevice.h>
#include <linux/input-event-codes.h>
#include <inputactions/input/InputEvent.h>

namespace InputActions
{

KWinInputBackend::KWinInputBackend()
    : InputEventFilter(KWin::InputFilterOrder::LockScreen)
    , m_input(KWin::input())
    , m_cursor(KWin::Cursors::self()->mouse())
{
    m_input->installInputEventFilter(this);
}

KWinInputBackend::~KWinInputBackend()
{
    reset();
    if (auto *input = KWin::input()) {
        input->uninstallInputEventFilter(this);
    }
}

void KWinInputBackend::doInitialize()
{
    connect(m_input, &KWin::InputRedirection::deviceAdded, this, &KWinInputBackend::kwinDeviceAdded);
    connect(m_input, &KWin::InputRedirection::deviceRemoved, this, &KWinInputBackend::kwinDeviceRemoved);
    for (auto *device : KWin::input()->devices()) {
        kwinDeviceAdded(device);
    }

    connect(m_cursor, &KWin::Cursor::posChanged, this, &KWinInputBackend::onCursorPositionChanged);
    m_currentCursorPosition = m_previousCursorPosition = m_cursor->pos();
}

void KWinInputBackend::reset()
{
    disconnect(m_input, nullptr, this, nullptr);
    disconnect(m_cursor, nullptr, this, nullptr);
    for (auto &device : m_devices) {
        removeDevice(device.get());
    }
    m_devices.clear();
    InputBackend::reset();
}


void KWinInputBackend::doEmitSyntheticEvent(const InputEvent &event)
{
    auto *device = dynamic_cast<KWinInputDevice *>(event.sender().get())->kwinDevice();
    const auto timestamp = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::system_clock::now().time_since_epoch());

    if (const auto *keyboardKeyEvent = dynamic_cast<const KeyboardKeyEvent *>(&event)) {
        Q_EMIT device->keyChanged(keyboardKeyEvent->key(), keyboardKeyEvent->state() ? KWin::KeyboardKeyState::Pressed : KWin::KeyboardKeyState::Released, timestamp, device);
    } else if (const auto *pointerButtonEvent = dynamic_cast<const PointerButtonEvent *>(&event)) {
        Q_EMIT device->pointerButtonChanged(pointerButtonEvent->button(), pointerButtonEvent->state() ? KWin::PointerButtonState::Pressed : KWin::PointerButtonState::Released, timestamp, device);
    } else if (dynamic_cast<const PointerFrameEvent *>(&event)) {
        Q_EMIT device->pointerFrame(device);
    } else if (const auto *pointerMotionEvent = dynamic_cast<const PointerMotionEvent *>(&event)) {
        Q_EMIT device->pointerMotion(pointerMotionEvent->delta(), pointerMotionEvent->deltaUnaccelerated(), timestamp, device);
    }
}

bool KWinInputBackend::keyboardKey(KWin::KeyboardKeyEvent *event)
{
    return InputBackend::keyboardKey(findDevice(event->device), event->nativeScanCode, event->state == KWin::KeyboardKeyState::Pressed);
}

bool KWinInputBackend::pointerButton(KWin::PointerButtonEvent *event)
{
    m_lastPointerDevice = event->device;
    return InputBackend::pointerButton(findDevice(event->device), event->nativeButton, event->state == KWin::PointerButtonState::Pressed);
}

bool KWinInputBackend::pointerFrame()
{
    return InputBackend::pointerFrame(findDevice(m_lastPointerDevice));
}

bool KWinInputBackend::pointerMotion(KWin::PointerMotionEvent *event)
{
    m_lastPointerDevice = event->device;
    if (event->delta.isNull()) {
        return false; // TODO absolute
    }

    return InputBackend::pointerMotion(findDevice(event->device), event->delta, event->deltaUnaccelerated);
}

void KWinInputBackend::kwinDeviceAdded(KWin::InputDevice *kwinDevice)
{
    auto device = KWinInputDevice::tryCreate(this, kwinDevice);
    if (!device) {
        return;
    }

    InputBackend::addDevice(device.get());
    m_devices.push_back(std::move(device));
}

void KWinInputBackend::kwinDeviceRemoved(const KWin::InputDevice *kwinDevice)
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

std::shared_ptr<KWinInputDevice> KWinInputBackend::findDevice(KWin::InputDevice *kwinDevice)
{
    for (const auto &device : m_devices) {
        if (device->kwinDevice() == kwinDevice) {
            return device;
        }
    }
    return {};
}

void KWinInputBackend::onCursorPositionChanged(const QPointF &newPosition)
{
    m_previousCursorPosition = m_currentCursorPosition;
    m_currentCursorPosition = newPosition;
}

}