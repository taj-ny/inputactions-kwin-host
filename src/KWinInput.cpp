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
}

KWinInput::~KWinInput()
{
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

    m_input->installInputEventFilter(this);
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

    if (const auto *gestureHoldBeginEvent = dynamic_cast<const GestureHoldBeginEvent *>(&event)) {
        Q_EMIT kwinDevice->holdGestureBegin(gestureHoldBeginEvent->fingerCount(), timestamp, kwinDevice);
    } else if (const auto *gestureHoldEndEvent = dynamic_cast<const GestureHoldEndEvent *>(&event)) {
        if (gestureHoldEndEvent->cancelled()) {
            Q_EMIT kwinDevice->holdGestureCancelled(timestamp, kwinDevice);
        } else {
            Q_EMIT kwinDevice->holdGestureEnd(timestamp, kwinDevice);
        }
    } else if (const auto *gesturePinchBeginEvent = dynamic_cast<const GesturePinchBeginEvent *>(&event)) {
        Q_EMIT kwinDevice->pinchGestureBegin(gesturePinchBeginEvent->fingerCount(), timestamp, kwinDevice);
    } else if (const auto *gesturePinchUpdateEvent = dynamic_cast<const GesturePinchUpdateEvent *>(&event)) {
        Q_EMIT kwinDevice->pinchGestureUpdate(gesturePinchUpdateEvent->scale(), gesturePinchUpdateEvent->angleDelta(), gesturePinchUpdateEvent->delta(), timestamp, kwinDevice);
    } else if (const auto *gesturePinchEndEvent = dynamic_cast<const GesturePinchEndEvent *>(&event)) {
        if (gesturePinchEndEvent->cancelled()) {
            Q_EMIT kwinDevice->pinchGestureCancelled(timestamp, kwinDevice);
        } else {
            Q_EMIT kwinDevice->pinchGestureEnd(timestamp, kwinDevice);
        }
    } else if (const auto *gestureSwipeBeginEvent = dynamic_cast<const GestureSwipeBeginEvent *>(&event)) {
        Q_EMIT kwinDevice->swipeGestureBegin(gestureSwipeBeginEvent->fingerCount(), timestamp, kwinDevice);
    } else if (const auto *gestureSwipeUpdateEvent = dynamic_cast<const GestureSwipeUpdateEvent *>(&event)) {
        Q_EMIT kwinDevice->swipeGestureUpdate(gestureSwipeUpdateEvent->deltaUnaccelerated(), timestamp, kwinDevice);
    } else if (const auto *gestureSwipeEndEvent = dynamic_cast<const GestureSwipeEndEvent *>(&event)) {
        if (gestureSwipeEndEvent->cancelled()) {
            Q_EMIT kwinDevice->swipeGestureCancelled(timestamp, kwinDevice);
        } else {
            Q_EMIT kwinDevice->swipeGestureEnd(timestamp, kwinDevice);
        }
    } else if (const auto *keyboardKeyEvent = dynamic_cast<const KeyboardKeyEvent *>(&event)) {
        KWin::KeyboardKeyState state{};
        switch (keyboardKeyEvent->state()) {
            case KeyboardKeyState::Pressed:
                state = KWin::KeyboardKeyState::Pressed;
                break;
            case KeyboardKeyState::Released:
                state = KWin::KeyboardKeyState::Released;
                break;
            case KeyboardKeyState::Repeated:
                state = KWin::KeyboardKeyState::Repeated;
                break;
        }
        Q_EMIT kwinDevice->keyChanged(keyboardKeyEvent->scanCode(), state, timestamp, kwinDevice);
    } else if (const auto *pointerButtonEvent = dynamic_cast<const PointerButtonEvent *>(&event)) {
        Q_EMIT kwinDevice->pointerButtonChanged(pointerButtonEvent->button(),
                                                pointerButtonEvent->state() ? KWin::PointerButtonState::Pressed : KWin::PointerButtonState::Released,
                                                timestamp,
                                                kwinDevice);
    } else if (dynamic_cast<const PointerFrameEvent *>(&event)) {
        Q_EMIT kwinDevice->pointerFrame(kwinDevice);
    } else if (const auto *pointerMotionAbsoluteEvent = dynamic_cast<const PointerMotionAbsoluteEvent *>(&event)) {
        Q_EMIT kwinDevice->pointerMotionAbsolute(pointerMotionAbsoluteEvent->position(), timestamp, kwinDevice);
    } else if (const auto *pointerMotionEvent = dynamic_cast<const PointerMotionEvent *>(&event)) {
        Q_EMIT kwinDevice->pointerMotion(pointerMotionEvent->delta(), pointerMotionEvent->deltaUnaccelerated(), timestamp, kwinDevice);
    } else if (const auto *pointerScrollContinuousEvent = dynamic_cast<const PointerScrollContinuousEvent *>(&event)) {
        const auto pointerAxisChanged = [timestamp, kwinDevice](auto axis, auto delta) {
            Q_EMIT kwinDevice->pointerAxisChanged(axis, delta, {}, KWin::PointerAxisSource::Continuous, false, false, timestamp, kwinDevice);
        };
        if (const auto deltaX = pointerScrollContinuousEvent->delta().x()) {
            pointerAxisChanged(KWin::PointerAxis::Horizontal, deltaX);
        }
        if (const auto deltaY = pointerScrollContinuousEvent->delta().y()) {
            pointerAxisChanged(KWin::PointerAxis::Vertical, deltaY);
        }
    } else if (const auto *pointerScrollFingerEvent = dynamic_cast<const PointerScrollFingerEvent *>(&event)) {
        const auto pointerAxisChanged = [timestamp, kwinDevice](auto axis, auto delta) {
            Q_EMIT kwinDevice->pointerAxisChanged(axis, delta, {}, KWin::PointerAxisSource::Finger, false, false, timestamp, kwinDevice);
        };
        if (const auto deltaX = pointerScrollFingerEvent->delta().x()) {
            pointerAxisChanged(KWin::PointerAxis::Horizontal, deltaX);
        }
        if (const auto deltaY = pointerScrollFingerEvent->delta().y()) {
            pointerAxisChanged(KWin::PointerAxis::Vertical, deltaY);
        }
    } else if (const auto *pointerScrollWheelEvent = dynamic_cast<const PointerScrollWheelEvent *>(&event)) {
        const auto pointerAxisChanged = [timestamp, kwinDevice](auto axis, auto delta, auto deltaV120) {
            Q_EMIT kwinDevice->pointerAxisChanged(axis, delta, deltaV120, KWin::PointerAxisSource::Wheel, false, false, timestamp, kwinDevice);
        };
        if (const auto deltaX = pointerScrollWheelEvent->delta().x()) {
            pointerAxisChanged(KWin::PointerAxis::Horizontal, deltaX, pointerScrollWheelEvent->deltaV120().x());
        }
        if (const auto deltaY = pointerScrollWheelEvent->delta().y()) {
            pointerAxisChanged(KWin::PointerAxis::Vertical, deltaY, pointerScrollWheelEvent->deltaV120().y());
        }
    }
}

bool KWinInput::holdGestureBegin(KWin::PointerHoldGestureBeginEvent *event)
{
    return Input::gestureHoldBegin(*firstTouchpad(), event->fingerCount);
}

bool KWinInput::holdGestureEnd(KWin::PointerHoldGestureEndEvent *event)
{
    return Input::gestureHoldEnd(*firstTouchpad(), false);
}

bool KWinInput::holdGestureCancelled(KWin::PointerHoldGestureCancelEvent *event)
{
    return Input::gestureHoldEnd(*firstTouchpad(), true);
}

bool KWinInput::keyboardKey(KWin::KeyboardKeyEvent *event)
{
    if (event->device) {
        m_lastKeyboardDevice = event->device;
    }

    auto *sender = event->device ? event->device : m_lastKeyboardDevice;
    if (!sender) {
        return false;
    }

    KeyboardKeyState state{};
    switch (event->state) {
        case KWin::KeyboardKeyState::Pressed:
            state = KeyboardKeyState::Pressed;
            break;
        case KWin::KeyboardKeyState::Released:
            state = KeyboardKeyState::Released;
            break;
        case KWin::KeyboardKeyState::Repeated:
            state = KeyboardKeyState::Repeated;
            break;
    }
    return Input::keyboardKey(*m_devices[sender], event->nativeVirtualKey, event->nativeScanCode, state);
}

bool KWinInput::pinchGestureBegin(KWin::PointerPinchGestureBeginEvent *event)
{
    return Input::gesturePinchBegin(*firstTouchpad(), event->fingerCount);
}

bool KWinInput::pinchGestureUpdate(KWin::PointerPinchGestureUpdateEvent *event)
{
    return Input::gesturePinchUpdate(*firstTouchpad(), event->angleDelta, event->delta, event->scale);
}

bool KWinInput::pinchGestureEnd(KWin::PointerPinchGestureEndEvent *event)
{
    return Input::gesturePinchEnd(*firstTouchpad(), false);
}

bool KWinInput::pinchGestureCancelled(KWin::PointerPinchGestureCancelEvent *event)
{
    return Input::gesturePinchEnd(*firstTouchpad(), true);
}

bool KWinInput::pointerAxis(KWin::PointerAxisEvent *event)
{
    m_lastPointerDevice = event->device;

    QPointF delta;
    QPointF deltaV120;
    if (event->orientation == Qt::Orientation::Horizontal) {
        delta.setX(event->delta);
        deltaV120.setX(event->deltaV120);
    } else {
        delta.setY(event->delta);
        deltaV120.setY(event->deltaV120);
    }

    switch (event->source) {
        case KWin::PointerAxisSource::Continuous:
            return Input::pointerScrollContinuous(*m_devices[event->device], delta);
        case KWin::PointerAxisSource::Finger:
            return Input::pointerScrollFinger(*m_devices[event->device], delta);
        case KWin::PointerAxisSource::Wheel:
            return Input::pointerScrollWheel(*m_devices[event->device], delta, deltaV120);
    }
    return false;
}

bool KWinInput::pointerButton(KWin::PointerButtonEvent *event)
{
    m_lastPointerDevice = event->device;
    return Input::pointerButton(*m_devices[event->device], event->nativeButton, event->state == KWin::PointerButtonState::Pressed);
}

bool KWinInput::pointerFrame()
{
    if (!m_lastPointerDevice) {
        return false;
    }
    return Input::pointerFrame(*m_devices[m_lastPointerDevice]);
}

bool KWinInput::pointerMotion(KWin::PointerMotionEvent *event)
{
    // Device will be nullptr if event is emitted by PositionUpdateBlocker, we want to block it anyways in case a handler emitted a synthetic pointer motion
    // event when processing a real pointer motion event
    if (!event->device) {
        return false;
    }
    m_lastPointerDevice = event->device;

    if (event->deltaUnaccelerated.isNull()) {
        return Input::pointerMotionAbsolute(*m_devices[event->device], event->position);
    }
    return Input::pointerMotion(*m_devices[event->device], event->delta, event->deltaUnaccelerated);
}

bool KWinInput::swipeGestureBegin(KWin::PointerSwipeGestureBeginEvent *event)
{
    return Input::gestureSwipeBegin(*firstTouchpad(), event->fingerCount);
}

bool KWinInput::swipeGestureUpdate(KWin::PointerSwipeGestureUpdateEvent *event)
{
    return Input::gestureSwipeUpdate(*firstTouchpad(), event->delta, event->delta);
}

bool KWinInput::swipeGestureEnd(KWin::PointerSwipeGestureEndEvent *event)
{
    return Input::gestureSwipeEnd(*firstTouchpad(), false);
}

bool KWinInput::swipeGestureCancelled(KWin::PointerSwipeGestureCancelEvent *event)
{
    return Input::gestureSwipeEnd(*firstTouchpad(), true);
}

InputDevice *KWinInput::firstTouchpad()
{
    for (const auto &[_, device] : m_devices) {
        if (device->touchpad()) {
            return device;
        }
    }
    return {};
}

void KWinInput::kwinDeviceAdded(KWin::InputDevice *kwinDevice)
{
    auto *device = new InputDevice(kwinDevice->name(),
                                   kwinDevice->isKeyboard(),
                                   kwinDevice->isPointer(),
                                   kwinDevice->isLidSwitch() || kwinDevice->isTabletModeSwitch(),
                                   kwinDevice->isTabletPad(),
                                   kwinDevice->isTabletTool(),
                                   kwinDevice->isTouch(),
                                   kwinDevice->isTouchpad());
    addDevice(*device);
    m_devices[kwinDevice] = device;
}

void KWinInput::kwinDeviceRemoved(const KWin::InputDevice *kwinDevice)
{
    auto *mutableKwinDevice = const_cast<KWin::InputDevice *>(kwinDevice);
    if (mutableKwinDevice == m_lastKeyboardDevice) {
        m_lastKeyboardDevice = {};
    }
    if (mutableKwinDevice == m_lastPointerDevice) {
        m_lastPointerDevice = {};
    }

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