#pragma once

#include <QWidget>

class MenuHeaderWidget;
class MenuButton;
class QLabel;
class SoundPlayer;

// Dims the whole window over a paused or a finished round. Paused: the round info with Resume / Leave game,
// plus the Win, Lose and Eat buttons that only play the sounds. Finished: the result with Play again.
class PauseOverlay : public QWidget
{
    Q_OBJECT

public:
    PauseOverlay(SoundPlayer& sound, QWidget* parent = nullptr);

    MenuHeaderWidget* header() const { return m_header; }
    void setSummary(const QString& mode, const QString& speed, const QString& board); // paused round
    void setResult(bool won, int score);                                             // finished round

signals:
    void resumeRequested();
    void playAgainRequested();
    void leaveRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void showEvent(QShowEvent* event) override;

private:
    void setFinished(bool finished);

    MenuHeaderWidget* m_header;
    QLabel* m_summary;
    QWidget* m_soundTests;
    MenuButton* m_primary; // Resume or Play again
    bool m_finished = false;
};
