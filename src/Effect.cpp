#include "Effect.h"
#include "KWinInput.h"
#include <QDir>
#include <inputactions/InputActionsHost.h>

namespace InputActions
{

Effect::Effect()
{
    m_host = std::make_unique<InputActionsHost>([]() {
        return std::make_unique<KWinInput>();
    });
}

Effect::~Effect() = default;

}