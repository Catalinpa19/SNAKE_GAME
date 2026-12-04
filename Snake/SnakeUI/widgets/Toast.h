#pragma once

#include <QEasingCurve>
#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QLabel>
#include <QList>
#include <QVBoxLayout>
#include <QVariantAnimation>

// A short notification that slides and fades in at the top of its parent, waits and leaves the same way.
// Notifications that arrive meanwhile wait for their turn. It takes neither clicks nor keys, so the game
// goes on under it.
class Toast : public QFrame
{
public:
    Toast(const QString& heading, QWidget* parent)
        : QFrame(parent)
        , m_layout(new QVBoxLayout(this))
        , m_fade(new QGraphicsOpacityEffect(this))
    {
        setGraphicsEffect(m_fade);
        setObjectName(QStringLiteral("toast"));
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFixedWidth(kWidth);

        m_layout->setContentsMargins(kPadding, kPadding, kPadding, kPadding);
        auto* title = new QLabel(heading, this);
        title->setObjectName(QStringLiteral("toastHeading"));
        title->setAlignment(Qt::AlignCenter);
        m_layout->addWidget(title);

        // The animation counts the time; how far the notification is shown follows from it.
        m_clock.setDuration(kTotalMs);
        m_clock.setStartValue(0);
        m_clock.setEndValue(kTotalMs);
        QObject::connect(&m_clock, &QVariantAnimation::valueChanged, this,
                         [this](const QVariant& time) { place(shownAt(time.toInt())); });
        QObject::connect(&m_clock, &QVariantAnimation::finished, this, [this] { showNext(); });

        hide();
    }

    // Takes ownership of the content.
    void push(QWidget* content)
    {
        content->setParent(this);
        content->hide();
        m_waiting.append(content);
        if (m_clock.state() != QAbstractAnimation::Running)
            showNext();
    }

    // Keeps it centered when the parent changes size.
    void reposition() { place(m_shown); }

private:
    static constexpr int kWidth = 340;
    static constexpr int kPadding = 8;
    static constexpr int kTop = 8;
    static constexpr int kEnterMs = 450;
    static constexpr int kStayMs = 2600;
    static constexpr int kLeaveMs = 400;
    static constexpr int kTotalMs = kEnterMs + kStayMs + kLeaveMs;

    // 0 above the parent, 1 fully shown. It slows down as it arrives and speeds up as it leaves.
    static qreal shownAt(int time)
    {
        if (time < kEnterMs)
            return QEasingCurve(QEasingCurve::OutCubic).valueForProgress(static_cast<qreal>(time) / kEnterMs);
        const int leaving = time - kEnterMs - kStayMs;
        if (leaving <= 0)
            return 1.0;
        return 1.0 - QEasingCurve(QEasingCurve::InCubic).valueForProgress(static_cast<qreal>(leaving) / kLeaveMs);
    }

    void showNext()
    {
        if (m_content)
        {
            m_content->hide();
            m_content->deleteLater();
            m_content = nullptr;
        }
        if (m_waiting.isEmpty())
        {
            hide();
            return;
        }

        m_content = m_waiting.takeFirst();
        m_layout->addWidget(m_content);
        m_content->show();
        adjustSize();
        place(0.0);
        show();
        raise();
        m_clock.start();
    }

    void place(qreal shown)
    {
        m_shown = shown;
        m_fade->setOpacity(shown);
        move((parentWidget()->width() - width()) / 2, qRound(-height() + shown * (height() + kTop)));
    }

    QVBoxLayout* m_layout;
    QGraphicsOpacityEffect* m_fade;
    QWidget* m_content = nullptr;
    QList<QWidget*> m_waiting;
    QVariantAnimation m_clock;
    qreal m_shown = 0.0;
};
