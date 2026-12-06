#pragma once

#include "cursor.h"
#include "input.h"
#include "input_event_spy.h"
#include <inputactions/input/InputBackend.h>

namespace InputActions
{

class KWinInputDevice;

class KWinInputBackend
    : public InputBackend
    , public KWin::InputEventFilter
{
public:
    KWinInputBackend();
    ~KWinInputBackend() override;

    void reset() final;

    bool keyboardKey(KWin::KeyboardKeyEvent *event) override;
    bool pointerButton(KWin::PointerButtonEvent *event) override;
    bool pointerFrame() override;
    bool pointerMotion(KWin::PointerMotionEvent *event) override;

protected:
    void doInitialize() override;
    void doEmitSyntheticEvent(const InputEvent &event) override;

private:
    void kwinDeviceAdded(KWin::InputDevice *kwinDevice);
    void kwinDeviceRemoved(const KWin::InputDevice *kwinDevice);
    std::shared_ptr<KWinInputDevice> findDevice(KWin::InputDevice *kwinDevice);

    void onCursorPositionChanged(const QPointF &newPosition);

    KWin::InputRedirection *m_input;
    std::vector<std::shared_ptr<KWinInputDevice>> m_devices;

    KWin::Cursor *m_cursor;
    QPointF m_currentCursorPosition;
    QPointF m_previousCursorPosition;

    KWin::InputDevice *m_lastPointerDevice{};
};

}