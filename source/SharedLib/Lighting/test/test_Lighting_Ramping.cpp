/**
 * Fade and speed ramp tests for the Lighting library.
 */

#include <gtest/gtest.h>
#include "Lighting.h"

static uint32_t i_fake_millis = 0;

unsigned long millis() {
    return i_fake_millis;
}

class LightingRampingFixture : public ::testing::Test {
protected:
    void SetUp() override {
        i_fake_millis = 0;
    }
};

struct RampPatternCase {
    RAMP_PATTERN pattern;
    double progress[3];
};

// Expected quarter, half, and three-quarter progress from the original Ramp formulas.
static const RampPatternCase ramp_pattern_cases[] = {
    {LINEAR,        {0.25,         0.5,          0.75}},
    {CIRCULAR_IN,   {0.0317541634, 0.1339745962, 0.3385621722}},
    {CIRCULAR_OUT,  {0.6614378278, 0.8660254038, 0.9682458366}},
    {QUADRATIC_IN,  {0.0625,       0.25,         0.5625}},
    {QUADRATIC_OUT, {0.4375,       0.75,         0.9375}},
    {QUARTIC_IN,    {0.00390625,   0.0625,       0.31640625}},
    {QUARTIC_OUT,   {0.68359375,   0.9375,       0.99609375}}
};

template<typename Ramp, typename Level>
void expectRampPatternsInBothDirections(Level low, Level high) {
    for(const auto& test_case : ramp_pattern_cases) {
        SCOPED_TRACE(static_cast<int>(test_case.pattern));
        for(bool increasing : {true, false}) {
            SCOPED_TRACE(increasing ? "increasing" : "decreasing");
            const Level start = increasing ? low : high;
            const Level target = increasing ? high : low;
            i_fake_millis = 0;
            Ramp ramp;
            ramp.init(start);
            ramp.update(target, 100, test_case.pattern);
            EXPECT_TRUE(ramp.isRunning());
            EXPECT_EQ(ramp.update(), start);

            for(uint8_t i = 0; i < 3; i++) {
                i_fake_millis = (i + 1) * 25;
                const double expected = start +
                    (static_cast<double>(target) - start) * test_case.progress[i];
                EXPECT_NEAR(ramp.update(), expected, 1.01);
            }

            i_fake_millis = 100;
            EXPECT_EQ(ramp.update(), target);
            EXPECT_TRUE(ramp.isFinished());
        }
    }
}

template<typename Ramp, typename Level>
void expectRetargetWithNewDurationAndPattern(Level high, Level midpoint, Level quarter, Level half) {
    Ramp ramp;
    ramp.init(0);
    ramp.update(high, 100, LINEAR);

    i_fake_millis = 50;
    ASSERT_EQ(ramp.update(), midpoint);

    i_fake_millis = 55;
    ramp.update(0, 200, QUADRATIC_IN);
    EXPECT_EQ(ramp.update(), midpoint);
    i_fake_millis = 64;
    EXPECT_EQ(ramp.update(), midpoint);
    i_fake_millis = 105;
    EXPECT_EQ(ramp.update(), quarter);
    i_fake_millis = 155;
    EXPECT_EQ(ramp.update(), half);
    i_fake_millis = 255;
    EXPECT_EQ(ramp.update(), 0);
    EXPECT_TRUE(ramp.isFinished());
}

TEST_F(LightingRampingFixture, SpeedRampUpdatesAndRetargetsFromLastValue) {
    i_fake_millis = 1000;
    SpeedRamp ramp;
    ramp.init(60000);
    ramp.update(1000, 100);

    i_fake_millis = 1009;
    EXPECT_EQ(ramp.update(), 60000);
    i_fake_millis = 1050;
    EXPECT_EQ(ramp.update(), 30500);

    ramp.update(65000, 100);
    i_fake_millis = 1100;
    EXPECT_EQ(ramp.update(), 47750);
    i_fake_millis = 1150;
    EXPECT_EQ(ramp.update(), 65000);
    EXPECT_TRUE(ramp.isFinished());
}

TEST_F(LightingRampingFixture, SpeedRampFollowsAllPatternsInBothDirections) {
    expectRampPatternsInBothDirections<SpeedRamp>(uint16_t{1000}, uint16_t{61000});
}

TEST_F(LightingRampingFixture, FadeRampFollowsAllPatternsInBothDirections) {
    expectRampPatternsInBothDirections<FadeRamp>(uint8_t{20}, uint8_t{220});
}

TEST_F(LightingRampingFixture, SpeedRampRetargetsBetweenUpdatesWithNewDurationAndPattern) {
    expectRetargetWithNewDurationAndPattern<SpeedRamp>(
        uint16_t{20000}, uint16_t{10000}, uint16_t{9375}, uint16_t{7500});
}

TEST_F(LightingRampingFixture, FadeRampRetargetsBetweenUpdatesWithNewDurationAndPattern) {
    expectRetargetWithNewDurationAndPattern<FadeRamp>(
        uint8_t{200}, uint8_t{100}, uint8_t{93}, uint8_t{75});
}

TEST_F(LightingRampingFixture, SpeedRampSwitchesFromAfterlifeStartupToFrozenEmpireShutdown) {
    SpeedRamp ramp;
    ramp.init(300);
    ramp.update(5, 6000, QUARTIC_OUT);
    i_fake_millis = 3000;
    const uint16_t current = ramp.update();
    ASSERT_EQ(current, 23);

    ramp.init(current);
    ramp.update(300, 2625, QUARTIC_IN);
    i_fake_millis = 4050;
    EXPECT_EQ(ramp.update(), 30);
    i_fake_millis = 5620;
    EXPECT_EQ(ramp.update(), 297);
    i_fake_millis = 5625;
    EXPECT_EQ(ramp.update(), 297);
    EXPECT_TRUE(ramp.isRunning());
    i_fake_millis = 5630;
    EXPECT_EQ(ramp.update(), 300);
    EXPECT_TRUE(ramp.isFinished());
}

TEST_F(LightingRampingFixture, FadeRampCompletesOneMillisecondFadeOnFirstUpdateInterval) {
    FadeRamp ramp;
    ramp.init(0);
    ramp.update(200, 1, CIRCULAR_IN);

    i_fake_millis = 1;
    EXPECT_EQ(ramp.update(), 0);
    EXPECT_TRUE(ramp.isRunning());
    i_fake_millis = 10;
    EXPECT_EQ(ramp.update(), 200);
    EXPECT_TRUE(ramp.isFinished());
}

TEST_F(LightingRampingFixture, SpeedRampHandlesZeroDurationResetAndClockRollover) {
    i_fake_millis = UINT32_MAX - 4;
    SpeedRamp ramp;
    ramp.init(1000);
    ramp.update(0, 20);
    i_fake_millis = 5;
    EXPECT_EQ(ramp.update(), 500);

    ramp.reset(400);
    EXPECT_TRUE(ramp.isFinished());
    EXPECT_EQ(ramp.update(), 400);

    ramp.update(65535, 0);
    EXPECT_TRUE(ramp.isFinished());
    EXPECT_EQ(ramp.update(), 65535);
}

TEST_F(LightingRampingFixture, FadeRampHandlesLinearRetargetingAndCompletion) {
    FadeRamp ramp;
    ramp.init(0);
    ramp.update(200, 100);

    i_fake_millis = 9;
    EXPECT_EQ(ramp.update(), 0);
    i_fake_millis = 50;
    EXPECT_EQ(ramp.update(), 100);

    ramp.update(0, 100);
    i_fake_millis = 100;
    EXPECT_EQ(ramp.update(), 50);
    i_fake_millis = 150;
    EXPECT_EQ(ramp.update(), 0);
    EXPECT_TRUE(ramp.isFinished());
}

TEST_F(LightingRampingFixture, FadeRampUsesCircularEasingInBothDirections) {
    FadeRamp ramp;
    ramp.init(0);
    ramp.update(200, 100, CIRCULAR_IN);
    i_fake_millis = 50;
    EXPECT_EQ(ramp.update(), 26);

    ramp.init(200);
    ramp.update(0, 100, CIRCULAR_OUT);
    i_fake_millis = 100;
    EXPECT_EQ(ramp.update(), 26);
}

TEST_F(LightingRampingFixture, FadeRampResetAndZeroDurationStopTheRamp) {
    FadeRamp ramp;
    ramp.init(20);
    ramp.update(200, 100);
    ramp.reset(30);
    EXPECT_TRUE(ramp.isFinished());
    EXPECT_EQ(ramp.update(), 30);

    ramp.update(180, 0);
    EXPECT_TRUE(ramp.isFinished());
    EXPECT_EQ(ramp.update(), 180);
}
