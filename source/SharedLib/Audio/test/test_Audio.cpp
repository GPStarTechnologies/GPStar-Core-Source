/**
 * Test suite for the Audio class.
 */

#include <gtest/gtest.h>
#include "Audio.h"

// Test fixture for MagCalibration tests
class AudioFixture : public ::testing::Test {
protected:
    // This member variable is available in every test using this fixture.
    // It is default-constructed when the fixture is created for each test.
  Audio audio;

  // SetUp() is called before each test.
  // Use this to set up any common initialization, if needed.
  void SetUp() override {
  }
};

TEST_F(AudioFixture, CanInstantiate) {
  SUCCEED(); // If we reach this point, instantiation succeeded.
}
