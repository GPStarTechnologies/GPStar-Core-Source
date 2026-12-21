/**
 * Test suite for the VU meter.
 */

#include <gtest/gtest.h>
#include "VUMeter.h"

// Test fixture for MagCalibration tests
class VUMeterFixture : public ::testing::Test {
protected:
    // This member variable is available in every test using this fixture.
    // It is default-constructed when the fixture is created for each test.
  VUMeter vuMeter;

    // SetUp() is called before each test.
    // Use this to set up any common initialization, if needed.
    void SetUp() override {
    }
};

TEST_F(VUMeterFixture, CanInstantiate) {
    SUCCEED(); // If we reach this point, instantiation succeeded.
}

TEST_F(VUMeterFixture, IsInactiveByDefault) {
  EXPECT_FALSE(vuMeter.isVUActive());
}

TEST_F(VUMeterFixture, InitializesRangeAndDecibels) {
  vuMeter.update(0, 100);
  EXPECT_FLOAT_EQ(vuMeter.getData().db, -48.0f);
  EXPECT_FLOAT_EQ(vuMeter.getData().peak, 10.0f);
  EXPECT_FLOAT_EQ(vuMeter.getData().floor, 0.0f);
  EXPECT_FLOAT_EQ(vuMeter.getData().position, 0.0f);
  EXPECT_EQ(vuMeter.getData().zone, 0);
}

TEST_F(VUMeterFixture, TracksRangeAndDecaysKick) {
  vuMeter.update(10, 100);
  vuMeter.update(30, 200);
  EXPECT_EQ(vuMeter.getData().prev_vu, 10);
  EXPECT_FLOAT_EQ(vuMeter.getData().kick, 0.3f);
  EXPECT_FLOAT_EQ(vuMeter.getData().position, 1.0f);
  EXPECT_EQ(vuMeter.getData().zone, 5);

  vuMeter.update(11, 1200);
  EXPECT_FLOAT_EQ(vuMeter.getData().peak, 28.5f);
  EXPECT_FLOAT_EQ(vuMeter.getData().floor, 10.55f);
  EXPECT_FLOAT_EQ(vuMeter.getData().kick, 0.0f);
  EXPECT_EQ(vuMeter.getData().zone, 0);
}

TEST_F(VUMeterFixture, CalculatesFullScaleDecibels) {
  vuMeter.update(100, 100);
  EXPECT_FLOAT_EQ(vuMeter.getData().db, 0.0f);
}

TEST_F(VUMeterFixture, StoresReceivedValuesWithoutRecalculating) {
  vuMeter.setData(25, 4, 128);
  EXPECT_EQ(vuMeter.getData().vu, 25);
  EXPECT_EQ(vuMeter.getData().zone, 4);
  EXPECT_FLOAT_EQ(vuMeter.getData().position, 128.0f / 255.0f);
  EXPECT_FLOAT_EQ(vuMeter.getData().db, 0.0f);

  vuMeter.setData(100, 5, 255);
  EXPECT_EQ(vuMeter.getData().prev_vu, 25);
  EXPECT_EQ(vuMeter.getData().vu, 100);
  EXPECT_EQ(vuMeter.getData().zone, 5);
  EXPECT_FLOAT_EQ(vuMeter.getData().position, 1.0f);

  vuMeter.setData(0, 0, 0);
  EXPECT_EQ(vuMeter.getData().prev_vu, 100);
  EXPECT_FLOAT_EQ(vuMeter.getData().position, 0.0f);
}

TEST_F(VUMeterFixture, SmoothsDisplayAcrossFullRange) {
  vuMeter.setData(100, 5, 255);
  vuMeter.updateDisplayPosition(0, 50, 150);
  EXPECT_FLOAT_EQ(vuMeter.getDisplayPosition(), 0.0f);
  vuMeter.updateDisplayPosition(25, 50, 150);
  EXPECT_FLOAT_EQ(vuMeter.getDisplayPosition(), 0.5f);
  vuMeter.updateDisplayPosition(50, 50, 150);
  EXPECT_FLOAT_EQ(vuMeter.getDisplayPosition(), 1.0f);

  vuMeter.setData(0, 0, 0);
  vuMeter.updateDisplayPosition(125, 50, 150);
  EXPECT_FLOAT_EQ(vuMeter.getDisplayPosition(), 0.5f);
  vuMeter.updateDisplayPosition(200, 50, 150);
  EXPECT_FLOAT_EQ(vuMeter.getDisplayPosition(), 0.0f);
}

TEST_F(VUMeterFixture, MapsDisplayEndpointsToSegments) {
  EXPECT_EQ(vuMeter.getDisplaySegments(0), 0);
  EXPECT_EQ(vuMeter.getDisplaySegments(5), 1);
  EXPECT_EQ(vuMeter.getDisplaySegments(28), 1);
  EXPECT_EQ(vuMeter.getDisplaySegments(30), 1);

  vuMeter.setData(100, 5, 255);
  vuMeter.updateDisplayPosition(100, 50, 150);
  vuMeter.updateDisplayPosition(150, 50, 150);
  EXPECT_EQ(vuMeter.getDisplaySegments(5), 5);
  EXPECT_EQ(vuMeter.getDisplaySegments(28), 28);
  EXPECT_EQ(vuMeter.getDisplaySegments(30), 30);
}

TEST_F(VUMeterFixture, DisplaySmoothingStopsAtIntermediateTarget) {
  vuMeter.setData(50, 2, 128);
  vuMeter.updateDisplayPosition(100, 50, 150);
  vuMeter.updateDisplayPosition(200, 50, 150);
  EXPECT_FLOAT_EQ(vuMeter.getDisplayPosition(), 128.0f / 255.0f);

  vuMeter.setData(0, 0, 0);
  vuMeter.updateDisplayPosition(300, 50, 150);
  EXPECT_FLOAT_EQ(vuMeter.getDisplayPosition(), 0.0f);
}
