/**
 * Test suite for the AudioCore class.
 */

#include <gtest/gtest.h>
#include "AudioCore.h"

// Test fixture for MagCalibration tests
class AudioFixture : public ::testing::Test {
protected:
    // This member variable is available in every test using this fixture.
    // It is default-constructed when the fixture is created for each test.
  AudioCore audio;

  // SetUp() is called before each test.
  // Use this to set up any common initialization, if needed.
  void SetUp() override {
  }
};

TEST_F(AudioFixture, CanInstantiate) {
  SUCCEED(); // If we reach this point, instantiation succeeded.
}

TEST_F(AudioFixture, GetGainValueMatchesEveryStandardPercentage) {
  constexpr int8_t expected[21] = {
    -60, -43, -33, -27, -23, -20, -17, -15, -13, -12, -10,
    -9, -8, -7, -6, -5, -4, -3, -2, -1, 0
  };

  for(uint16_t percentage = 0; percentage <= 100; percentage++) {
    const uint16_t roundedPercentage = ((percentage + 2) / 5) * 5;
    SCOPED_TRACE(percentage);
    EXPECT_EQ(expected[roundedPercentage / 5], AudioCore::getGainValue(percentage));
  }
}

TEST_F(AudioFixture, GetGainValueMatchesEveryBoostedPercentage) {
  constexpr int8_t expected[21] = {
    -60, -33, -23, -17, -13, -10, -7, -5, -3, -2, 0,
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10
  };

  for(uint16_t percentage = 0; percentage <= 100; percentage++) {
    const uint16_t roundedPercentage = ((percentage + 2) / 5) * 5;
    SCOPED_TRACE(percentage);
    EXPECT_EQ(expected[roundedPercentage / 5], AudioCore::getGainValue(percentage, true));
  }
}

TEST_F(AudioFixture, GetGainValueClampsEveryPercentageAboveOneHundred) {
  for(uint16_t percentage = 101; percentage <= 255; percentage++) {
    SCOPED_TRACE(percentage);
    EXPECT_EQ(0, AudioCore::getGainValue(percentage));
    EXPECT_EQ(10, AudioCore::getGainValue(percentage, true));
  }
}

TEST_F(AudioFixture, GetVolumePercentageMatchesEveryStandardGain) {
  constexpr uint8_t expected[44] = {
    100, 95, 90, 85, 80, 75, 70, 65, 60, 55, 50,
    0, 45, 40, 0, 35, 0, 30, 0, 0, 25, 0, 0, 20,
    0, 0, 0, 15, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 5
  };

  for(int gain = -128; gain <= 127; gain++) {
    const uint8_t expectedPercentage = gain < -43 ? 0 :
      gain > 0 ? 100 : expected[-gain];
    SCOPED_TRACE(gain);
    EXPECT_EQ(expectedPercentage, AudioCore::getVolumePercentage(static_cast<int8_t>(gain)));
  }
}

TEST_F(AudioFixture, GetVolumePercentageMatchesEveryBoostedGain) {
  constexpr uint8_t expectedPositive[11] = {
    50, 55, 60, 65, 70, 75, 80, 85, 90, 95, 100
  };
  constexpr uint8_t expectedNegative[34] = {
    50, 0, 45, 40, 0, 35, 0, 30, 0, 0, 25, 0, 0, 20,
    0, 0, 0, 15, 0, 0, 0, 0, 0, 10, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 5
  };

  for(int gain = -128; gain <= 127; gain++) {
    const uint8_t expectedPercentage = gain > 10 ? 100 :
      gain > 0 ? expectedPositive[gain] :
      gain < -33 ? 0 : expectedNegative[-gain];
    SCOPED_TRACE(gain);
    EXPECT_EQ(expectedPercentage, AudioCore::getVolumePercentage(static_cast<int8_t>(gain), true));
  }
}
