#pragma once

#include <QFrame>
#include <QLabel>
#include <QList>
#include <QVBoxLayout>
#include <QVariantAnimation>

// A short notification that slides in at the top of its parent, waits and slides out. Notifications that
// arrive meanwhile wait for their turn. It takes neither clicks nor keys, so the game goes on under it.
class Toast : public QFrame
{
public:
    Toast(const QString& heading, QWidget* parent)
        : QFrame(parent)
        , m_layout(new QVBoxLayout(this))
    {
        setObjectName(QStringLiteral("toast"));
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFixedWidth(kWidth);

        m_layout->setContentsMargins(kPadding, kPadding, kPadding, kPadding);
        auto* title = new QLabel(heading, this);
        title->setObjectName(QStringLiteral("toastHeading"));
        title->setAlignment(Qt::AlignCenter);
        m_layout->addWidget(title);

        m_slide.setDuration(kDurationMs);
        QObject::connect(&m_slide, &QVariantAnimation::valueChanged, this,
                         [this](const QVariant& shown) { place(shown.toReal()); });
        QObject::connect(&m_slide, &QVariantAnimation::finished, this, [this] { showNext(); });
        m_slide.setStartValue(0.0);
        m_slide.setKeyValueAt(kSlidePart, 1.0);
        m_slide.setKeyValueAt(1.0 - kSlidePart, 1.0);
        m_slide.setEndValue(0.0);

        hide();
    }

    // Takes ownership of the content.
    void push(QWidget* content)
    {
        content->setParent(this);
        content->hide();
        m_waiting.append(content);
        if (m_slide.state() != QAbstractAnimation::Running)
            showNext();
    }

    // Keeps it centered when the parent changes size.
    void reposition() { place(m_shown); }

private:
    static constexpr int kWidth = 340;
    static constexpr int kPadding = 8;
    static constexpr int kTop = 8;
    static constexpr int kDurationMs = 3200;
    static constexpr qreal kSlidePart = 0.08; // of the duration, for sliding in and for sliding out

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
        m_slide.start();
    }

    // shown goes from 0, above the parent, to 1, fully visible.
    void place(qreal shown)
    {
        m_shown = shown;
        move((parentWidget()->width() - width()) / 2, qRound(-height() + shown * (height() + kTop)));
    }

    QVBoxLayout* m_layout;
    QWidget* m_content = nullptr;
    QList<QWidget*> m_waiting;
    QVariantAnimation m_slide;
    qreal m_shown = 0.0;
};
