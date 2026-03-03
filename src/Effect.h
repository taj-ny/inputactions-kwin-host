#pragma once

#include "effect/effect.h"

namespace InputActions
{

class InputActionsHost;

class Effect : public KWin::Effect
{
public:
    Effect();
    ~Effect() override;

    static bool supported() { return true; }
    static bool enabledByDefault() { return false; }

    bool isActive() const override { return false; }
    bool blocksDirectScanout() const override { return false; }

private:
    std::unique_ptr<InputActionsHost> m_host;
};

}