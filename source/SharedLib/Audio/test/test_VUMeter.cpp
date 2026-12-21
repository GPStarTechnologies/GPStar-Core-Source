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
