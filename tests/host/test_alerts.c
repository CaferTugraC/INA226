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
// Tests for INA226_Set_Alert_Pin_Function
// =========================================================================

void test_INA226_Set_Alert_Pin_Function_Should_Return_Error_On_Invalid_Params(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    ina226_handle_t sensor_null_cfg = { .cfg = NULL, .current_lsb_q16_16_uA = 0U };
    INA226_Alert_Func_t alert_func = INA226_ALERT_FUNC_CONVERSION_READY;

    // NULL Test
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Alert_Pin_Function(NULL, alert_func));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Set_Alert_Pin_Function(&sensor_null_cfg, alert_func));

    // Non-Valid alert pin function test
    for (uint32_t i = 0U; i <= 0xFFFFU; i++) {
        bool is_valid = false;

        switch (i) {
            case INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT:
            case INA226_ALERT_FUNC_SHUNT_VOLTAGE_UNDER_LIMIT:
            case INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT:
            case INA226_ALERT_FUNC_BUS_VOLTAGE_UNDER_LIMIT:
            case INA226_ALERT_FUNC_POWER_OVER_LIMIT:
            case INA226_ALERT_FUNC_CONVERSION_READY:
            case INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT_CVR:
            case INA226_ALERT_FUNC_SHUNT_VOLTAGE_UNDER_LIMIT_CVR:
            case INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT_CVR:
            case INA226_ALERT_FUNC_BUS_VOLTAGE_UNDER_LIMIT_CVR:
            case INA226_ALERT_FUNC_POWER_OVER_LIMIT_CVR:
                is_valid = true;
                break;
            default:
                is_valid = false;
                break;
        }

        if (!is_valid) {
            TEST_ASSERT_EQUAL_MESSAGE(
                INA226_ERR_INVALID_PARAM,
                INA226_Set_Alert_Pin_Function(&sensor, (INA226_Alert_Func_t)i),
                "Set alert function return INA226_OK with invalid alert function option!"
            );
        }
    }
}

void test_INA226_Set_Alert_Pin_Function_Should_Do_Correct_Bitwise_Operation(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    INA226_Alert_Func_t valid_functions[] = {
        INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT,
        INA226_ALERT_FUNC_SHUNT_VOLTAGE_UNDER_LIMIT,
        INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT,
        INA226_ALERT_FUNC_BUS_VOLTAGE_UNDER_LIMIT,
        INA226_ALERT_FUNC_POWER_OVER_LIMIT,
        INA226_ALERT_FUNC_CONVERSION_READY,
        INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT_CVR,
        INA226_ALERT_FUNC_SHUNT_VOLTAGE_UNDER_LIMIT_CVR,
        INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT_CVR,
        INA226_ALERT_FUNC_BUS_VOLTAGE_UNDER_LIMIT_CVR,
        INA226_ALERT_FUNC_POWER_OVER_LIMIT_CVR
    };

    size_t num_functions = sizeof(valid_functions) / sizeof(valid_functions[0]);

    // Pre-set writable LEN bit (bit 0) to verify Read-Modify-Write preserves non-alert-function bits.
    mock_ina226_registers[INA226_MASK_EN_REG] = INA226_MASK_EN_LEN_BIT;

    for (size_t i = 0U; i < num_functions; i++) {
        INA226_Alert_Func_t current_func = valid_functions[i];

        INA226_Status_t status = INA226_Set_Alert_Pin_Function(&sensor, current_func);
        TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, status, "INA226_Set_Alert_Pin_Function not return INA226_OK.");

        uint16_t expected_reg = (uint16_t)(((uint16_t)current_func << INA226_MASK_ENABLE_ALERT_FUNC_POS) | (uint16_t)INA226_MASK_EN_LEN_BIT);
        TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_MASK_EN_REG]);
    }
}

// =========================================================================
// Tests for INA226_Get_Alert_Pin_Function
// =========================================================================

void test_INA226_Get_Alert_Pin_Function_Should_Return_Error_On_Invalid_Params(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    ina226_handle_t sensor_null_cfg = { .cfg = NULL, .current_lsb_q16_16_uA = 0U };
    INA226_Alert_Func_t alert_func = 0U;

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Get_Alert_Pin_Function(NULL, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Get_Alert_Pin_Function(NULL, &alert_func));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Get_Alert_Pin_Function(&sensor, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Get_Alert_Pin_Function(&sensor_null_cfg, &alert_func));
}

void test_INA226_Get_Alert_Pin_Function_Should_Read_Correct_Alert_Function_Option(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    INA226_Alert_Func_t read_alert_func = 0U;

    INA226_Alert_Func_t valid_functions[] = {
        INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT,
        INA226_ALERT_FUNC_SHUNT_VOLTAGE_UNDER_LIMIT,
        INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT,
        INA226_ALERT_FUNC_BUS_VOLTAGE_UNDER_LIMIT,
        INA226_ALERT_FUNC_POWER_OVER_LIMIT,
        INA226_ALERT_FUNC_CONVERSION_READY,
        INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT_CVR,
        INA226_ALERT_FUNC_SHUNT_VOLTAGE_UNDER_LIMIT_CVR,
        INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT_CVR,
        INA226_ALERT_FUNC_BUS_VOLTAGE_UNDER_LIMIT_CVR,
        INA226_ALERT_FUNC_POWER_OVER_LIMIT_CVR
    };

    size_t num_functions = sizeof(valid_functions) / sizeof(valid_functions[0]);

    for (size_t i = 0U; i < num_functions; i++) {
        INA226_Alert_Func_t actual_alert_func = valid_functions[i];

        uint16_t mask_en_reg = mock_ina226_registers[INA226_MASK_EN_REG];
        mask_en_reg &= (uint16_t)~(INA226_MASK_ENABLE_ALERT_FUNC_MASK);
        mask_en_reg |= (uint16_t)(actual_alert_func << INA226_MASK_ENABLE_ALERT_FUNC_POS);
        mock_ina226_registers[INA226_MASK_EN_REG] = mask_en_reg;

        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Get_Alert_Pin_Function(&sensor, &read_alert_func),
            "INA226_Get_Alert_Pin_Function not return INA226_OK."
        );

        TEST_ASSERT_EQUAL(actual_alert_func, read_alert_func);
    }
}

// =========================================================================
// Tests for INA226_Set_Alert_Limit
// =========================================================================

void test_INA226_Set_Alert_Limit_Should_Return_Error_On_Invalid_Params(void) {
    int32_t valid_limit_value = 100;
    ina226_handle_t sensor_null_cfg = { .cfg = NULL, .current_lsb_q16_16_uA = Q16_16_FROM_INT(100U) };

    // NULL handle and NULL cfg.
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Alert_Limit(NULL, valid_limit_value));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Set_Alert_Limit(&sensor_null_cfg, valid_limit_value));
}

void test_INA226_Set_Alert_Limit_Should_Return_Invalid_State_When_No_Limit_Function_Configured(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    mock_ina226_registers[INA226_ALERT_LIM_REG] = 0x1234U;

    // Default Mask/Enable register (0x0000): no alert function enabled.
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Set_Alert_Limit(&sensor, 1000));
    TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // Conversion Ready only: not a limit-based alert function.
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Alert_Pin_Function(&sensor, INA226_ALERT_FUNC_CONVERSION_READY));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Set_Alert_Limit(&sensor, 1000));
    TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // Power Over-Limit configured, but handle is uncalibrated (current_lsb_q16_16_uA == 0).
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Alert_Pin_Function(&sensor, INA226_ALERT_FUNC_POWER_OVER_LIMIT));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Set_Alert_Limit(&sensor, 0));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Set_Alert_Limit(&sensor, 1000));
    TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Alert_Pin_Function(&sensor, INA226_ALERT_FUNC_POWER_OVER_LIMIT_CVR));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Set_Alert_Limit(&sensor, 1000));
    TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_ALERT_LIM_REG]);
}

void test_INA226_Set_Alert_Limit_Should_Return_Error_Math_Overflow_For_Invalid_Shunt_Limit_Values(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    int32_t invalid_limit_value = 0;

    // Shunt category limit value tests
    INA226_Alert_Func_t shunt_category_alert_functions[] = {
        INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT,
        INA226_ALERT_FUNC_SHUNT_VOLTAGE_UNDER_LIMIT,
        INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT_CVR,
        INA226_ALERT_FUNC_SHUNT_VOLTAGE_UNDER_LIMIT_CVR
    };

    size_t num_category_alert_functions = sizeof(shunt_category_alert_functions) / sizeof(shunt_category_alert_functions[0]);

    for (size_t i = 0U; i < num_category_alert_functions; i++) {
        INA226_Alert_Func_t alert_func = shunt_category_alert_functions[i];

        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Set_Alert_Pin_Function(&sensor, alert_func),
            "INA226_Set_Alert_Pin_Function not return INA226_OK."
        );

        mock_ina226_registers[INA226_ALERT_LIM_REG] = 0x1234U;

        // Exact smallest positive limit that rounds to INT16_MAX + 1 (32768): (2 * 81919 + 2) / 5 = 32768.
        TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Set_Alert_Limit(&sensor, 81919));
        TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

        invalid_limit_value = (5 * (INT16_MAX + 1) + 1) / 2; // 81920 uV.
        TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Set_Alert_Limit(&sensor, invalid_limit_value));
        TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

        // Exact largest negative limit that rounds to INT16_MIN - 1 (-32769): (-2 * 81922 - 2) / 5 = -32769.
        TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Set_Alert_Limit(&sensor, -81922));
        TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

        invalid_limit_value = (5 * (INT16_MIN - 1) - 1) / 2; // -81923 uV.
        TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Set_Alert_Limit(&sensor, invalid_limit_value));
        TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

        // Input type extremes: the conversion must not overflow before the range check.
        TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Set_Alert_Limit(&sensor, INT32_MAX));
        TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_ALERT_LIM_REG]);
        TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Set_Alert_Limit(&sensor, INT32_MIN));
        TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_ALERT_LIM_REG]);
    }
}

void test_INA226_Set_Alert_Limit_Should_Return_Error_Math_Overflow_For_Invalid_Bus_Limit_Values(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    int32_t invalid_limit_value = 0;

    // Bus category limit value tests
    INA226_Alert_Func_t bus_category_alert_functions[] = {
        INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT,
        INA226_ALERT_FUNC_BUS_VOLTAGE_UNDER_LIMIT,
        INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT_CVR,
        INA226_ALERT_FUNC_BUS_VOLTAGE_UNDER_LIMIT_CVR
    };

    size_t num_category_alert_functions = sizeof(bus_category_alert_functions) / sizeof(bus_category_alert_functions[0]);

    for (size_t i = 0U; i < num_category_alert_functions; i++) {
        INA226_Alert_Func_t alert_func = bus_category_alert_functions[i];

        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Set_Alert_Pin_Function(&sensor, alert_func),
            "INA226_Set_Alert_Pin_Function not return INA226_OK."
        );

        invalid_limit_value = (INT16_MAX + 1) * (int32_t)INA226_BUS_VOLTAGE_LSB_UV; // Maximum value of the bus voltage register + 1.
        TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Set_Alert_Limit(&sensor, invalid_limit_value));

        // Smallest limit that rounds to INT16_MAX + 1 (issue #79).
        invalid_limit_value = INT16_MAX * (int32_t)INA226_BUS_VOLTAGE_LSB_UV + (int32_t)INA226_BUS_VOLTAGE_LSB_UV / 2;
        TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Set_Alert_Limit(&sensor, invalid_limit_value));

        // Input type extreme: the rounding addition must not overflow int32 (issue #58).
        TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Set_Alert_Limit(&sensor, INT32_MAX));
    }
}

void test_INA226_Set_Alert_Limit_Should_Return_Error_Math_Overflow_For_Invalid_Power_Limit_Values(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    int32_t invalid_limit_value = 0;

    // 100 mOhm shunt, 100 uA LSB -> CAL = 512 (exact), Power_LSB = 2500 uW.
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 100U));

    INA226_Alert_Func_t power_category_alert_functions[] = {
        INA226_ALERT_FUNC_POWER_OVER_LIMIT,
        INA226_ALERT_FUNC_POWER_OVER_LIMIT_CVR
    };

    size_t num_category_alert_functions = sizeof(power_category_alert_functions) / sizeof(power_category_alert_functions[0]);

    for (size_t i = 0U; i < num_category_alert_functions; i++) {
        INA226_Alert_Func_t alert_func = power_category_alert_functions[i];

        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Set_Alert_Pin_Function(&sensor, alert_func),
            "INA226_Set_Alert_Pin_Function not return INA226_OK."
        );

        int32_t power_lsb_uW = 2500;

        invalid_limit_value = ((int32_t)UINT16_MAX + 1) * power_lsb_uW; // Maximum value of the power register + 1.
        TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Set_Alert_Limit(&sensor, invalid_limit_value));

        // Smallest limit that rounds to UINT16_MAX + 1.
        invalid_limit_value = (int32_t)UINT16_MAX * power_lsb_uW + power_lsb_uW / 2;
        TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Set_Alert_Limit(&sensor, invalid_limit_value));

        // Input type extreme: must be rejected without overflowing the conversion.
        TEST_ASSERT_EQUAL(INA226_ERR_MATH_OVERFLOW, INA226_Set_Alert_Limit(&sensor, INT32_MAX));
    }
}

void test_INA226_Set_Alert_Limit_Should_Accept_Int32_Max_Power_Limit_For_Large_Power_LSB(void) {
    // 1 mOhm shunt, 2000 uA LSB -> CAL = 2560 (exact), power_lsb = 50000 uW (Q16.16 = 3,276,800,000).
    // INT32_MAX (2,147,483,647 uW) / 50000 uW = 42949.67 -> rounds to 42950 (<= 65535).
    ina226_config_t cfg = Make_Mock_Config(0x40U, 1000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 2000U));

    INA226_Alert_Func_t power_category_alert_functions[] = {
        INA226_ALERT_FUNC_POWER_OVER_LIMIT,
        INA226_ALERT_FUNC_POWER_OVER_LIMIT_CVR
    };

    size_t num_category_alert_functions = sizeof(power_category_alert_functions) / sizeof(power_category_alert_functions[0]);

    for (size_t i = 0U; i < num_category_alert_functions; i++) {
        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Set_Alert_Pin_Function(&sensor, power_category_alert_functions[i]),
            "INA226_Set_Alert_Pin_Function not return INA226_OK."
        );

        mock_ina226_registers[INA226_ALERT_LIM_REG] = 0x1234U;

        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Set_Alert_Limit(&sensor, INT32_MAX),
            "INA226_Set_Alert_Limit not return INA226_OK."
        );

        TEST_ASSERT_EQUAL_HEX16(42950U, mock_ina226_registers[INA226_ALERT_LIM_REG]);
    }
}

void test_INA226_Set_Alert_Limit_Should_Return_Invalid_Param_For_Negative_Bus_Limit_Values(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    INA226_Alert_Func_t bus_category_alert_functions[] = {
        INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT,
        INA226_ALERT_FUNC_BUS_VOLTAGE_UNDER_LIMIT,
        INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT_CVR,
        INA226_ALERT_FUNC_BUS_VOLTAGE_UNDER_LIMIT_CVR
    };

    int32_t negative_limit_values[] = { -1, -(int32_t)INA226_BUS_VOLTAGE_LSB_UV, INT32_MIN };

    size_t num_category_alert_functions = sizeof(bus_category_alert_functions) / sizeof(bus_category_alert_functions[0]);
    size_t num_negative_limit_values = sizeof(negative_limit_values) / sizeof(negative_limit_values[0]);

    for (size_t i = 0U; i < num_category_alert_functions; i++) {
        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Set_Alert_Pin_Function(&sensor, bus_category_alert_functions[i]),
            "INA226_Set_Alert_Pin_Function not return INA226_OK."
        );

        for (size_t j = 0U; j < num_negative_limit_values; j++) {
            mock_ina226_registers[INA226_ALERT_LIM_REG] = 0x1234U;

            TEST_ASSERT_EQUAL_MESSAGE(
                INA226_ERR_INVALID_PARAM,
                INA226_Set_Alert_Limit(&sensor, negative_limit_values[j]),
                "INA226_Set_Alert_Limit not return INA226_ERR_INVALID_PARAM for a negative bus voltage limit."
            );

            TEST_ASSERT_EQUAL_HEX16_MESSAGE(
                0x1234U,
                mock_ina226_registers[INA226_ALERT_LIM_REG],
                "Alert limit register must not be written when the limit is rejected."
            );
        }
    }
}

void test_INA226_Set_Alert_Limit_Should_Return_Invalid_Param_For_Negative_Power_Limit_Values(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 100U));

    INA226_Alert_Func_t power_category_alert_functions[] = {
        INA226_ALERT_FUNC_POWER_OVER_LIMIT,
        INA226_ALERT_FUNC_POWER_OVER_LIMIT_CVR
    };

    int32_t power_lsb_uW = 2500;
    int32_t negative_limit_values[] = { -1, -power_lsb_uW, INT32_MIN };

    size_t num_category_alert_functions = sizeof(power_category_alert_functions) / sizeof(power_category_alert_functions[0]);
    size_t num_negative_limit_values = sizeof(negative_limit_values) / sizeof(negative_limit_values[0]);

    for (size_t i = 0U; i < num_category_alert_functions; i++) {
        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Set_Alert_Pin_Function(&sensor, power_category_alert_functions[i]),
            "INA226_Set_Alert_Pin_Function not return INA226_OK."
        );

        for (size_t j = 0U; j < num_negative_limit_values; j++) {
            mock_ina226_registers[INA226_ALERT_LIM_REG] = 0x1234U;

            TEST_ASSERT_EQUAL_MESSAGE(
                INA226_ERR_INVALID_PARAM,
                INA226_Set_Alert_Limit(&sensor, negative_limit_values[j]),
                "INA226_Set_Alert_Limit not return INA226_ERR_INVALID_PARAM for a negative power limit."
            );

            TEST_ASSERT_EQUAL_HEX16_MESSAGE(
                0x1234U,
                mock_ina226_registers[INA226_ALERT_LIM_REG],
                "Alert limit register must not be written when the limit is rejected."
            );
        }
    }
}

void test_INA226_Set_Alert_Limit_Should_Write_Correct_Limit_Value_To_Register_For_Shunt(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    // Shunt
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Pin_Function(&sensor, INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT),
        "INA226_Set_Alert_Pin_Function not return INA226_OK."
    );

    // max: 81917 uV -> (81917 * 2 + 2) / 5 = 32767 (INT16_MAX)
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Limit(&sensor, 81917),
        "INA226_Set_Alert_Limit not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_HEX16(INT16_MAX, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // Highest positive limit that still rounds down to INT16_MAX: (81918 * 2 + 2) / 5 = 32767.
    mock_ina226_registers[INA226_ALERT_LIM_REG] = 0U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Alert_Limit(&sensor, 81918));
    TEST_ASSERT_EQUAL_HEX16(INT16_MAX, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // min: -81920 uV -> (-81920 * 2 - 2) / 5 = -32768 (INT16_MIN)
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Limit(&sensor, -81920),
        "INA226_Set_Alert_Limit not return INA226_OK."
    );
    // 0x8000 (two's complement)
    TEST_ASSERT_EQUAL_HEX16((uint16_t)INT16_MIN, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // Lowest negative limit that still rounds up to INT16_MIN: (-81921 * 2 - 2) / 5 = -32768.
    mock_ina226_registers[INA226_ALERT_LIM_REG] = 0U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Alert_Limit(&sensor, -81921));
    TEST_ASSERT_EQUAL_HEX16((uint16_t)INT16_MIN, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // Zero limit: 0 uV -> 0.
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Alert_Limit(&sensor, 0));
    TEST_ASSERT_EQUAL_HEX16(0U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // Datasheet Table 22 example: 80 mV -> 0x7D00 (32000)
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Alert_Limit(&sensor, 80000));
    TEST_ASSERT_EQUAL_HEX16(0x7D00U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // middle
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Limit(&sensor, 2500), // 2500 uV -> (2500 * 2) / 5 = 1000 to register
        "INA226_Set_Alert_Limit not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_HEX16(1000U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // round to nearest (positive and negative)
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Limit(&sensor, 12), // (12 * 2 + 2) / 5 = 5.2 -> 5 to register.
        "INA226_Set_Alert_Limit not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_HEX16(5U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Alert_Limit(&sensor, -12)); // (-12 * 2 - 2) / 5 = -5.2 -> -5
    TEST_ASSERT_EQUAL_HEX16((uint16_t)((int16_t)-5), mock_ina226_registers[INA226_ALERT_LIM_REG]);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Alert_Limit(&sensor, -11)); // (-11 * 2 - 2) / 5 = -4.8 -> -4
    TEST_ASSERT_EQUAL_HEX16((uint16_t)((int16_t)-4), mock_ina226_registers[INA226_ALERT_LIM_REG]);
}

void test_INA226_Set_Alert_Limit_Should_Write_Correct_Limit_Value_To_Register_For_Bus(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    // Bus
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Pin_Function(&sensor, INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT),
        "INA226_Set_Alert_Pin_Function not return INA226_OK."
    );

    // max
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Limit(&sensor, 40958750), // 32767 (INT16_MAX) * 1250 uV = 40,958,750 uV
        "INA226_Set_Alert_Limit not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_HEX16(INT16_MAX, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // Limits above the maximum that still round down to INT16_MAX (issue #79).
    mock_ina226_registers[INA226_ALERT_LIM_REG] = 0U;
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Limit(&sensor, 40958751), // 40,958,751 uV / 1250 uV = 32767.0008 -> 32767
        "INA226_Set_Alert_Limit not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_HEX16(INT16_MAX, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    mock_ina226_registers[INA226_ALERT_LIM_REG] = 0U;
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Limit(&sensor, 40959374), // 40,959,374 uV / 1250 uV = 32767.4992 -> 32767
        "INA226_Set_Alert_Limit not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_HEX16(INT16_MAX, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // min
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Limit(&sensor, 0), // 0 uV -> 0 * 1250 uV = 0
        "INA226_Set_Alert_Limit not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_HEX16(0U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // middle
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Limit(&sensor, 5000000), // 5000000 uV -> 5000000 / 1250 uV = 4000 to register
        "INA226_Set_Alert_Limit not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_HEX16(4000U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // round to nearest
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Limit(&sensor, 2000), // 2000 uV / 1250 = 1.6 -> 2 to register.
        "INA226_Set_Alert_Limit not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_HEX16(2U, mock_ina226_registers[INA226_ALERT_LIM_REG]);
}

void test_INA226_Set_Alert_Limit_Should_Write_Correct_Limit_Value_To_Register_For_Power(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    // 100 mOhm shunt, 100 uA LSB -> CAL = 512 (exact), Power_LSB = 2500 uW.
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 100U));

    // Power
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Pin_Function(&sensor, INA226_ALERT_FUNC_POWER_OVER_LIMIT),
        "INA226_Set_Alert_Pin_Function not return INA226_OK."
    );

    // max
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Limit(&sensor, 163837500), // 65535 (UINT16_MAX) * 2500 uW = 163,837,500 uW
        "INA226_Set_Alert_Limit not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_HEX16(UINT16_MAX, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // min
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Limit(&sensor, 0),
        "INA226_Set_Alert_Limit not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_HEX16(0U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // middle
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Limit(&sensor, 2500000), // 1000 * 2500 uW = 2,500,000 uW
        "INA226_Set_Alert_Limit not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_HEX16(1000U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // round to nearest
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Limit(&sensor, 4000), // 4000 / 2500 = 1.6 -> 2 to register.
        "INA226_Set_Alert_Limit not return INA226_OK."
    );
    TEST_ASSERT_EQUAL_HEX16(2U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // Fractional Q16.16 power_lsb: Rshunt = 100000 uOhm, current_lsb = 1000 uA -> CAL = 51,
    // actual Power_LSB = 25098.0392 uW -> 25,098,039 uW maps to 1000 counts (vs 1004 uncompensated).
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 1000U));
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Alert_Limit(&sensor, 25098039));
    TEST_ASSERT_EQUAL_HEX16(1000U, mock_ina226_registers[INA226_ALERT_LIM_REG]);
}

void test_INA226_Set_Alert_Limit_Should_Return_I2C_Error_On_Read_Or_Write_Fail(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Alert_Pin_Function(&sensor, INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT));
    mock_ina226_registers[INA226_ALERT_LIM_REG] = 0x1234U;

    // 1. Fail while reading current alert function from Mask/Enable register.
    mock_i2c_read_fail = true;
    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Set_Alert_Limit(&sensor, 2500));
    mock_i2c_read_fail = false;
    TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_ALERT_LIM_REG]);

    // 2. Read succeeds, but writing to Alert Limit register fails.
    mock_i2c_write_fail = true;
    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Set_Alert_Limit(&sensor, 2500));
    mock_i2c_write_fail = false;
    TEST_ASSERT_EQUAL_HEX16(0x1234U, mock_ina226_registers[INA226_ALERT_LIM_REG]);
}

// =========================================================================
// Tests for INA226_Get_Alert_Status
// =========================================================================

void test_INA226_Get_Alert_Status_Should_Return_Error_On_Invalid_Params(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    ina226_handle_t sensor_null_cfg = { .cfg = NULL, .current_lsb_q16_16_uA = 0U };
    INA226_Alert_Status_t alert_status = INA226_ALERT_STATUS_NONE;

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Get_Alert_Status(NULL, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Get_Alert_Status(NULL, &alert_status));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Get_Alert_Status(&sensor, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Get_Alert_Status(&sensor_null_cfg, &alert_status));
}

void test_INA226_Get_Alert_Status_Should_Read_Correct_Alert_Status(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    INA226_Alert_Status_t alert_status = INA226_ALERT_STATUS_NONE;

    mock_ina226_registers[INA226_MASK_EN_REG] = (uint16_t)(0xFFFFU & INA226_MASK_EN_AFF_BIT);
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Get_Alert_Status(&sensor, &alert_status),
        "INA226_Get_Alert_Status not return INA226_OK."
    );
    TEST_ASSERT_EQUAL(INA226_ALERT_STATUS_LIMIT_EXCEEDED, alert_status);

    mock_ina226_registers[INA226_MASK_EN_REG] = (uint16_t)(0xFFFFU & (INA226_MASK_EN_AFF_BIT | INA226_MASK_EN_CVRF_BIT));
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Get_Alert_Status(&sensor, &alert_status),
        "INA226_Get_Alert_Status not return INA226_OK."
    );
    TEST_ASSERT_EQUAL(INA226_ALERT_STATUS_BOTH, alert_status);

    mock_ina226_registers[INA226_MASK_EN_REG] = (uint16_t)(0xFFFFU & INA226_MASK_EN_CVRF_BIT);
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Get_Alert_Status(&sensor, &alert_status),
        "INA226_Get_Alert_Status not return INA226_OK."
    );
    TEST_ASSERT_EQUAL(INA226_ALERT_STATUS_CONVERSION_READY, alert_status);

    mock_ina226_registers[INA226_MASK_EN_REG] = 0x0000U;
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Get_Alert_Status(&sensor, &alert_status),
        "INA226_Get_Alert_Status not return INA226_OK."
    );
    TEST_ASSERT_EQUAL(INA226_ALERT_STATUS_NONE, alert_status);
}

void test_INA226_Get_Alert_Status_Should_Clear_AFF_And_CVRF_Flags_On_Read(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));
    INA226_Alert_Status_t alert_status = INA226_ALERT_STATUS_NONE;

    uint16_t preserved_bits = (uint16_t)(((uint16_t)INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT_CVR << INA226_MASK_ENABLE_ALERT_FUNC_POS) |
                                         INA226_MASK_EN_LEN_BIT);
    mock_ina226_registers[INA226_MASK_EN_REG] = (uint16_t)(preserved_bits | INA226_MASK_EN_AFF_BIT | INA226_MASK_EN_CVRF_BIT);

    // First read reports both flags asserted and hardware-clears AFF and CVRF.
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Get_Alert_Status(&sensor, &alert_status));
    TEST_ASSERT_EQUAL(INA226_ALERT_STATUS_BOTH, alert_status);
    TEST_ASSERT_EQUAL_HEX16(preserved_bits, mock_ina226_registers[INA226_MASK_EN_REG]);

    // Consecutive read without new alert/conversion must report NONE while keeping configuration bits intact.
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Get_Alert_Status(&sensor, &alert_status));
    TEST_ASSERT_EQUAL(INA226_ALERT_STATUS_NONE, alert_status);
    TEST_ASSERT_EQUAL_HEX16(preserved_bits, mock_ina226_registers[INA226_MASK_EN_REG]);
}

// =========================================================================
// Tests for INA226_Set_Alert_Latch
// =========================================================================

void test_INA226_Set_Alert_Latch_Should_Return_Invalid_Param_Error_On_Null_Pointer(void) {
    ina226_handle_t sensor_null_cfg = { .cfg = NULL, .current_lsb_q16_16_uA = 0U };

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Alert_Latch(NULL, INA226_ALERT_LATCH_ENABLE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Set_Alert_Latch(&sensor_null_cfg, INA226_ALERT_LATCH_ENABLE));
}

void test_INA226_Set_Alert_Latch_Should_Return_Invalid_Param_Error_On_Invalid_Options(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Alert_Latch(&sensor, 2U));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Alert_Latch(&sensor, 255U));
}

void test_INA226_Set_Alert_Latch_Should_Write_Correct_Bit_To_Register(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &cfg));

    // Pre-configure an alert function in bits [15:10] to verify RMW preserves upper bits.
    uint16_t preserved_func_bits = (uint16_t)((uint16_t)INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT << INA226_MASK_ENABLE_ALERT_FUNC_POS);
    mock_ina226_registers[INA226_MASK_EN_REG] = preserved_func_bits;

    // Test Enable
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Latch(&sensor, INA226_ALERT_LATCH_ENABLE),
        "INA226_Set_Alert_Latch not return INA226_OK for Enable."
    );
    TEST_ASSERT_EQUAL_HEX16((uint16_t)(preserved_func_bits | INA226_MASK_EN_LEN_BIT), mock_ina226_registers[INA226_MASK_EN_REG]);

    // Test Transparent (Disable)
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Alert_Latch(&sensor, INA226_ALERT_LATCH_TRANSPARENT),
        "INA226_Set_Alert_Latch not return INA226_OK for Transparent."
    );
    TEST_ASSERT_EQUAL_HEX16(preserved_func_bits, mock_ina226_registers[INA226_MASK_EN_REG]);
}

int main(void) {
    UNITY_BEGIN();

    // INA226_Set_Alert_Pin_Function
    RUN_TEST(test_INA226_Set_Alert_Pin_Function_Should_Return_Error_On_Invalid_Params);
    RUN_TEST(test_INA226_Set_Alert_Pin_Function_Should_Do_Correct_Bitwise_Operation);

    // INA226_Get_Alert_Pin_Function
    RUN_TEST(test_INA226_Get_Alert_Pin_Function_Should_Return_Error_On_Invalid_Params);
    RUN_TEST(test_INA226_Get_Alert_Pin_Function_Should_Read_Correct_Alert_Function_Option);

    // INA226_Set_Alert_Limit
    RUN_TEST(test_INA226_Set_Alert_Limit_Should_Return_Error_On_Invalid_Params);
    RUN_TEST(test_INA226_Set_Alert_Limit_Should_Return_Invalid_State_When_No_Limit_Function_Configured);
    RUN_TEST(test_INA226_Set_Alert_Limit_Should_Return_Error_Math_Overflow_For_Invalid_Shunt_Limit_Values);
    RUN_TEST(test_INA226_Set_Alert_Limit_Should_Return_Error_Math_Overflow_For_Invalid_Bus_Limit_Values);
    RUN_TEST(test_INA226_Set_Alert_Limit_Should_Return_Error_Math_Overflow_For_Invalid_Power_Limit_Values);
    RUN_TEST(test_INA226_Set_Alert_Limit_Should_Accept_Int32_Max_Power_Limit_For_Large_Power_LSB);
    RUN_TEST(test_INA226_Set_Alert_Limit_Should_Return_Invalid_Param_For_Negative_Bus_Limit_Values);
    RUN_TEST(test_INA226_Set_Alert_Limit_Should_Return_Invalid_Param_For_Negative_Power_Limit_Values);
    RUN_TEST(test_INA226_Set_Alert_Limit_Should_Write_Correct_Limit_Value_To_Register_For_Shunt);
    RUN_TEST(test_INA226_Set_Alert_Limit_Should_Write_Correct_Limit_Value_To_Register_For_Bus);
    RUN_TEST(test_INA226_Set_Alert_Limit_Should_Write_Correct_Limit_Value_To_Register_For_Power);
    RUN_TEST(test_INA226_Set_Alert_Limit_Should_Return_I2C_Error_On_Read_Or_Write_Fail);

    // INA226_Get_Alert_Status
    RUN_TEST(test_INA226_Get_Alert_Status_Should_Return_Error_On_Invalid_Params);
    RUN_TEST(test_INA226_Get_Alert_Status_Should_Read_Correct_Alert_Status);
    RUN_TEST(test_INA226_Get_Alert_Status_Should_Clear_AFF_And_CVRF_Flags_On_Read);

    // INA226_Set_Alert_Latch
    RUN_TEST(test_INA226_Set_Alert_Latch_Should_Return_Invalid_Param_Error_On_Null_Pointer);
    RUN_TEST(test_INA226_Set_Alert_Latch_Should_Return_Invalid_Param_Error_On_Invalid_Options);
    RUN_TEST(test_INA226_Set_Alert_Latch_Should_Write_Correct_Bit_To_Register);

    return UNITY_END();
}
