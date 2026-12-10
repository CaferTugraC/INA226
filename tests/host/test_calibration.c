#include "mock_i2c.h"
#include "test_ina226.h"
#include "unity.h"
#include "ina226.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

void setUp(void) {
    Mock_I2C_Reset();
}

void tearDown(void) {}

// =========================================================================
// Tests for INA226_Calibrate
// =========================================================================

void test_INA226_Calibrate_Should_Return_Invalid_Param_Error_On_Null_Pointer(void) {
    ina226_handle_t sensor_non_init = {0};

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Calibrate(NULL, 100U));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Calibrate(&sensor_non_init, 100U));
}

void test_INA226_Calibrate_Should_Return_Invalid_Param_Error_On_Zero_Values(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Calibrate(&sensor, 0U));
    TEST_ASSERT_EQUAL_UINT32(0U, sensor.current_lsb_q16_16_uA);
}

void test_INA226_Calibrate_Should_Calculate_Correct_Values(void) {
    // Case 1: 100 uA LSB, 100,000 uOhm (100 mOhm) -> CAL = 512 (exact)
    ina226_config_t cfg1 = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor1 = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor1, &cfg1));
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Calibrate(&sensor1, 100U),
        "INA226_Calibrate did not return INA226_OK for 100mOhm / 100uA."
    );
    TEST_ASSERT_EQUAL_HEX16(512U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_UINT32(Q16_16_FROM_INT(100U), sensor1.current_lsb_q16_16_uA);

    // Case 2: 1000 uA LSB, 2,000 uOhm (2 mOhm) -> CAL = 2560 (exact, Datasheet Table 1)
    ina226_config_t cfg2 = Make_Mock_Config(0x40U, 2000U);
    ina226_handle_t sensor2 = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor2, &cfg2));
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Calibrate(&sensor2, 1000U),
        "INA226_Calibrate did not return INA226_OK for 2mOhm / 1000uA."
    );
    TEST_ASSERT_EQUAL_HEX16(2560U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_UINT32(Q16_16_FROM_INT(1000U), sensor2.current_lsb_q16_16_uA);

    // Case 3: Boundary case - maximum valid CAL = 32767 (0x7FFF, bit 15 is 0)
    // 1 uA LSB, 156,255 uOhm -> 5.12e9 / 156255 = 32766.95 -> rounds to 32767
    // Actual Current_LSB = 5.12e9 * 65536 / (32767 * 156255) = 65535.9029... (Q16.16)
    ina226_config_t cfg3 = Make_Mock_Config(0x40U, 156255U);
    ina226_handle_t sensor3 = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor3, &cfg3));
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Calibrate(&sensor3, 1U),
        "INA226_Calibrate did not return INA226_OK for maximum valid CAL (32767)."
    );
    TEST_ASSERT_EQUAL_HEX16(32767U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_UINT32_WITHIN(1U, 65536U, sensor3.current_lsb_q16_16_uA);
}

void test_INA226_Calibrate_Should_BackCalculate_Actual_Q16_16_LSB_From_Rounded_Cal(void) {
    // Rshunt = 100,000 uOhm (0.1 Ohm), requested current_lsb = 1000 uA:
    // CAL_exact = 51.2 -> CAL = 51.
    // Actual Current_LSB = 5.12e9 / (51 * 100000) = 1003.9215686 uA -> Q16.16 = 65,793,003.92
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 1000U));
    TEST_ASSERT_EQUAL_HEX16(51U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_UINT32_WITHIN(1U, 65793004U, sensor.current_lsb_q16_16_uA);
}

void test_INA226_Calibrate_Should_Calculate_Correct_Values_For_All_Valid_Cal_Range(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    // Verify all 32,767 valid calibration register values (1 .. 0x7FFF)
    for (uint32_t expected_cal = 1U; expected_cal <= INA226_CALIBRATION_MAX_VAL; expected_cal++) {
        // For CAL = 1, product is 5.12e9 which exceeds UINT32_MAX for shunt when the LSB is 1 uA.
        // Using LSB = 2 uA yields shunt = 2.56e9 uOhm, fitting within uint32_t.
        uint32_t requested_lsb = (expected_cal == 1U) ? 2U : 1U;
        cfg.r_shunt_uOhm = (uint32_t)((5120000000ULL / expected_cal) / requested_lsb);

        uint64_t denom = (uint64_t)cfg.r_shunt_uOhm * (uint64_t)expected_cal;
        uint32_t expected_lsb_q16_16 = (uint32_t)(((5120000000ULL << 16U) + (denom / 2ULL)) / denom);

        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Calibrate(&sensor, requested_lsb),
            "INA226_Calibrate did not return INA226_OK in valid CAL range loop."
        );
        TEST_ASSERT_EQUAL_HEX16((uint16_t)expected_cal, mock_ina226_registers[INA226_CALIBRATION_REG]);
        TEST_ASSERT_UINT32_WITHIN(1U, expected_lsb_q16_16, sensor.current_lsb_q16_16_uA);
    }
}

void test_INA226_Calibrate_Should_Round_To_Nearest(void) {
    // 1000 uA LSB, 3000 uOhm -> 5.12e9 / 3e6 = 1706.666... -> rounds to 1707
    // Actual Current_LSB = 5.12e9 * 65536 / (1707 * 3000) = 65,523,202.50 (Q16.16)
    ina226_config_t cfg = Make_Mock_Config(0x40U, 3000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Calibrate(&sensor, 1000U),
        "INA226_Calibrate did not return INA226_OK for rounding test."
    );
    TEST_ASSERT_EQUAL_HEX16(1707U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_UINT32_WITHIN(1U, 65523202U, sensor.current_lsb_q16_16_uA);
}

void test_INA226_Calibrate_Should_Return_Invalid_Param_Error_On_Out_Of_Range_Cal(void) {
    // CAL = 32768 (0x8000): Bit 15 is set (reserved bit violation)
    // 1 uA LSB, 156,250 uOhm -> 5.12e9 / 156250 = 32768
    ina226_config_t cfg_bit15 = Make_Mock_Config(0x40U, 156250U);
    ina226_handle_t sensor_bit15 = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor_bit15, &cfg_bit15));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Calibrate(&sensor_bit15, 1U));

    // CAL > 0xFFFF: 1 uA LSB, 1 uOhm -> CAL = 5120000000 > 32767
    ina226_config_t cfg_overflow = Make_Mock_Config(0x40U, 1U);
    ina226_handle_t sensor_overflow = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor_overflow, &cfg_overflow));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Calibrate(&sensor_overflow, 1U));

    // CAL == 0: product too large
    ina226_config_t cfg_zero = Make_Mock_Config(0x40U, 4000000000UL);
    ina226_handle_t sensor_zero = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor_zero, &cfg_zero));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Calibrate(&sensor_zero, 4000000000UL));
}

void test_INA226_Calibrate_Should_Detect_Current_LSB_Q16_16_Overflow(void) {
    // current_lsb_q16_16_uA overflows uint32_t when actual Current_LSB >= 65536 uA
    // (equivalently CAL * Rshunt <= 78,125).
    // Case 1: Rshunt = 100 uOhm, current_lsb = 70000 uA -> CAL = 731,
    // actual_current_lsb_q16_16 ~= 4,590,209,576 > UINT32_MAX.
    ina226_config_t cfg_curr_ovf = Make_Mock_Config(0x40U, 100U);
    ina226_handle_t sensor_curr_ovf = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor_curr_ovf, &cfg_curr_ovf));
    mock_ina226_registers[INA226_CALIBRATION_REG] = 0x1234U;
    TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Calibrate(&sensor_curr_ovf, 70000U));
    TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_UINT32(0U, sensor_curr_ovf.current_lsb_q16_16_uA);

    // Case 2: Just above 32-bit wrap-around boundary (actual ~= 2^32 + 1.37e6).
    // Rshunt = 100 uOhm, current_lsb = 65536 uA -> CAL = 781 (CAL * Rshunt = 78,100 <= 78,125).
    mock_ina226_registers[INA226_CALIBRATION_REG] = 0x1234U;
    TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Calibrate(&sensor_curr_ovf, 65536U));
    TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_UINT32(0U, sensor_curr_ovf.current_lsb_q16_16_uA);

    // Case 3: Exact overflow threshold CAL * Rshunt == 78,125 (actual == 2^32 exactly).
    ina226_config_t cfg_exact_ovf = Make_Mock_Config(0x40U, 125U);
    ina226_handle_t sensor_exact_ovf = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor_exact_ovf, &cfg_exact_ovf));
    mock_ina226_registers[INA226_CALIBRATION_REG] = 0x1234U;
    TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Calibrate(&sensor_exact_ovf, 65536U));
    TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_UINT32(0U, sensor_exact_ovf.current_lsb_q16_16_uA);
}

void test_INA226_Calibrate_Should_Handle_Q16_16_Exact_Boundaries_And_Rounding_Edges(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    // Pre-calibrate to a non-zero state so error paths verify preservation of existing handle state.
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 100U));
    const uint32_t prev_valid_q16_16 = sensor.current_lsb_q16_16_uA;
    TEST_ASSERT_EQUAL_UINT32(Q16_16_FROM_INT(100U), prev_valid_q16_16);

    // CB-1: CAL = 1, r_shunt = 78125 -> CAL * r_shunt == 78125 (exact overflow: actual Q16.16 == 2^32).
    mock_ina226_registers[INA226_CALIBRATION_REG] = 0x1234U;
    cfg.r_shunt_uOhm = 78125U;
    TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Calibrate(&sensor, 65536U));
    TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_UINT32(prev_valid_q16_16, sensor.current_lsb_q16_16_uA);

    // CB-2: CAL = 1, r_shunt = 78126 -> CAL * r_shunt == 78126 (largest valid Q16.16 value).
    const uint64_t denom_78126 = 78126ULL;
    const uint32_t ref_max_q16_16 = (uint32_t)(((5120000000ULL << 16U) + (denom_78126 / 2ULL)) / denom_78126);
    cfg.r_shunt_uOhm = 78126U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 65535U));
    TEST_ASSERT_EQUAL_HEX16(1U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_UINT32_WITHIN(1U, ref_max_q16_16, sensor.current_lsb_q16_16_uA);

    // CB-3: CAL = 13021, r_shunt = 6 -> CAL * r_shunt == 78126 and cur_hi == 32767 (max cur_hi << 17).
    cfg.r_shunt_uOhm = 6U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 65535U));
    TEST_ASSERT_EQUAL_HEX16(13021U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_UINT32_WITHIN(1U, ref_max_q16_16, sensor.current_lsb_q16_16_uA);

    // CB-4: Rounding-induced overflow (requested current_lsb < 65536, but CAL rounds down to 78 -> 78000 <= 78125).
    cfg.r_shunt_uOhm = 100000U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 100U));
    mock_ina226_registers[INA226_CALIBRATION_REG] = 0x1234U;
    cfg.r_shunt_uOhm = 1000U;
    TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Calibrate(&sensor, 65500U));
    TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_UINT32(prev_valid_q16_16, sensor.current_lsb_q16_16_uA);

    // CB-5: Rounding-induced valid calibration (requested current_lsb == 65536, CAL rounds up to 8 -> 80000 > 78125).
    cfg.r_shunt_uOhm = 10000U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 65536U));
    TEST_ASSERT_EQUAL_HEX16(8U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_UINT32(Q16_16_FROM_INT(64000U), sensor.current_lsb_q16_16_uA);

    // CB-6: 32-bit intermediate sum ceiling stress (CAL = 32767, cur_rem = 32766 = CAL_MAX - 1).
    const uint64_t denom_cb6 = 32767ULL * 78128ULL;
    const uint32_t ref_cb6_q16_16 = (uint32_t)(((5120000000ULL << 16U) + (denom_cb6 / 2ULL)) / denom_cb6);
    cfg.r_shunt_uOhm = 78128U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 2U));
    TEST_ASSERT_EQUAL_HEX16(32767U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_UINT32_WITHIN(1U, ref_cb6_q16_16, sensor.current_lsb_q16_16_uA);
}

void test_INA226_Calibrate_Should_Accept_High_Current_LSB_Without_Power_LSB_Limit(void) {
    // Since Power_LSB is derived dynamically in 64-bit instead of stored in uint32_t,
    // Current_LSB > 2621.44 uA must succeed as long as Current_LSB fits in Q16.16 (< 65536 uA).
    // Case 1: Rshunt = 1000 uOhm, current_lsb = 3000 uA -> CAL = 1707,
    // actual_current_lsb_q16_16 ~= 196,569,607.5.
    ina226_config_t cfg_3mA = Make_Mock_Config(0x40U, 1000U);
    ina226_handle_t sensor_3mA = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor_3mA, &cfg_3mA));
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor_3mA, 3000U));
    TEST_ASSERT_EQUAL_HEX16(1707U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_UINT32_WITHIN(1U, 196569608U, sensor_3mA.current_lsb_q16_16_uA);

    // Case 2: High-current 0.5 mOhm shunt, 5 mA LSB -> CAL = 2048 (exact).
    ina226_config_t cfg_5mA = Make_Mock_Config(0x40U, 500U);
    ina226_handle_t sensor_5mA = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor_5mA, &cfg_5mA));
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor_5mA, 5000U));
    TEST_ASSERT_EQUAL_HEX16(2048U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_UINT32(Q16_16_FROM_INT(5000U), sensor_5mA.current_lsb_q16_16_uA);
}

void test_INA226_Calibrate_Should_Return_I2C_Error_On_Write_Fail(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    mock_i2c_write_fail = true;
    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Calibrate(&sensor, 100U));
    mock_i2c_write_fail = false;

    // Handle calibration fields must not be modified on I2C failure.
    TEST_ASSERT_EQUAL_UINT32(0U, sensor.current_lsb_q16_16_uA);
}

int main(void) {
    UNITY_BEGIN();

    // INA226_Calibrate
    RUN_TEST(test_INA226_Calibrate_Should_Return_Invalid_Param_Error_On_Null_Pointer);
    RUN_TEST(test_INA226_Calibrate_Should_Return_Invalid_Param_Error_On_Zero_Values);
    RUN_TEST(test_INA226_Calibrate_Should_Calculate_Correct_Values);
    RUN_TEST(test_INA226_Calibrate_Should_BackCalculate_Actual_Q16_16_LSB_From_Rounded_Cal);
    RUN_TEST(test_INA226_Calibrate_Should_Calculate_Correct_Values_For_All_Valid_Cal_Range);
    RUN_TEST(test_INA226_Calibrate_Should_Round_To_Nearest);
    RUN_TEST(test_INA226_Calibrate_Should_Return_Invalid_Param_Error_On_Out_Of_Range_Cal);
    RUN_TEST(test_INA226_Calibrate_Should_Detect_Current_LSB_Q16_16_Overflow);
    RUN_TEST(test_INA226_Calibrate_Should_Handle_Q16_16_Exact_Boundaries_And_Rounding_Edges);
    RUN_TEST(test_INA226_Calibrate_Should_Accept_High_Current_LSB_Without_Power_LSB_Limit);
    RUN_TEST(test_INA226_Calibrate_Should_Return_I2C_Error_On_Write_Fail);

    return UNITY_END();
}
