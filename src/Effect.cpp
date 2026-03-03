#include "Effect.h"
#include "input/KWinInputBackend.h"
#include <QDir>
#include <inputactions/InputActionsHost.h>

namespace InputActions
{

Effect::Effect()
{
    m_host = std::make_unique<InputActionsHost>([]() {
        return std::make_unique<KWinInputBackend>();
    });
}

Effect::~Effect() = default;

}