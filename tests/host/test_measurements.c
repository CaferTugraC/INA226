#include "mock_i2c.h"
#include "test_ina226.h"
#include "unity.h"
#include "ina226.h"
#include <stddef.h>
#include <stdint.h>

void setUp(void) {
    Mock_I2C_Reset();
}

void tearDown(void) {}

// =========================================================================
// Tests for INA226_Start_Continuous_Measurement
// =========================================================================

// =========================================================================
// Tests for INA226_Trigger_Measurement
// =========================================================================




// =========================================================================
// Tests for INA226_Read_Current
// =========================================================================

void test_INA226_Read_Current_Should_Return_Error_On_Invalid_Params(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    ina226_handle_t sensor_null_cfg = { .cfg = NULL, .current_lsb_q16_16_uA = Q16_16_FROM_INT(100U) };
    int32_t current_val = 0;

    // Sensor pointer is NULL.
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Current(NULL, &current_val));

    // Output pointer is NULL.
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Current(&sensor, NULL));

    // Both parameters are NULL.
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Current(NULL, NULL));

    // Uninitialized handle.
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Read_Current(&sensor_null_cfg, &current_val));
}

void test_INA226_Read_Current_Should_Return_Zero_When_Uncalibrated(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    int32_t current_val = 12345;

    mock_ina226_registers[INA226_CURRENT_REG] = 0U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Current(&sensor, &current_val));
    TEST_ASSERT_EQUAL_INT32(0, current_val);

    // Even if the register holds a non-zero value, zero LSB scales to 0 uA.
    mock_ina226_registers[INA226_CURRENT_REG] = 500U;
    current_val = 12345;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Current(&sensor, &current_val));
    TEST_ASSERT_EQUAL_INT32(0, current_val);
}

void test_INA226_Read_Current_Should_Handle_Large_Q16_16_Values_Without_Overflow(void) {
    // With Q16.16 uint32_t current_lsb_q16_16_uA (< 65536 uA/LSB), full-scale signed 16-bit
    // register readings fit within int32_t without overflowing.
    ina226_config_t cfg = Make_Mock_Config(0x40U, 1000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    sensor.current_lsb_q16_16_uA = Q16_16_FROM_INT(65535U);
    int32_t current_val = 0;

    // Maximum positive register value: 0x7FFF (32767) * 65535 uA = 2,147,385,345 uA.
    mock_ina226_registers[INA226_CURRENT_REG] = 0x7FFFU;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Current(&sensor, &current_val));
    TEST_ASSERT_EQUAL_INT32(2147385345, current_val);

    // Minimum negative register value: 0x8000 (-32768) * 65535 uA = -2,147,450,880 uA.
    mock_ina226_registers[INA226_CURRENT_REG] = 0x8000U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Current(&sensor, &current_val));
    TEST_ASSERT_EQUAL_INT32(-2147450880, current_val);

    // Type-maximum Q16.16 Current_LSB (UINT32_MAX = 65535.999985 uA) at full-scale positive/negative counts.
    sensor.current_lsb_q16_16_uA = UINT32_MAX;

    // 32767 * 4294967295 / 65536 = 2,147,418,111.5 -> 2,147,418,112 uA.
    mock_ina226_registers[INA226_CURRENT_REG] = 0x7FFFU;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Current(&sensor, &current_val));
    TEST_ASSERT_EQUAL_INT32(2147418112, current_val);

    // -32768 * 4294967295 / 65536 = -2,147,483,647.5 -> -2,147,483,648 uA (INT32_MIN).
    mock_ina226_registers[INA226_CURRENT_REG] = 0x8000U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Current(&sensor, &current_val));
    TEST_ASSERT_EQUAL_INT32(INT32_MIN, current_val);
}

void test_INA226_Read_Current_Should_Calculate_Correct_Values(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    int32_t current_val = 0;

    // 10 mOhm shunt, 500 uA LSB -> CAL = 5.12e9 / (500 * 10000) = 1024 (exact).
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 500U));

    // 1. Positive value read.
    // Register = 100 (0x0064) -> Expected: 100 * 500 = 50,000 uA.
    mock_ina226_registers[INA226_CURRENT_REG] = 100U;
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK,
        INA226_Read_Current(&sensor, &current_val),
        "INA226_Read_Current not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_INT32(50000, current_val);

    // 2. Negative value read (sign extension test).
    // Register = 0xFFFE (-2) -> Expected: -2 * 500 = -1000 uA.
    mock_ina226_registers[INA226_CURRENT_REG] = (uint16_t)((int16_t)-2);
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK,
        INA226_Read_Current(&sensor, &current_val),
        "INA226_Read_Current not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_INT32(-1000, current_val);

    // 3. Zero value read.
    // Register = 0 -> Expected: 0 uA.
    mock_ina226_registers[INA226_CURRENT_REG] = 0U;
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK,
        INA226_Read_Current(&sensor, &current_val),
        "INA226_Read_Current not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_INT32(0, current_val);
}

void test_INA226_Read_Current_Should_Apply_Fractional_Q16_16_LSB(void) {
    // Rshunt = 0.1 Ohm (100000 uOhm), requested current_lsb = 1000 uA.
    // CAL_exact = 51.2 -> CAL = 51.
    // Actual Current_LSB = 5.12e9 / (51 * 100000) = 1003.9215686... uA.
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    int32_t current_val = 0;

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 1000U));
    TEST_ASSERT_EQUAL_HEX16(51U, mock_ina226_registers[INA226_CALIBRATION_REG]);

    // 1000 counts * 1003.9215686 uA = 1,003,921.57 uA (vs uncompensated 1,000,000 uA).
    mock_ina226_registers[INA226_CURRENT_REG] = 1000U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Current(&sensor, &current_val));
    TEST_ASSERT_INT32_WITHIN(1, 1003922, current_val);

    // Negative direction: -1000 counts -> -1,003,921.57 uA.
    mock_ina226_registers[INA226_CURRENT_REG] = (uint16_t)((int16_t)-1000);
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Current(&sensor, &current_val));
    TEST_ASSERT_INT32_WITHIN(1, -1003922, current_val);

    // Exact half-LSB fraction: 100.5 uA in Q16.16.
    sensor.current_lsb_q16_16_uA = Q16_16_FROM_INT(100U) + (1UL << 15U);
    mock_ina226_registers[INA226_CURRENT_REG] = 10U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Current(&sensor, &current_val));
    TEST_ASSERT_EQUAL_INT32(1005, current_val);

    mock_ina226_registers[INA226_CURRENT_REG] = (uint16_t)((int16_t)-10);
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Current(&sensor, &current_val));
    TEST_ASSERT_EQUAL_INT32(-1005, current_val);
}

// =========================================================================
// Tests for INA226_Read_Power
// =========================================================================

void test_INA226_Read_Power_Should_Return_Error_On_Invalid_Params(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    ina226_handle_t sensor_null_cfg = { .cfg = NULL, .current_lsb_q16_16_uA = Q16_16_FROM_INT(100U) };
    uint32_t power_val = 0U;

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 100U));

    // Sensor pointer is NULL.
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Power(NULL, &power_val));

    // Output pointer is NULL.
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Power(&sensor, NULL));

    // Both parameters are NULL.
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Power(NULL, NULL));

    // Uninitialized handle.
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Read_Power(&sensor_null_cfg, &power_val));

    // Valid input.
    mock_ina226_registers[INA226_POWER_REG] = 0x0000U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Power(&sensor, &power_val));
}

void test_INA226_Read_Power_Should_Return_Zero_When_Uncalibrated(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    uint32_t power_val = 12345U;

    mock_ina226_registers[INA226_POWER_REG] = 0U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Power(&sensor, &power_val));
    TEST_ASSERT_EQUAL_UINT32(0U, power_val);

    mock_ina226_registers[INA226_POWER_REG] = 500U;
    power_val = 12345U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Power(&sensor, &power_val));
    TEST_ASSERT_EQUAL_UINT32(0U, power_val);
}

void test_INA226_Read_Power_Should_Handle_Large_Q16_16_Values_Without_Overflow(void) {
    // Power [uW] = power_reg * 25 * current_lsb_uA; output is uint32_t (max 4,294,967,295 uW).
    ina226_config_t cfg = Make_Mock_Config(0x40U, 1000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    uint32_t power_val = 0U;

    // 1. Max 16-bit register (0xFFFF) with largest integer Current_LSB that fits in uint32_t uW:
    //    65535 * 25 * 2621 = 4,294,180,875 uW <= UINT32_MAX.
    sensor.current_lsb_q16_16_uA = Q16_16_FROM_INT(2621U);
    mock_ina226_registers[INA226_POWER_REG] = 0xFFFFU;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Power(&sensor, &power_val));
    TEST_ASSERT_EQUAL_UINT32(4294180875UL, power_val);

    // 2. Max Q16.16 Current_LSB (65535 uA) with largest register count that fits in uint32_t uW:
    //    2621 * 25 * 65535 = 4,294,180,875 uW <= UINT32_MAX.
    sensor.current_lsb_q16_16_uA = Q16_16_FROM_INT(65535U);
    power_val = 0U;
    mock_ina226_registers[INA226_POWER_REG] = 2621U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Power(&sensor, &power_val));
    TEST_ASSERT_EQUAL_UINT32(4294180875UL, power_val);

    // 3. Overflow boundary: next count (2622) -> 4,295,819,250 uW > UINT32_MAX.
    mock_ina226_registers[INA226_POWER_REG] = 2622U;
    TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Read_Power(&sensor, &power_val));
    TEST_ASSERT_EQUAL_UINT32(4294180875UL, power_val);

    // 4. Max register (0xFFFF) with max Q16.16 Current_LSB -> 107.37 kW > UINT32_MAX.
    mock_ina226_registers[INA226_POWER_REG] = 0xFFFFU;
    TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Read_Power(&sensor, &power_val));
    TEST_ASSERT_EQUAL_UINT32(4294180875UL, power_val);
}

void test_INA226_Read_Power_Should_Calculate_Correct_Values(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    uint32_t power_val = 0U;

    // 10 mOhm shunt, 500 uA LSB -> CAL = 1024 (exact), power_lsb = 12500 uW (Q16.16).
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 500U));

    // 1. Positive value read.
    // Register = 100 (0x0064) -> Expected: 100 * (25 * 500) = 1,250,000 uW.
    mock_ina226_registers[INA226_POWER_REG] = 100U;
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK,
        INA226_Read_Power(&sensor, &power_val),
        "INA226_Read_Power not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_UINT32(1250000U, power_val);

    // 2. Zero value read.
    // Register = 0 -> Expected: 0 uW.
    mock_ina226_registers[INA226_POWER_REG] = 0U;
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK,
        INA226_Read_Power(&sensor, &power_val),
        "INA226_Read_Power not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_UINT32(0U, power_val);
}

void test_INA226_Read_Power_Should_Apply_Fractional_Q16_16_LSB(void) {
    // Rshunt = 0.1 Ohm (100000 uOhm), requested current_lsb = 1000 uA.
    // CAL = 51 -> Actual Current_LSB = 1003.9215686 uA -> Actual Power_LSB = 25098.0392157 uW.
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    uint32_t power_val = 0U;

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 1000U));

    // 1000 counts * 25098.0392157 uW = 25,098,039.2 uW (vs uncompensated 25,000,000 uW).
    mock_ina226_registers[INA226_POWER_REG] = 1000U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Power(&sensor, &power_val));
    TEST_ASSERT_UINT32_WITHIN(1U, 25098039U, power_val);
}

// =========================================================================
// Tests for INA226_Read_Shunt_Voltage
// =========================================================================

void test_INA226_Read_Shunt_Voltage_Should_Return_Error_On_Invalid_Params(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    ina226_handle_t sensor_null_cfg = { .cfg = NULL, .current_lsb_q16_16_uA = 0U };
    int32_t sh_voltage = 0;

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Shunt_Voltage(NULL, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Shunt_Voltage(NULL, &sh_voltage));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Shunt_Voltage(&sensor, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Read_Shunt_Voltage(&sensor_null_cfg, &sh_voltage));
}

void test_INA226_Read_Shunt_Voltage_Should_Calculate_Correct_Values(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    int32_t sh_voltage = 12345;

    // Zero count: 0 * 2.5 uV = 0 uV.
    mock_ina226_registers[INA226_SH_VOLTAGE_REG] = 0U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Shunt_Voltage(&sensor, &sh_voltage));
    TEST_ASSERT_EQUAL_INT32(0, sh_voltage);

    // -1 count: -1 * 2.5 uV = -2.5 uV -> -3 uV.
    mock_ina226_registers[INA226_SH_VOLTAGE_REG] = (uint16_t)((int16_t)-1);
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK,
        INA226_Read_Shunt_Voltage(&sensor, &sh_voltage),
        "INA226_Read_Shunt_Voltage not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_INT32(-3, sh_voltage);

    // -2 counts: -2 * 2.5 uV = -5 uV.
    mock_ina226_registers[INA226_SH_VOLTAGE_REG] = (uint16_t)((int16_t)-2);
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Shunt_Voltage(&sensor, &sh_voltage));
    TEST_ASSERT_EQUAL_INT32(-5, sh_voltage);

    // +1 count: 1 * 2.5 uV = 2.5 uV -> 3 uV.
    mock_ina226_registers[INA226_SH_VOLTAGE_REG] = 1U;
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK,
        INA226_Read_Shunt_Voltage(&sensor, &sh_voltage),
        "INA226_Read_Shunt_Voltage not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_INT32(3, sh_voltage);

    // +2 counts: 2 * 2.5 uV = 5 uV.
    mock_ina226_registers[INA226_SH_VOLTAGE_REG] = 2U;
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK,
        INA226_Read_Shunt_Voltage(&sensor, &sh_voltage),
        "INA226_Read_Shunt_Voltage not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_INT32(5, sh_voltage);

    // Datasheet Sec. 7.6.2 example: -80 mV -> 0x8300 (-32000 * 2.5 uV = -80000 uV).
    mock_ina226_registers[INA226_SH_VOLTAGE_REG] = 0x8300U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Shunt_Voltage(&sensor, &sh_voltage));
    TEST_ASSERT_EQUAL_INT32(-80000, sh_voltage);

    // Full-scale positive: 0x7FFF (32767) * 2.5 uV = 81917.5 uV -> 81918 uV.
    mock_ina226_registers[INA226_SH_VOLTAGE_REG] = 0x7FFFU;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Shunt_Voltage(&sensor, &sh_voltage));
    TEST_ASSERT_EQUAL_INT32(81918, sh_voltage);

    // Full-scale negative: 0x8000 (-32768) * 2.5 uV = -81920 uV.
    mock_ina226_registers[INA226_SH_VOLTAGE_REG] = 0x8000U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Shunt_Voltage(&sensor, &sh_voltage));
    TEST_ASSERT_EQUAL_INT32(-81920, sh_voltage);
}

// =========================================================================
// Tests for INA226_Read_Bus_Voltage
// =========================================================================

void test_INA226_Read_Bus_Voltage_Should_Return_Error_On_Invalid_Params(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    ina226_handle_t sensor_null_cfg = { .cfg = NULL, .current_lsb_q16_16_uA = 0U };
    uint32_t bus_voltage = 0U;

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Bus_Voltage(NULL, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Bus_Voltage(NULL, &bus_voltage));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Bus_Voltage(&sensor, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Read_Bus_Voltage(&sensor_null_cfg, &bus_voltage));
}

void test_INA226_Read_Bus_Voltage_Should_Calculate_Correct_Values(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    uint32_t bus_voltage = 0U;

    mock_ina226_registers[INA226_BUS_VOLTAGE_REG] = 100U;
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Read_Bus_Voltage(&sensor, &bus_voltage),
        "INA226_Read_Bus_Voltage not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_UINT32((100U * INA226_BUS_VOLTAGE_LSB_UV), bus_voltage);

    mock_ina226_registers[INA226_BUS_VOLTAGE_REG] = 0U;
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK,
        INA226_Read_Bus_Voltage(&sensor, &bus_voltage),
        "INA226_Read_Bus_Voltage not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_UINT32(0U, bus_voltage);

    // Datasheet Sec. 7.6.3 full-scale: 0x7FFF * 1.25 mV = 40,958,750 uV.
    mock_ina226_registers[INA226_BUS_VOLTAGE_REG] = 0x7FFFU;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Bus_Voltage(&sensor, &bus_voltage));
    TEST_ASSERT_EQUAL_UINT32(40958750U, bus_voltage);
}

// =========================================================================
// Datasheet Table 1 End-to-End Verification (SBOS547A Sec. 7.5.1)
// =========================================================================

void test_INA226_Datasheet_Table1_Example_End_To_End(void) {
    // Load = 10 A, Rshunt = 2 mOhm (2000 uOhm), Current_LSB = 1 mA (1000 uA), Vbus = 11.98 V.
    ina226_config_t cfg = Make_Mock_Config(0x45U, 2000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 1000U));
    TEST_ASSERT_EQUAL_HEX8(0x45U, mock_last_dev_addr);
    TEST_ASSERT_EQUAL_HEX16(0x0A00U, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_UINT32(Q16_16_FROM_INT(1000U), sensor.current_lsb_q16_16_uA);

    mock_ina226_registers[INA226_SH_VOLTAGE_REG] = 0x1F40U;  // 8000 -> 20 mV
    mock_ina226_registers[INA226_BUS_VOLTAGE_REG] = 0x2570U; // 9584 -> 11.98 V
    mock_ina226_registers[INA226_CURRENT_REG] = 0x2710U;     // 10000 -> 10 A
    mock_ina226_registers[INA226_POWER_REG] = 0x12B8U;       // 4792 -> 119.8 W

    int32_t shunt_uV = 0;
    uint32_t bus_uV = 0U;
    int32_t current_uA = 0;
    uint32_t power_uW = 0U;

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Shunt_Voltage(&sensor, &shunt_uV));
    TEST_ASSERT_EQUAL_INT32(20000, shunt_uV);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Bus_Voltage(&sensor, &bus_uV));
    TEST_ASSERT_EQUAL_UINT32(11980000U, bus_uV);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Current(&sensor, &current_uA));
    TEST_ASSERT_EQUAL_INT32(10000000, current_uA);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Power(&sensor, &power_uW));
    TEST_ASSERT_EQUAL_UINT32(119800000U, power_uW);
}

int main(void) {
    UNITY_BEGIN();

    // INA226_Read_Current
    RUN_TEST(test_INA226_Read_Current_Should_Return_Error_On_Invalid_Params);
    RUN_TEST(test_INA226_Read_Current_Should_Return_Zero_When_Uncalibrated);
    RUN_TEST(test_INA226_Read_Current_Should_Handle_Large_Q16_16_Values_Without_Overflow);
    RUN_TEST(test_INA226_Read_Current_Should_Calculate_Correct_Values);
    RUN_TEST(test_INA226_Read_Current_Should_Apply_Fractional_Q16_16_LSB);

    // INA226_Read_Power
    RUN_TEST(test_INA226_Read_Power_Should_Return_Error_On_Invalid_Params);
    RUN_TEST(test_INA226_Read_Power_Should_Return_Zero_When_Uncalibrated);
    RUN_TEST(test_INA226_Read_Power_Should_Handle_Large_Q16_16_Values_Without_Overflow);
    RUN_TEST(test_INA226_Read_Power_Should_Calculate_Correct_Values);
    RUN_TEST(test_INA226_Read_Power_Should_Apply_Fractional_Q16_16_LSB);

    // INA226_Read_Shunt_Voltage
    RUN_TEST(test_INA226_Read_Shunt_Voltage_Should_Return_Error_On_Invalid_Params);
    RUN_TEST(test_INA226_Read_Shunt_Voltage_Should_Calculate_Correct_Values);

    // INA226_Read_Bus_Voltage
    RUN_TEST(test_INA226_Read_Bus_Voltage_Should_Return_Error_On_Invalid_Params);
    RUN_TEST(test_INA226_Read_Bus_Voltage_Should_Calculate_Correct_Values);

    // Datasheet Table 1 End-to-End
    RUN_TEST(test_INA226_Datasheet_Table1_Example_End_To_End);

    return UNITY_END();
}
