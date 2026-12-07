#ifndef FUNMODE_H
#define FUNMODE_H

#include <QObject>

// Session-only "смешнявки".  Nothing here is written to QSettings: every
// restart of Angy turns all of them off again.
class FunMode : public QObject
{
    Q_OBJECT

public:
    static FunMode &instance();

    bool windowRunsAway() const { return m_windowRunsAway; }
    void setWindowRunsAway(bool enabled);

    bool nyaOnLoad() const { return m_nyaOnLoad; }
    void setNyaOnLoad(bool enabled);

    bool shakeOnError() const { return m_shakeOnError; }
    void setShakeOnError(bool enabled);

    bool pinkAddressBar() const { return m_pinkAddressBar; }
    void setPinkAddressBar(bool enabled);

signals:
    void changed();

private:
    explicit FunMode(QObject *parent = nullptr) : QObject(parent) {}

    bool m_windowRunsAway = false;
    bool m_nyaOnLoad = false;
    bool m_shakeOnError = false;
    bool m_pinkAddressBar = false;
};

#endif // FUNMODE_H
