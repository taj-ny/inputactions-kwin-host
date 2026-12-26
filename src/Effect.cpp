#include "Effect.h"
#include "KWinInput.h"
#include <QDir>
#include <inputactions/InputActionsHost.h>

namespace InputActions
{

Effect::Effect()
{
    m_host = std::make_unique<InputActionsHost>("dev.taj-ny.inputactions-kwin-host", []() {
        return new KWinInput;
    });
}

Effect::~Effect() = default;

}