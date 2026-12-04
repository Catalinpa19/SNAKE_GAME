#include "screens/PauseOverlay.h"


#include <QLabel>
#include <QTest>

#include <gmock/gmock.h>

TEST(PauseOverlay, StartsHiddenAndSummaryShowsTheSettings)
{
    PauseOverlay overlay;
    EXPECT_TRUE(overlay.isHidden());

    overlay.setSummary("Classic", "Fast", "Large");

    auto* summary = overlay.findChild<QLabel*>("panelText");
    ASSERT_NE(summary, nullptr);
    EXPECT_THAT(summary->text().toStdString(),
                ::testing::AllOf(::testing::HasSubstr("Classic"), ::testing::HasSubstr("Fast"), ::testing::HasSubstr("Large")));
}

TEST(PauseOverlay, EscapeRequestsResume)
{
    PauseOverlay overlay;
    int requests = 0;
    QObject::connect(&overlay, &PauseOverlay::resumeRequested, &overlay, [&] { ++requests; });

    QTest::keyClick(&overlay, Qt::Key_Escape);

    EXPECT_EQ(requests, 1);
}