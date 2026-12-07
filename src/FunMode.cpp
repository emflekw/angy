#include "FunMode.h"

FunMode &FunMode::instance()
{
    static FunMode instance;
    return instance;
}

void FunMode::setWindowRunsAway(bool enabled)
{
    if (m_windowRunsAway == enabled)
        return;
    m_windowRunsAway = enabled;
    emit changed();
}

void FunMode::setNyaOnLoad(bool enabled)
{
    if (m_nyaOnLoad == enabled)
        return;
    m_nyaOnLoad = enabled;
    emit changed();
}

void FunMode::setShakeOnError(bool enabled)
{
    if (m_shakeOnError == enabled)
        return;
    m_shakeOnError = enabled;
    emit changed();
}

void FunMode::setPinkAddressBar(bool enabled)
{
    if (m_pinkAddressBar == enabled)
        return;
    m_pinkAddressBar = enabled;
    emit changed();
}
