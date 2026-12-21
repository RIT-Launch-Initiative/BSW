#include <math.h>
#include <unity.h>

#include "drop_logic.h"

static const DropConfig CONFIG{true, 10000, 3};
static const Geofence FENCE{43.084f, -77.676f, 1000, 500, 5000};

static GnssData gnss;
static SensingData sensing;

// Healthy sensors on the ground at the center of FENCE
void setUp() {
    gnss = GnssData{"12:00:00", 43.084, -77.676, 160, true, true};
    sensing = SensingData{40, 20, 995, 160, 20, true};
}

void tearDown() {}

static DropReason check(const Geofence* fences = &FENCE, size_t count = 1) {
    return evaluateDrop(gnss, sensing, fences, count, CONFIG);
}

static void test_no_drop_on_ground() { TEST_ASSERT_TRUE(check() == DropReason::None); }

static void test_drop_with_either_altitude() {
    sensing.baroAltitude = 1000;
    TEST_ASSERT_TRUE(check() == DropReason::Geofence);
    sensing.baroAltitude = 160;
    gnss.altitude = 1000;
    TEST_ASSERT_TRUE(check() == DropReason::Geofence);
}

static void test_no_drop_outside_radius() {
    sensing.baroAltitude = gnss.altitude = 1000;
    gnss.latitude += 0.01;  // ~1.1 km north
    TEST_ASSERT_TRUE(check() == DropReason::None);
}

static void test_missing_barometer_does_not_drop() {
    // What the MS56XX library reports when nothing is on the I2C bus
    sensing.pressure = 0;
    sensing.baroAltitude = 44330;
    TEST_ASSERT_FALSE(isPlausibleBaro(sensing.pressure, sensing.baroAltitude));
    sensing.baroValid = false;
    TEST_ASSERT_TRUE(check() == DropReason::None);
}

static void test_failsafe_works_with_one_sensor() {
    sensing.baroValid = false;
    gnss.altitude = 10000;
    TEST_ASSERT_TRUE(check() == DropReason::GlobalAltitude);

    sensing.baroValid = true;
    sensing.baroAltitude = 10000;
    gnss.locationValid = gnss.altitudeValid = false;
    TEST_ASSERT_TRUE(check() == DropReason::GlobalAltitude);
}

static void test_lost_fix_ignores_geofence() {
    sensing.baroAltitude = 1000;
    gnss.locationValid = false;
    TEST_ASSERT_TRUE(check() == DropReason::None);
}

static void test_missing_gps_altitude_is_not_zero_meters() {
    Geofence fromSeaLevel{43.084f, -77.676f, 1000, 0, 100};
    gnss.altitude = 0;
    gnss.altitudeValid = false;
    TEST_ASSERT_TRUE(check(&fromSeaLevel) == DropReason::None);
}

static void test_overlapping_geofences_are_all_checked() {
    Geofence stacked[] = {{43.084f, -77.676f, 1000, 500, 1000},
                          {43.084f, -77.676f, 1000, 3000, 4000}};
    sensing.baroAltitude = 3500;
    TEST_ASSERT_TRUE(check(stacked, 2) == DropReason::Geofence);
}

static void test_failsafe_can_be_disabled() {
    sensing.baroAltitude = 12000;
    DropConfig disabled{false, 10000, 3};
    TEST_ASSERT_TRUE(evaluateDrop(gnss, sensing, &FENCE, 1, disabled) == DropReason::None);
}

static void test_confirmer_needs_consecutive_samples() {
    DropConfirmer confirmer;
    TEST_ASSERT_FALSE(confirmer.update(true, 3));
    TEST_ASSERT_FALSE(confirmer.update(true, 3));
    TEST_ASSERT_FALSE(confirmer.update(false, 3));
    TEST_ASSERT_FALSE(confirmer.update(true, 3));
    TEST_ASSERT_FALSE(confirmer.update(true, 3));
    TEST_ASSERT_TRUE(confirmer.update(true, 3));
}

static void test_geofence_validation() {
    TEST_ASSERT_TRUE(isValidGeofence(FENCE));
    TEST_ASSERT_FALSE(isValidGeofence(Geofence{43, -77, 1000, 0, 0}));
    TEST_ASSERT_FALSE(isValidGeofence(Geofence{430, -77, 1000, 0, 100}));
    TEST_ASSERT_FALSE(isValidGeofence(Geofence{43, -77, 0, 0, 100}));
    TEST_ASSERT_FALSE(isValidGeofence(Geofence{NAN, -77, 1000, 0, 100}));
}

static void test_distance() {
    TEST_ASSERT_DOUBLE_WITHIN(5, 111195, distanceMeters(0, 0, 1, 0));
    TEST_ASSERT_DOUBLE_WITHIN(5, 111195, distanceMeters(0, 179.5, 0, -179.5));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_no_drop_on_ground);
    RUN_TEST(test_drop_with_either_altitude);
    RUN_TEST(test_no_drop_outside_radius);
    RUN_TEST(test_missing_barometer_does_not_drop);
    RUN_TEST(test_failsafe_works_with_one_sensor);
    RUN_TEST(test_lost_fix_ignores_geofence);
    RUN_TEST(test_missing_gps_altitude_is_not_zero_meters);
    RUN_TEST(test_overlapping_geofences_are_all_checked);
    RUN_TEST(test_failsafe_can_be_disabled);
    RUN_TEST(test_confirmer_needs_consecutive_samples);
    RUN_TEST(test_geofence_validation);
    RUN_TEST(test_distance);
    return UNITY_END();
}
