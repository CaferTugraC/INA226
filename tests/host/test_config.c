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
// Tests for INA226_Set_Averaging_Mode
// =========================================================================

void test_INA226_Set_Averaging_Mode_Should_Return_Invalid_Param_Error_On_Null_Pointer(void) {
    ina226_handle_t sensor_null_cfg = { .cfg = NULL, .current_lsb_q16_16_uA = 0U };

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Averaging_Mode(NULL, INA226_AVG_1));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Averaging_Mode(&sensor_null_cfg, INA226_AVG_1));
}

void test_INA226_Set_Averaging_Mode_Should_Return_Invalid_Param_Error_On_Invalid_Avg_Time_Options(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = Make_Mock_Handle(&cfg);

    for (uint16_t i = 0U; i <= UINT8_MAX; i++) {
        bool is_valid = false;

        switch (i) {
            case INA226_AVG_1:
            case INA226_AVG_4:
            case INA226_AVG_16:
            case INA226_AVG_64:
            case INA226_AVG_128:
            case INA226_AVG_256:
            case INA226_AVG_512:
            case INA226_AVG_1024:
                is_valid = true;
                break;
            default:
                is_valid = false;
                break;
        }

        if (!is_valid) {
            TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Averaging_Mode(&sensor, (INA226_Avg_Time_t)i));
        }
    }
}

void test_INA226_Set_Averaging_Mode_Should_Write_Correct_Avg_Time_Option_To_Register(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = Make_Mock_Handle(&cfg);

    INA226_Avg_Time_t avg_time_options[] = {
        INA226_AVG_1,
        INA226_AVG_4,
        INA226_AVG_16,
        INA226_AVG_64,
        INA226_AVG_128,
        INA226_AVG_256,
        INA226_AVG_512,
        INA226_AVG_1024
    };

    size_t num_avg_time_options = sizeof(avg_time_options) / sizeof(avg_time_options[0]);
    uint16_t preserved_bits = (uint16_t)(mock_ina226_registers[INA226_CONFIG_REG] & (uint16_t)~INA226_CONFIG_AVG_MASK);

    for (size_t i = 0U; i < num_avg_time_options; i++) {
        INA226_Avg_Time_t avg_time = avg_time_options[i];

        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Set_Averaging_Mode(&sensor, avg_time),
            "INA226_Set_Averaging_Mode not return INA226_OK."
        );

        uint16_t expected_reg = (uint16_t)(preserved_bits | ((uint16_t)avg_time << INA226_CONFIG_AVG_POS));
        TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    }
}

// =========================================================================
// Tests for INA226_Set_Operating_Mode
// =========================================================================

void test_INA226_Set_Operating_Mode_Should_Return_Invalid_Param_Error_On_Null_Pointer(void) {
    ina226_handle_t sensor_null_cfg = { .cfg = NULL, .current_lsb_q16_16_uA = 0U };

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Operating_Mode(NULL, INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Operating_Mode(&sensor_null_cfg, INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE));
}

void test_INA226_Set_Operating_Mode_Should_Return_Invalid_Param_Error_On_Invalid_Mode_Options(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = Make_Mock_Handle(&cfg);

    for (uint16_t i = 0U; i <= UINT8_MAX; i++) {
        bool is_valid = false;

        switch (i) {
            case INA226_SHUT_DOWN:
            case INA226_TRIGGERED_SHUNT_VOLTAGE:
            case INA226_TRIGGERED_BUS_VOLTAGE:
            case INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE:
            case INA226_SHUT_DOWN_ALT:
            case INA226_CONTINUOUS_SHUNT_VOLTAGE:
            case INA226_CONTINUOUS_BUS_VOLTAGE:
            case INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE:
                is_valid = true;
                break;
            default:
                is_valid = false;
                break;
        }

        if (!is_valid) {
            TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Operating_Mode(&sensor, (INA226_Mode_t)i));
        }
    }
}

void test_INA226_Set_Operating_Mode_Should_Write_Correct_Mode_Option_To_Register(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = Make_Mock_Handle(&cfg);

    INA226_Mode_t mode_options[] = {
        INA226_SHUT_DOWN,
        INA226_TRIGGERED_SHUNT_VOLTAGE,
        INA226_TRIGGERED_BUS_VOLTAGE,
        INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE,
        INA226_SHUT_DOWN_ALT,
        INA226_CONTINUOUS_SHUNT_VOLTAGE,
        INA226_CONTINUOUS_BUS_VOLTAGE,
        INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE
    };

    size_t num_mode_options = sizeof(mode_options) / sizeof(mode_options[0]);
    uint16_t preserved_bits = (uint16_t)(mock_ina226_registers[INA226_CONFIG_REG] & (uint16_t)~INA226_CONFIG_MODE_MASK);

    for (size_t i = 0U; i < num_mode_options; i++) {
        INA226_Mode_t mode = mode_options[i];

        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Set_Operating_Mode(&sensor, mode),
            "INA226_Set_Operating_Mode not return INA226_OK."
        );

        uint16_t expected_reg = (uint16_t)(preserved_bits | ((uint16_t)mode << INA226_CONFIG_MODE_POS));
        TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    }
}

// =========================================================================
// Tests for INA226_Set_Bus_Voltage_Conversion_Time
// =========================================================================

void test_INA226_Set_Bus_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Null_Pointer(void) {
    ina226_handle_t sensor_null_cfg = { .cfg = NULL, .current_lsb_q16_16_uA = 0U };

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Bus_Voltage_Conversion_Time(NULL, INA226_CT_140_US));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Bus_Voltage_Conversion_Time(&sensor_null_cfg, INA226_CT_140_US));
}

void test_INA226_Set_Bus_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Invalid_Conv_Time_Options(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = Make_Mock_Handle(&cfg);

    for (uint16_t i = 0U; i <= UINT8_MAX; i++) {
        bool is_valid = false;

        switch (i) {
            case INA226_CT_140_US:
            case INA226_CT_204_US:
            case INA226_CT_332_US:
            case INA226_CT_588_US:
            case INA226_CT_1100_US:
            case INA226_CT_2116_US:
            case INA226_CT_4156_US:
            case INA226_CT_8244_US:
                is_valid = true;
                break;
            default:
                is_valid = false;
                break;
        }

        if (!is_valid) {
            TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Bus_Voltage_Conversion_Time(&sensor, (INA226_Conv_Time_t)i));
        }
    }
}

void test_INA226_Set_Bus_Voltage_Conversion_Time_Should_Write_Correct_Conv_Time_Option_To_Register(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = Make_Mock_Handle(&cfg);

    INA226_Conv_Time_t conv_time_options[] = {
        INA226_CT_140_US,
        INA226_CT_204_US,
        INA226_CT_332_US,
        INA226_CT_588_US,
        INA226_CT_1100_US,
        INA226_CT_2116_US,
        INA226_CT_4156_US,
        INA226_CT_8244_US
    };

    size_t num_options = sizeof(conv_time_options) / sizeof(conv_time_options[0]);
    uint16_t preserved_bits = (uint16_t)(mock_ina226_registers[INA226_CONFIG_REG] & (uint16_t)~INA226_CONFIG_BUS_CT_MASK);

    for (size_t i = 0U; i < num_options; i++) {
        INA226_Conv_Time_t conv_time = conv_time_options[i];

        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Set_Bus_Voltage_Conversion_Time(&sensor, conv_time),
            "INA226_Set_Bus_Voltage_Conversion_Time not return INA226_OK."
        );

        uint16_t expected_reg = (uint16_t)(preserved_bits | ((uint16_t)conv_time << INA226_CONFIG_BUS_CT_POS));
        TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    }
}

// =========================================================================
// Tests for INA226_Set_Shunt_Voltage_Conversion_Time
// =========================================================================

void test_INA226_Set_Shunt_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Null_Pointer(void) {
    ina226_handle_t sensor_null_cfg = { .cfg = NULL, .current_lsb_q16_16_uA = 0U };

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Shunt_Voltage_Conversion_Time(NULL, INA226_CT_140_US));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Shunt_Voltage_Conversion_Time(&sensor_null_cfg, INA226_CT_140_US));
}

void test_INA226_Set_Shunt_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Invalid_Conv_Time_Options(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = Make_Mock_Handle(&cfg);

    for (uint16_t i = 0U; i <= UINT8_MAX; i++) {
        bool is_valid = false;

        switch (i) {
            case INA226_CT_140_US:
            case INA226_CT_204_US:
            case INA226_CT_332_US:
            case INA226_CT_588_US:
            case INA226_CT_1100_US:
            case INA226_CT_2116_US:
            case INA226_CT_4156_US:
            case INA226_CT_8244_US:
                is_valid = true;
                break;
            default:
                is_valid = false;
                break;
        }

        if (!is_valid) {
            TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Shunt_Voltage_Conversion_Time(&sensor, (INA226_Conv_Time_t)i));
        }
    }
}

void test_INA226_Set_Shunt_Voltage_Conversion_Time_Should_Write_Correct_Conv_Time_Option_To_Register(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = Make_Mock_Handle(&cfg);

    INA226_Conv_Time_t conv_time_options[] = {
        INA226_CT_140_US,
        INA226_CT_204_US,
        INA226_CT_332_US,
        INA226_CT_588_US,
        INA226_CT_1100_US,
        INA226_CT_2116_US,
        INA226_CT_4156_US,
        INA226_CT_8244_US
    };

    size_t num_options = sizeof(conv_time_options) / sizeof(conv_time_options[0]);
    uint16_t preserved_bits = (uint16_t)(mock_ina226_registers[INA226_CONFIG_REG] & (uint16_t)~INA226_CONFIG_SHUNT_CT_MASK);

    for (size_t i = 0U; i < num_options; i++) {
        INA226_Conv_Time_t conv_time = conv_time_options[i];

        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Set_Shunt_Voltage_Conversion_Time(&sensor, conv_time),
            "INA226_Set_Shunt_Voltage_Conversion_Time not return INA226_OK."
        );

        uint16_t expected_reg = (uint16_t)(preserved_bits | ((uint16_t)conv_time << INA226_CONFIG_SHUNT_CT_POS));
        TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    }
}

// =========================================================================
// Tests for INA226_Reset
// =========================================================================

void test_INA226_Reset_Should_Return_Invalid_Param_Error_On_Null_Pointer(void) {
    ina226_handle_t sensor_null_cfg = { .cfg = NULL, .current_lsb_q16_16_uA = Q16_16_FROM_INT(100U) };

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Reset(NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Reset(&sensor_null_cfg));
}

void test_INA226_Reset_Should_Write_Reset_Command_And_Clear_Handle_Calibration(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = Make_Mock_Handle(&cfg);

    // Calibrate first so handle holds a non-zero LSB.
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 100U));
    TEST_ASSERT_NOT_EQUAL_UINT32(0U, sensor.current_lsb_q16_16_uA);

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Reset(&sensor),
        "INA226_Reset not return INA226_OK."
    );

    TEST_ASSERT_EQUAL_HEX16(INA226_CONFIG_RESET_MASK, mock_ina226_registers[INA226_CONFIG_REG]);

    // Reset must zero calibration field while preserving cfg pointer.
    TEST_ASSERT_EQUAL_PTR(&cfg, sensor.cfg);
    TEST_ASSERT_EQUAL_UINT32(0U, sensor.current_lsb_q16_16_uA);
}

void test_INA226_Reset_Should_Preserve_Handle_State_On_I2C_Fail(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = Make_Mock_Handle(&cfg);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 100U));
    uint32_t expected_current_lsb = sensor.current_lsb_q16_16_uA;

    mock_i2c_write_fail = true;
    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Reset(&sensor));
    mock_i2c_write_fail = false;

    TEST_ASSERT_EQUAL_PTR(&cfg, sensor.cfg);
    TEST_ASSERT_EQUAL_UINT32(expected_current_lsb, sensor.current_lsb_q16_16_uA);
}

int main(void) {
    UNITY_BEGIN();

    // INA226_Set_Averaging_Mode
    RUN_TEST(test_INA226_Set_Averaging_Mode_Should_Return_Invalid_Param_Error_On_Null_Pointer);
    RUN_TEST(test_INA226_Set_Averaging_Mode_Should_Return_Invalid_Param_Error_On_Invalid_Avg_Time_Options);
    RUN_TEST(test_INA226_Set_Averaging_Mode_Should_Write_Correct_Avg_Time_Option_To_Register);

    // INA226_Set_Operating_Mode
    RUN_TEST(test_INA226_Set_Operating_Mode_Should_Return_Invalid_Param_Error_On_Null_Pointer);
    RUN_TEST(test_INA226_Set_Operating_Mode_Should_Return_Invalid_Param_Error_On_Invalid_Mode_Options);
    RUN_TEST(test_INA226_Set_Operating_Mode_Should_Write_Correct_Mode_Option_To_Register);

    // INA226_Set_Bus_Voltage_Conversion_Time
    RUN_TEST(test_INA226_Set_Bus_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Null_Pointer);
    RUN_TEST(test_INA226_Set_Bus_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Invalid_Conv_Time_Options);
    RUN_TEST(test_INA226_Set_Bus_Voltage_Conversion_Time_Should_Write_Correct_Conv_Time_Option_To_Register);

    // INA226_Set_Shunt_Voltage_Conversion_Time
    RUN_TEST(test_INA226_Set_Shunt_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Null_Pointer);
    RUN_TEST(test_INA226_Set_Shunt_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Invalid_Conv_Time_Options);
    RUN_TEST(test_INA226_Set_Shunt_Voltage_Conversion_Time_Should_Write_Correct_Conv_Time_Option_To_Register);

    // INA226_Reset
    RUN_TEST(test_INA226_Reset_Should_Return_Invalid_Param_Error_On_Null_Pointer);
    RUN_TEST(test_INA226_Reset_Should_Write_Reset_Command_And_Clear_Handle_Calibration);
    RUN_TEST(test_INA226_Reset_Should_Preserve_Handle_State_On_I2C_Fail);

    return UNITY_END();
}
