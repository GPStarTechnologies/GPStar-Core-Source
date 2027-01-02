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
  EXPECT_FALSE(vuMeter.isVUDisplayed());
}

TEST_F(VUMeterFixture, AcceptsValidThemesAndRetainsThemeOnInvalidInput) {
  EXPECT_EQ(vuMeter.getColorTheme(), VU_COLOR_THEME_DEFAULT);
  for(VUColorTheme i_theme : {VU_COLOR_THEME_DISABLED, VU_COLOR_THEME_DEFAULT, VU_COLOR_THEME_FLAMES, VU_COLOR_THEME_FROST}) {
    EXPECT_TRUE(vuMeter.setColorTheme(i_theme));
    EXPECT_EQ(vuMeter.getColorTheme(), i_theme);
  }

  EXPECT_FALSE(vuMeter.setColorTheme(255));
  EXPECT_EQ(vuMeter.getColorTheme(), VU_COLOR_THEME_FROST);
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
  EXPECT_EQ(vuMeter.getData().zone, 7);

  vuMeter.update(11, 1200);
  EXPECT_FLOAT_EQ(vuMeter.getData().peak, 28.5f);
  EXPECT_FLOAT_EQ(vuMeter.getData().floor, 10.55f);
  EXPECT_FLOAT_EQ(vuMeter.getData().kick, 0.0f);
  EXPECT_EQ(vuMeter.getData().zone, 0);
}

TEST_F(VUMeterFixture, MapsNormalizedReadingToEightZones) {
  vuMeter.f_peak_decay_per_sec = 0.0f;
  vuMeter.f_floor_recover_per_sec = 0.0f;
  vuMeter.f_min_span = 100.0f;
  vuMeter.f_kick_vu_delta_threshold = 256.0f;

  const uint8_t i_readings[VU_ZONE_COUNT] = {0, 13, 25, 38, 50, 63, 75, 88};
  for(uint8_t i_zone = 0; i_zone < VU_ZONE_COUNT; i_zone++) {
    vuMeter.update(i_readings[i_zone], 100 + i_zone * 100);
    EXPECT_EQ(vuMeter.getData().zone, i_zone);
  }
}

TEST_F(VUMeterFixture, CalculatesFullScaleDecibels) {
  vuMeter.update(100, 100);
  EXPECT_FLOAT_EQ(vuMeter.getData().db, 0.0f);
}

TEST_F(VUMeterFixture, ClampsFullScaleToAtLeastOne) {
  for(float f_full_scale : {0.0f, -1.0f, 0.5f}) {
    vuMeter.f_vu_full_scale = f_full_scale;
    vuMeter.update(1, 100);
    EXPECT_FLOAT_EQ(vuMeter.f_vu_full_scale, 1.0f);
    EXPECT_FLOAT_EQ(vuMeter.getData().db, 0.0f);
  }
}

TEST_F(VUMeterFixture, UsesZeroPositionForZeroSpan) {
  for(float f_min_span : {0.0f, -1.0f}) {
    VUMeter meter;
    meter.f_min_span = f_min_span;
    meter.update(10, 100);
    EXPECT_FLOAT_EQ(meter.getData().position, 0.0f);
    EXPECT_EQ(meter.getData().zone, 0);
  }
}

TEST(VUMeterConfigurationTest, UsesRuntimeTuningValues) {
  VUMeter meter;
  meter.f_vu_full_scale = 200.0f;
  meter.f_db_floor = -60.0f;
  meter.f_peak_decay_per_sec = 4.0f;
  meter.f_floor_recover_per_sec = 2.0f;
  meter.f_min_span = 20.0f;
  meter.f_kick_vu_delta_threshold = 12.0f;
  meter.f_kick_boost = 0.2f;
  meter.f_kick_decay_per_sec = 1.0f;

  meter.update(0, 100);
  EXPECT_FLOAT_EQ(meter.getData().db, -60.0f);

  meter.update(10, 200);
  EXPECT_NEAR(meter.getData().db, -26.0206f, 0.0001f);
  EXPECT_FLOAT_EQ(meter.getData().floor, 0.2f);
  EXPECT_FLOAT_EQ(meter.getData().peak, 20.2f);
  EXPECT_FLOAT_EQ(meter.getData().kick, 0.0f);

  meter.f_kick_vu_delta_threshold = 4.0f;
  meter.update(20, 300);
  EXPECT_FLOAT_EQ(meter.getData().kick, 0.2f);

  meter.update(20, 400);
  EXPECT_FLOAT_EQ(meter.getData().kick, 0.1f);
}

TEST_F(VUMeterFixture, StoresReceivedValuesWithoutRecalculating) {
  vuMeter.setData(25, 4, 128);
  EXPECT_EQ(vuMeter.getData().vu, 25);
  EXPECT_EQ(vuMeter.getData().zone, 4);
  EXPECT_FLOAT_EQ(vuMeter.getData().position, 128.0f / 255.0f);
  EXPECT_FLOAT_EQ(vuMeter.getData().db, 0.0f);

  vuMeter.setData(100, 7, 255);
  EXPECT_EQ(vuMeter.getData().prev_vu, 25);
  EXPECT_EQ(vuMeter.getData().vu, 100);
  EXPECT_EQ(vuMeter.getData().zone, 7);
  EXPECT_FLOAT_EQ(vuMeter.getData().position, 1.0f);

  vuMeter.setData(0, 0, 0);
  EXPECT_EQ(vuMeter.getData().prev_vu, 100);
  EXPECT_FLOAT_EQ(vuMeter.getData().position, 0.0f);
}

TEST_F(VUMeterFixture, ReturnsReceivedPositionAsByte) {
  for(uint8_t i_pos : {0, 1, 128, 254, 255}) {
    vuMeter.setData(25, 4, i_pos);
    EXPECT_EQ(vuMeter.getPosition(), i_pos);
  }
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

TEST_F(VUMeterFixture, DisabledThemeHidesSegmentsWithoutStoppingUpdates) {
  vuMeter.setData(100, 5, 255);
  vuMeter.updateDisplayPosition(100, 0, 0);
  EXPECT_EQ(vuMeter.getDisplaySegments(5), 5);

  ASSERT_TRUE(vuMeter.setColorTheme(VU_COLOR_THEME_DISABLED));
  EXPECT_EQ(vuMeter.getDisplaySegments(0), 0);
  EXPECT_EQ(vuMeter.getDisplaySegments(5), 0);
  EXPECT_FALSE(vuMeter.setColorTheme(255));
  EXPECT_EQ(vuMeter.getColorTheme(), VU_COLOR_THEME_DISABLED);

  vuMeter.setData(50, 2, 128);
  vuMeter.updateDisplayPosition(200, 0, 0);
  EXPECT_EQ(vuMeter.getLevel(), 50);
  EXPECT_FLOAT_EQ(vuMeter.getDisplayPosition(), 128.0f / 255.0f);
  EXPECT_EQ(vuMeter.getDisplaySegments(5), 0);

  ASSERT_TRUE(vuMeter.setColorTheme(VU_COLOR_THEME_DEFAULT));
  EXPECT_EQ(vuMeter.getDisplaySegments(5), 3);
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
