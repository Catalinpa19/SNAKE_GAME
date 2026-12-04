#include "screens/PauseOverlay.h"

#include "app/NumberFormat.h"
#include "app/SoundPlayer.h"
#include "app/Theme.h"
#include "widgets/MenuButton.h"
#include "widgets/MenuHeaderWidget.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QVBoxLayout>

namespace
{
const QColor kDim(0, 0, 0, 225);
} // namespace

PauseOverlay::PauseOverlay(SoundPlayer& sound, QWidget* parent)
    : QWidget(parent)
    , m_header(new MenuHeaderWidget(this))
    , m_summary(new QLabel(this))
    , m_soundTests(new QWidget(this))
    , m_primary(new MenuButton({}, QStringLiteral(":/icons/play.svg"), this))
{
    setFocusPolicy(Qt::StrongFocus);
    hide();

    m_summary->setObjectName(QStringLiteral("panelText"));
    m_summary->setAlignment(Qt::AlignCenter);

    auto* soundTests = new QHBoxLayout(m_soundTests);
    soundTests->setContentsMargins(0, 0, 0, 0);
    soundTests->setSpacing(Theme::Spacing);
    const auto addSoundTest = [&](const QString& text, Sound effect) {
        auto* button = new MenuButton(text, {}, m_soundTests);
        connect(button, &QAbstractButton::clicked, this, [&sound, effect] { sound.play(effect); });
        soundTests->addWidget(button);
    };
    addSoundTest(tr("Win"), Sound::Win);
    addSoundTest(tr("Lose"), Sound::Hurt);
    addSoundTest(tr("Eat"), Sound::Eat);

    auto* leave = new MenuButton(tr("Leave game"), QStringLiteral(":/icons/back.svg"), this);
    connect(m_primary, &QAbstractButton::clicked, this, [this] {
        if (m_finished)
            emit playAgainRequested();
        else
            emit resumeRequested();
    });
    connect(leave, &QAbstractButton::clicked, this, &PauseOverlay::leaveRequested);

    auto* content = new QWidget(this);
    content->setFixedWidth(Theme::PanelWidth);
    auto* contentLayout = new QVBoxLayout(content);
    contentLayout->setContentsMargins(0, 0, 0, 0);
    contentLayout->setSpacing(Theme::Spacing);
    contentLayout->addWidget(m_header);
    contentLayout->addWidget(m_summary);
    contentLayout->addWidget(m_soundTests);
    contentLayout->addWidget(m_primary);
    contentLayout->addWidget(leave);

    auto* layout = new QVBoxLayout(this);
    layout->addWidget(content, 0, Qt::AlignCenter);

    setFinished(false);
}

void PauseOverlay::setSummary(const QString& mode, const QString& speed, const QString& board)
{
    setFinished(false);
    m_summary->setText(tr("%1 mode  •  %2 speed  •  %3 board").arg(mode, speed, board));
}

void PauseOverlay::setResult(bool won, int score)
{
    setFinished(true);
    m_summary->setText((won ? tr("You win!  •  Score: %1") : tr("Game over  •  Score: %1")).arg(formatCount(score)));
}

void PauseOverlay::setFinished(bool finished)
{
    m_finished = finished;
    m_soundTests->setVisible(!finished);
    m_primary->setText(finished ? tr("Play again") : tr("Resume"));
}

void PauseOverlay::paintEvent(QPaintEvent*)
{
    QPainter(this).fillRect(rect(), kDim);
}

void PauseOverlay::keyPressEvent(QKeyEvent* event)
{
    if (event->key() != Qt::Key_Escape)
        QWidget::keyPressEvent(event);
    else if (m_finished)
        emit leaveRequested();
    else
        emit resumeRequested();
}

void PauseOverlay::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    setFocus();
}
