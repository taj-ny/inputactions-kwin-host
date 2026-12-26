#pragma once

#include "cursor.h"
#include "input.h"
#include "input_event_spy.h"
#include <inputactions/input/Input.h>

namespace InputActions
{

class KWinInputDevice;

class KWinInput
    : public Input
    , public KWin::InputEventFilter
{
public:
    KWinInput();
    ~KWinInput() override;

    void reset() final;

    bool holdGestureBegin(KWin::PointerHoldGestureBeginEvent *event) override;
    bool holdGestureEnd(KWin::PointerHoldGestureEndEvent *event) override;
    bool holdGestureCancelled(KWin::PointerHoldGestureCancelEvent *event) override;

    bool keyboardKey(KWin::KeyboardKeyEvent *event) override;

    bool pinchGestureBegin(KWin::PointerPinchGestureBeginEvent *event) override;
    bool pinchGestureUpdate(KWin::PointerPinchGestureUpdateEvent *event) override;
    bool pinchGestureEnd(KWin::PointerPinchGestureEndEvent *event) override;
    bool pinchGestureCancelled(KWin::PointerPinchGestureCancelEvent *event) override;

    bool pointerAxis(KWin::PointerAxisEvent *event) override;
    bool pointerButton(KWin::PointerButtonEvent *event) override;
    bool pointerFrame() override;
    bool pointerMotion(KWin::PointerMotionEvent *event) override;

    bool swipeGestureBegin(KWin::PointerSwipeGestureBeginEvent *event) override;
    bool swipeGestureUpdate(KWin::PointerSwipeGestureUpdateEvent *event) override;
    bool swipeGestureEnd(KWin::PointerSwipeGestureEndEvent *event) override;
    bool swipeGestureCancelled(KWin::PointerSwipeGestureCancelEvent *event) override;

protected:
    void doInitialize() override;
    void doEmitSyntheticEvent(const InputEvent &event) override;

private:
    InputDevice *firstTouchpad();

    void kwinDeviceAdded(KWin::InputDevice *kwinDevice);
    void kwinDeviceRemoved(const KWin::InputDevice *kwinDevice);

    void onCursorPositionChanged(const QPointF &newPosition);

    KWin::InputRedirection *m_input;
    std::map<KWin::InputDevice *, InputDevice *> m_devices;

    KWin::Cursor *m_cursor;
    QPointF m_currentCursorPosition;
    QPointF m_previousCursorPosition;

    KWin::InputDevice *m_lastKeyboardDevice{};
    KWin::InputDevice *m_lastPointerDevice{};
};

}