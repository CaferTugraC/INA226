#include "ina226_regs.h"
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

void test_INA226_Config_Functions_Should_Not_Perform_I2C_Read(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_1024, INA226_CT_140_US, INA226_CT_204_US);

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

    mock_i2c_read_fail = true;

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Averaging_Mode(&sensor, INA226_AVG_16));
    TEST_ASSERT_EQUAL_HEX16(sensor.configuration_shadow_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Bus_Voltage_Conversion_Time(&sensor, INA226_CT_140_US));
    TEST_ASSERT_EQUAL_HEX16(sensor.configuration_shadow_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Shunt_Voltage_Conversion_Time(&sensor, INA226_CT_204_US));
    TEST_ASSERT_EQUAL_HEX16(sensor.configuration_shadow_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Power_Down(&sensor));
    TEST_ASSERT_EQUAL_HEX16(sensor.configuration_shadow_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Configure_Measurement(&sensor, &meas_cfg));
    TEST_ASSERT_EQUAL_HEX16(sensor.configuration_shadow_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Start_Continuous_Measurement(&sensor, &meas_cfg, INA226_CONTINUOUS_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL_HEX16(sensor.configuration_shadow_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Start_Continuous_Measurement(&sensor, NULL, INA226_CONTINUOUS_SHUNT_VOLTAGE));
    TEST_ASSERT_EQUAL_HEX16(sensor.configuration_shadow_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Trigger_Measurement(&sensor, &meas_cfg, INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE));
    TEST_ASSERT_EQUAL_HEX16(sensor.configuration_shadow_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Trigger_Measurement(&sensor, NULL, INA226_TRIGGERED_SHUNT_VOLTAGE));
    TEST_ASSERT_EQUAL_HEX16(sensor.configuration_shadow_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    mock_i2c_read_fail = false;
}

void test_INA226_Config_Functions_Should_Return_I2C_Error_And_Preserve_State_On_Write_Fail(void) {
    // Covers all shadow-based CONFIG register writers:
    // INA226_Set_*, INA226_Power_Down, INA226_Configure_Measurement,
    // INA226_Start_Continuous_Measurement, INA226_Trigger_Measurement.
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_1024, INA226_CT_140_US, INA226_CT_204_US);

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

    uint16_t expected_config_reg = mock_ina226_registers[INA226_CONFIG_REG];
    uint16_t expected_handle_configuration_shadow_reg = sensor.configuration_shadow_reg;

    mock_i2c_write_fail = true;
    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Trigger_Measurement(&sensor, NULL, INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE));
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_handle_configuration_shadow_reg, sensor.configuration_shadow_reg);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Trigger_Measurement(&sensor, &meas_cfg, INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE));
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_handle_configuration_shadow_reg, sensor.configuration_shadow_reg);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Start_Continuous_Measurement(&sensor, NULL, INA226_CONTINUOUS_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_handle_configuration_shadow_reg, sensor.configuration_shadow_reg);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Start_Continuous_Measurement(&sensor, &meas_cfg, INA226_CONTINUOUS_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_handle_configuration_shadow_reg, sensor.configuration_shadow_reg);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Set_Averaging_Mode(&sensor, INA226_AVG_1024));
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_handle_configuration_shadow_reg, sensor.configuration_shadow_reg);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Set_Shunt_Voltage_Conversion_Time(&sensor, INA226_CT_140_US));
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_handle_configuration_shadow_reg, sensor.configuration_shadow_reg);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Set_Bus_Voltage_Conversion_Time(&sensor, INA226_CT_204_US));
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_handle_configuration_shadow_reg, sensor.configuration_shadow_reg);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Power_Down(&sensor));
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_handle_configuration_shadow_reg, sensor.configuration_shadow_reg);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Configure_Measurement(&sensor, &meas_cfg));
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_handle_configuration_shadow_reg, sensor.configuration_shadow_reg);
    mock_i2c_write_fail = false;

}

// =========================================================================
// Tests for INA226_Prepare_Meas_Config
// =========================================================================

void test_INA226_Prepare_Meas_Config_Should_Keep_Meas_Config_State_On_Invalid_Meas_Cfg(void) {
    ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_64, INA226_CT_588_US, INA226_CT_2116_US);
    const ina226_meas_config_t expected_meas_cfg = meas_cfg;

    const uint8_t invalid_values[] = { 8U, 0xFFU };
    const size_t num_invalid = sizeof(invalid_values) / sizeof(invalid_values[0]);

    for (size_t i = 0U; i < num_invalid; i++) {
        uint8_t bad = invalid_values[i];

        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Prepare_Meas_Config(
                                                            &meas_cfg,
                                                            (INA226_Avg_Time_t)bad,
                                                            INA226_CT_204_US,
                                                            INA226_CT_140_US));
        TEST_ASSERT_EQUAL_UINT8(expected_meas_cfg.avg_mode, meas_cfg.avg_mode);
        TEST_ASSERT_EQUAL_UINT8(expected_meas_cfg.vbus_ct, meas_cfg.vbus_ct);
        TEST_ASSERT_EQUAL_UINT8(expected_meas_cfg.vsh_ct, meas_cfg.vsh_ct);

        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Prepare_Meas_Config(
                                                            &meas_cfg,
                                                            INA226_AVG_1024,
                                                            (INA226_Conv_Time_t)bad,
                                                            INA226_CT_140_US));
        TEST_ASSERT_EQUAL_UINT8(expected_meas_cfg.avg_mode, meas_cfg.avg_mode);
        TEST_ASSERT_EQUAL_UINT8(expected_meas_cfg.vbus_ct, meas_cfg.vbus_ct);
        TEST_ASSERT_EQUAL_UINT8(expected_meas_cfg.vsh_ct, meas_cfg.vsh_ct);

        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Prepare_Meas_Config(
                                                            &meas_cfg,
                                                            INA226_AVG_1024,
                                                            INA226_CT_204_US,
                                                            (INA226_Conv_Time_t)bad));
        TEST_ASSERT_EQUAL_UINT8(expected_meas_cfg.avg_mode, meas_cfg.avg_mode);
        TEST_ASSERT_EQUAL_UINT8(expected_meas_cfg.vbus_ct, meas_cfg.vbus_ct);
        TEST_ASSERT_EQUAL_UINT8(expected_meas_cfg.vsh_ct, meas_cfg.vsh_ct);
    }

    TEST_ASSERT_EQUAL_HEX8(0U, mock_last_dev_addr);
}

void test_INA226_Prepare_Meas_Config_Should_Update_Meas_Config_Struct_On_Correct_Inputs(void) {
    // Seed with invalid/dirty values to verify prior struct contents are not validated and are overwritten.
    ina226_meas_config_t meas_cfg = { .avg_mode = 0xFFU, .vbus_ct = 0xFFU, .vsh_ct = 0xFFU };

    for (uint8_t avg = INA226_AVG_1; avg <= INA226_AVG_1024; avg++) {
        for (uint8_t vbus = INA226_CT_140_US; vbus <= INA226_CT_8244_US; vbus++) {
            for (uint8_t vsh = INA226_CT_140_US; vsh <= INA226_CT_8244_US; vsh++) {
                TEST_ASSERT_EQUAL(INA226_OK, INA226_Prepare_Meas_Config(
                                                 &meas_cfg,
                                                 (INA226_Avg_Time_t)avg,
                                                 (INA226_Conv_Time_t)vbus,
                                                 (INA226_Conv_Time_t)vsh));
                TEST_ASSERT_EQUAL_UINT8(avg, meas_cfg.avg_mode);
                TEST_ASSERT_EQUAL_UINT8(vbus, meas_cfg.vbus_ct);
                TEST_ASSERT_EQUAL_UINT8(vsh, meas_cfg.vsh_ct);
            }
        }
    }

    TEST_ASSERT_EQUAL_HEX8(0U, mock_last_dev_addr);
}

void test_INA226_Prepare_Meas_Config_Should_Return_Error_Invalid_Param_On_Invalid_Inputs(void) {
    ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_4, INA226_CT_332_US, INA226_CT_588_US);

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Prepare_Meas_Config(NULL, INA226_AVG_1, INA226_CT_1100_US, INA226_CT_1100_US));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Prepare_Meas_Config(NULL, 0xFFU, 0xFFU, 0xFFU));

    for (uint16_t i = (uint16_t)INA226_AVG_1024 + 1U; i <= UINT8_MAX; i++) {
        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Prepare_Meas_Config(
                                                        &meas_cfg,
                                                        (INA226_Avg_Time_t)i,
                                                        INA226_CT_1100_US,
                                                        INA226_CT_1100_US));
    }

    for (uint16_t i = (uint16_t)INA226_CT_8244_US + 1U; i <= UINT8_MAX; i++) {
        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Prepare_Meas_Config(
                                                        &meas_cfg,
                                                        INA226_AVG_1,
                                                        (INA226_Conv_Time_t)i,
                                                        INA226_CT_1100_US));

        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Prepare_Meas_Config(
                                                        &meas_cfg,
                                                        INA226_AVG_1,
                                                        INA226_CT_1100_US,
                                                        (INA226_Conv_Time_t)i));
    }

    TEST_ASSERT_EQUAL_HEX8(0U, mock_last_dev_addr);
}

// =========================================================================
// Tests for INA226_Configure_Measurement
// =========================================================================

void test_INA226_Configure_Measurement_Should_Change_Handle_Config_Reg_And_Device_Config_Reg_Correctly(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);

    // First config sets high bits (all-ones AVG/VBUS_CT); second config clears them to verify proper bit masking.
    const ina226_meas_config_t meas_configs[] = {
        INA226_MEAS_CONFIG_INIT(INA226_AVG_1024, INA226_CT_8244_US, INA226_CT_4156_US),
        INA226_MEAS_CONFIG_INIT(INA226_AVG_1,    INA226_CT_140_US,  INA226_CT_204_US)
    };
    const size_t num_configs = sizeof(meas_configs) / sizeof(meas_configs[0]);

    const INA226_Mode_t allowed_modes[] = {
        INA226_SHUT_DOWN,
        INA226_SHUT_DOWN_ALT,
        INA226_CONTINUOUS_SHUNT_VOLTAGE,
        INA226_CONTINUOUS_BUS_VOLTAGE,
        INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE
    };
    const size_t num_modes = sizeof(allowed_modes) / sizeof(allowed_modes[0]);

    const uint16_t meas_fields_mask = (uint16_t)(INA226_CONFIG_AVG_MASK | INA226_CONFIG_BUS_CT_MASK | INA226_CONFIG_SHUNT_CT_MASK);

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK");

    for (size_t m = 0U; m < num_modes; m++) {
        INA226_Mode_t mode = allowed_modes[m];

        // Seed both shadow and mock device register into the allowed operating mode.
        sensor.configuration_shadow_reg = (uint16_t)((sensor.configuration_shadow_reg & (uint16_t)~INA226_CONFIG_MODE_MASK) |
                                                     ((uint16_t)mode << INA226_CONFIG_MODE_POS));
        mock_ina226_registers[INA226_CONFIG_REG] = sensor.configuration_shadow_reg;

        for (size_t c = 0U; c < num_configs; c++) {
            const ina226_meas_config_t *mc = &meas_configs[c];
            uint16_t expected_reg = (uint16_t)((sensor.configuration_shadow_reg & (uint16_t)~meas_fields_mask) |
                                               ((uint16_t)mc->avg_mode << INA226_CONFIG_AVG_POS) |
                                               ((uint16_t)mc->vbus_ct << INA226_CONFIG_BUS_CT_POS) |
                                               ((uint16_t)mc->vsh_ct << INA226_CONFIG_SHUNT_CT_POS));

            TEST_ASSERT_EQUAL(INA226_OK, INA226_Configure_Measurement(&sensor, mc));
            TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
            TEST_ASSERT_EQUAL_HEX16(expected_reg, sensor.configuration_shadow_reg);
        }
    }
}

void test_INA226_Configure_Measurement_Should_Use_Only_And_One_I2C_Write_Operation(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_1024, INA226_CT_140_US, INA226_CT_204_US);

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK");

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Configure_Measurement(&sensor, &meas_cfg));
    TEST_ASSERT_EQUAL_UINT64(1U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
}

void test_INA226_Configure_Measurement_Should_Not_Call_I2C_And_Keep_State_On_Invalid_Param_Or_State(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    ina226_meas_config_t valid_meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_1024, INA226_CT_140_US, INA226_CT_204_US);
    ina226_meas_config_t invalid_meas_cfg = { .avg_mode = 0xFFU, .vbus_ct = INA226_CT_140_US, .vsh_ct = INA226_CT_140_US };

    // 1. Uninitialized handle -> INA226_ERR_INVALID_STATE, 0 I2C, state unchanged.
    uint16_t expected_shadow = sensor.configuration_shadow_reg;
    uint16_t expected_config_reg = mock_ina226_registers[INA226_CONFIG_REG];

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Configure_Measurement(&sensor, &valid_meas_cfg));
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    // 2. Initialized handle with non-default state: invalid params -> 0 I2C, state unchanged.
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK");
    
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Set_Averaging_Mode(&sensor, INA226_AVG_16),
        "INA226_Set_Averaging_Mode not return INA226_OK");

    mock_i2c_read_count = 0U;
    mock_i2c_write_count = 0U;
    expected_shadow = sensor.configuration_shadow_reg;
    expected_config_reg = mock_ina226_registers[INA226_CONFIG_REG];

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Configure_Measurement(&sensor, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Configure_Measurement(&sensor, &invalid_meas_cfg));
    invalid_meas_cfg = (ina226_meas_config_t){ .avg_mode = INA226_AVG_1, .vbus_ct = 0xFFU, .vsh_ct = INA226_CT_140_US };
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Configure_Measurement(&sensor, &invalid_meas_cfg));
    invalid_meas_cfg = (ina226_meas_config_t){ .avg_mode = INA226_AVG_1, .vbus_ct = INA226_CT_140_US, .vsh_ct = 0xFFU };
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Configure_Measurement(&sensor, &invalid_meas_cfg));

    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    // 3. Triggered operating mode -> INA226_ERR_INVALID_STATE, 0 I2C, state unchanged.
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Trigger_Measurement(&sensor, NULL, INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE),
        "INA226_Trigger_Measurement not return INA226_OK");

    mock_i2c_read_count = 0U;
    mock_i2c_write_count = 0U;
    expected_shadow = sensor.configuration_shadow_reg;
    expected_config_reg = mock_ina226_registers[INA226_CONFIG_REG];

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Configure_Measurement(&sensor, &valid_meas_cfg));
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);
}

void test_INA226_Configure_Measurement_Should_Return_Err_Invalid_Param_And_Invalid_State_On_Invalid_Inputs_And_States(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_DEFAULT;
    const ina226_meas_config_t invalid_meas_cfg = { .avg_mode = 8U, .vbus_ct = INA226_CT_140_US, .vsh_ct = INA226_CT_140_US };

    // Uninitialized handle: valid params -> INVALID_STATE; invalid params -> INVALID_PARAM (error precedence).
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Configure_Measurement(&sensor, &meas_cfg));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Configure_Measurement(&sensor, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Configure_Measurement(&sensor, &invalid_meas_cfg));

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK");

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Configure_Measurement(NULL, &meas_cfg));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Configure_Measurement(&sensor, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Configure_Measurement(NULL, NULL));

    // All triggered modes must return INA226_ERR_INVALID_STATE, while invalid params still take precedence.
    const INA226_Mode_t triggered_modes[] = {
        INA226_TRIGGERED_SHUNT_VOLTAGE,
        INA226_TRIGGERED_BUS_VOLTAGE,
        INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE
    };
    const size_t num_triggered = sizeof(triggered_modes) / sizeof(triggered_modes[0]);

    for (size_t i = 0U; i < num_triggered; i++) {
        TEST_ASSERT_EQUAL(INA226_OK, INA226_Trigger_Measurement(&sensor, NULL, triggered_modes[i]));
        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Configure_Measurement(&sensor, &meas_cfg));
        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Configure_Measurement(&sensor, NULL));
        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Configure_Measurement(&sensor, &invalid_meas_cfg));
    }

    // Switch back to a valid continuous mode and validate every field independently across [8..255].
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Start_Continuous_Measurement(&sensor, NULL, INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE));

    for (uint16_t i = (uint16_t)INA226_AVG_1024 + 1U; i <= UINT8_MAX; i++) {
        meas_cfg.avg_mode = (INA226_Avg_Time_t)i;
        meas_cfg.vbus_ct = INA226_CT_140_US;
        meas_cfg.vsh_ct = INA226_CT_140_US;
        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Configure_Measurement(&sensor, &meas_cfg));
    }

    for (uint16_t i = (uint16_t)INA226_CT_8244_US + 1U; i <= UINT8_MAX; i++) {
        meas_cfg.avg_mode = INA226_AVG_1024;
        meas_cfg.vbus_ct = (INA226_Conv_Time_t)i;
        meas_cfg.vsh_ct = INA226_CT_140_US;
        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Configure_Measurement(&sensor, &meas_cfg));

        meas_cfg.avg_mode = INA226_AVG_1024;
        meas_cfg.vbus_ct = INA226_CT_140_US;
        meas_cfg.vsh_ct = (INA226_Conv_Time_t)i;
        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Configure_Measurement(&sensor, &meas_cfg));
    }
}

// =========================================================================
// Tests for INA226_Power_Down
// =========================================================================

void test_INA226_Power_Down_Should_Set_Mode_Bits_And_Keep_Averaging_And_Conversion_Time_Options_Correctly(void) {

    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_1024, INA226_CT_140_US, INA226_CT_204_US);

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

    // Transition from default continuous mode to power-down.
    uint16_t expected_reg = (uint16_t)(mock_ina226_registers[INA226_CONFIG_REG] & ~INA226_CONFIG_MODE_MASK) 
                            | ((uint16_t)INA226_SHUT_DOWN << INA226_CONFIG_MODE_POS);
    uint16_t expected_shadow = (uint16_t)(sensor.configuration_shadow_reg & ~INA226_CONFIG_MODE_MASK) 
                            | ((uint16_t)INA226_SHUT_DOWN << INA226_CONFIG_MODE_POS);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Power_Down(&sensor));
    TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);

    // Calling power-down again while already in power-down with non-default settings must preserve them.
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Configure_Measurement(&sensor, &meas_cfg),
        "INA226_Configure_Measurement not return INA226_OK"
    );

    expected_reg = mock_ina226_registers[INA226_CONFIG_REG];
    expected_shadow = sensor.configuration_shadow_reg;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Power_Down(&sensor));
    TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);

    // Transition from triggered mode with non-default settings back to power-down.
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Trigger_Measurement(&sensor, NULL, INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE),
        "INA226_Trigger_Measurement not return INA226_OK"
    );
    expected_reg = (uint16_t)((mock_ina226_registers[INA226_CONFIG_REG] & (uint16_t)~INA226_CONFIG_MODE_MASK) |
                              ((uint16_t)INA226_SHUT_DOWN << INA226_CONFIG_MODE_POS));
    expected_shadow = (uint16_t)((sensor.configuration_shadow_reg & (uint16_t)~INA226_CONFIG_MODE_MASK) |
                                 ((uint16_t)INA226_SHUT_DOWN << INA226_CONFIG_MODE_POS));
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Power_Down(&sensor));
    TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
}

void test_INA226_Power_Down_Should_Return_Err_Invalid_Param_And_Invalid_State_On_Invalid_Input_And_State(void) {

    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Power_Down(&sensor));

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Power_Down(NULL));
}

void test_INA226_Power_Down_Should_Not_Call_I2C_And_Keep_State_On_Invalid_Param_Or_State(void) {

    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);

    uint16_t expected_shadow = sensor.configuration_shadow_reg;
    uint16_t expected_reg = mock_ina226_registers[INA226_CONFIG_REG];

    mock_i2c_read_count = 0U;
    mock_i2c_write_count = 0U;
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Power_Down(&sensor));
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_HEX16(expected_reg,  mock_ina226_registers[INA226_CONFIG_REG]);
    

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

    expected_shadow = sensor.configuration_shadow_reg;
    expected_reg = mock_ina226_registers[INA226_CONFIG_REG];
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Power_Down(NULL));
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_HEX16(expected_reg,  mock_ina226_registers[INA226_CONFIG_REG]);
}

void test_INA226_Power_Down_Should_Return_Err_I2C_On_I2C_Failure_And_Keep_Handle_And_Sensor_State(void) {

    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

    uint16_t expected_reg = mock_ina226_registers[INA226_CONFIG_REG];
    uint16_t expected_shadow = sensor.configuration_shadow_reg;

    mock_i2c_write_fail = true;
    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Power_Down(&sensor));
    TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    mock_i2c_write_fail = false;
}

void test_INA226_Power_Down_Should_Use_Only_One_I2C_Write_Call(void) {

    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

    mock_i2c_read_count = 0U;
    mock_i2c_write_count = 0U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Power_Down(&sensor));
    TEST_ASSERT_EQUAL_UINT64(1U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
}

// =========================================================================
// Tests for INA226_Set_Averaging_Mode
// =========================================================================

void test_INA226_Set_Averaging_Mode_Should_Return_Invalid_Param_Error_On_Null_Pointer(void) {
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Averaging_Mode(NULL, INA226_AVG_1));
}

void test_INA226_Set_Averaging_Mode_Should_Return_Invalid_State_Error_On_Non_Init_Handle(void) {
    ina226_handle_t sensor = {0};

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Set_Averaging_Mode(&sensor, INA226_AVG_1024));
}

void test_INA226_Set_Averaging_Mode_Should_Return_Invalid_Param_Error_On_Invalid_Avg_Time_Options(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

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
    ina226_handle_t sensor = {0};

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

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );
    
    for (size_t i = 0U; i < num_avg_time_options; i++) {
        INA226_Avg_Time_t avg_time = avg_time_options[i];

        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Set_Averaging_Mode(&sensor, avg_time),
            "INA226_Set_Averaging_Mode not return INA226_OK."
        );

        uint16_t expected_reg = (uint16_t)(preserved_bits | ((uint16_t)avg_time << INA226_CONFIG_AVG_POS));
        TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
        TEST_ASSERT_EQUAL_HEX16(expected_reg, sensor.configuration_shadow_reg);
    }
}

// =========================================================================
// Tests for INA226_Set_Bus_Voltage_Conversion_Time
// =========================================================================

void test_INA226_Set_Bus_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Null_Pointer(void) {
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Bus_Voltage_Conversion_Time(NULL, INA226_CT_140_US));
}

void test_INA226_Set_Bus_Voltage_Conversion_Time_Should_Return_Invalid_State_Error_On_Non_Init_Handle(void) {
    ina226_handle_t sensor = {0};

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Set_Bus_Voltage_Conversion_Time(&sensor, INA226_CT_140_US));
}

void test_INA226_Set_Bus_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Invalid_Conv_Time_Options(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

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
    ina226_handle_t sensor = {0};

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

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

    for (size_t i = 0U; i < num_options; i++) {
        INA226_Conv_Time_t conv_time = conv_time_options[i];

        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Set_Bus_Voltage_Conversion_Time(&sensor, conv_time),
            "INA226_Set_Bus_Voltage_Conversion_Time not return INA226_OK."
        );

        uint16_t expected_reg = (uint16_t)(preserved_bits | ((uint16_t)conv_time << INA226_CONFIG_BUS_CT_POS));
        TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
        TEST_ASSERT_EQUAL_HEX16(expected_reg, sensor.configuration_shadow_reg);
    }
}

// =========================================================================
// Tests for INA226_Set_Shunt_Voltage_Conversion_Time
// =========================================================================

void test_INA226_Set_Shunt_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Null_Pointer(void) {
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Shunt_Voltage_Conversion_Time(NULL, INA226_CT_140_US));
}

void test_INA226_Set_Shunt_Voltage_Conversion_Time_Should_Return_Invalid_State_Error_On_Non_Init_Handle(void) {
    ina226_handle_t sensor = {0};

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Set_Shunt_Voltage_Conversion_Time(&sensor, INA226_CT_140_US));
}

void test_INA226_Set_Shunt_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Invalid_Conv_Time_Options(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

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
    ina226_handle_t sensor = {0};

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

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

    for (size_t i = 0U; i < num_options; i++) {
        INA226_Conv_Time_t conv_time = conv_time_options[i];

        TEST_ASSERT_EQUAL_MESSAGE(
            INA226_OK,
            INA226_Set_Shunt_Voltage_Conversion_Time(&sensor, conv_time),
            "INA226_Set_Shunt_Voltage_Conversion_Time not return INA226_OK."
        );

        uint16_t expected_reg = (uint16_t)(preserved_bits | ((uint16_t)conv_time << INA226_CONFIG_SHUNT_CT_POS));
        TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
        TEST_ASSERT_EQUAL_HEX16(expected_reg, sensor.configuration_shadow_reg);
    }
}

// =========================================================================
// Tests for INA226_Reset
// =========================================================================

void test_INA226_Reset_Should_Return_Invalid_Param_Error_On_Null_Pointer(void) {
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Reset(NULL));
}

void test_INA226_Reset_Should_Return_Invalid_State_On_Non_Init_Handle(void) {
    ina226_handle_t sensor = {0};

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Reset(&sensor));
}

void test_INA226_Reset_Should_Write_Reset_Command_And_Clear_Handle_Calibration(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_1024, INA226_CT_140_US, INA226_CT_204_US);

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

    // Calibrate first so handle holds a non-zero LSB.
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 100U));
    TEST_ASSERT_NOT_EQUAL_UINT32(0U, sensor.current_lsb_q16_16_uA);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Configure_Measurement(&sensor, &meas_cfg));
    TEST_ASSERT_EQUAL_HEX16(mock_ina226_registers[INA226_CONFIG_REG], sensor.configuration_shadow_reg);
    TEST_ASSERT_NOT_EQUAL_HEX16(INA226_CONFIG_DEFAULT_VAL, sensor.configuration_shadow_reg);

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Reset(&sensor),
        "INA226_Reset not return INA226_OK."
    );

    TEST_ASSERT_EQUAL_HEX16(INA226_CONFIG_RESET_MASK, mock_ina226_registers[INA226_CONFIG_REG]);

    // Reset must zero calibration field while preserving cfg pointer.
    TEST_ASSERT_EQUAL_PTR(&cfg, sensor.cfg);
    TEST_ASSERT_EQUAL_UINT32(0U, sensor.current_lsb_q16_16_uA);
    TEST_ASSERT_EQUAL_HEX16(INA226_CONFIG_DEFAULT_VAL, sensor.configuration_shadow_reg);
}

void test_INA226_Reset_Should_Return_I2C_Error_On_I2C_Write_Fail_And_Keep_State(void) {

    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40, 10000U);
    ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_1024, INA226_CT_140_US, INA226_CT_204_US);

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Calibrate(&sensor, 100U),
        "INA226_Calibrate not return INA226_OK"
    );

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Configure_Measurement(&sensor, &meas_cfg),
        "INA226_Configure_Measurement not return INA226_OK"
    );

    uint16_t expected_config_reg = mock_ina226_registers[INA226_CONFIG_REG];
    uint16_t expected_handle_configuration_shadow_reg = sensor.configuration_shadow_reg;
    TEST_ASSERT_NOT_EQUAL_HEX16(INA226_CONFIG_DEFAULT_VAL, expected_handle_configuration_shadow_reg);

    uint16_t expected_calibration_reg = mock_ina226_registers[INA226_CALIBRATION_REG];
    uint32_t expected_handle_current_lsb = sensor.current_lsb_q16_16_uA;


    mock_i2c_write_fail = true;
    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Reset(&sensor));
    TEST_ASSERT_EQUAL_PTR(&cfg, sensor.cfg);
    // is keep handle and device config reg state
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_handle_configuration_shadow_reg, sensor.configuration_shadow_reg);
    // is keep handle and device current lsb and calibration reg state
    TEST_ASSERT_EQUAL_HEX16(expected_calibration_reg, mock_ina226_registers[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_HEX32(expected_handle_current_lsb, sensor.current_lsb_q16_16_uA);
    mock_i2c_write_fail = false;
}

int main(void) {
    UNITY_BEGIN();

    // Cross-cutting Config Write Error Propagation
    RUN_TEST(test_INA226_Config_Functions_Should_Not_Perform_I2C_Read);
    RUN_TEST(test_INA226_Config_Functions_Should_Return_I2C_Error_And_Preserve_State_On_Write_Fail);

    // INA226_Set_Averaging_Mode
    RUN_TEST(test_INA226_Set_Averaging_Mode_Should_Return_Invalid_Param_Error_On_Null_Pointer);
    RUN_TEST(test_INA226_Set_Averaging_Mode_Should_Return_Invalid_Param_Error_On_Invalid_Avg_Time_Options);
    RUN_TEST(test_INA226_Set_Averaging_Mode_Should_Write_Correct_Avg_Time_Option_To_Register);
    RUN_TEST(test_INA226_Set_Averaging_Mode_Should_Return_Invalid_State_Error_On_Non_Init_Handle);

    // INA226_Set_Bus_Voltage_Conversion_Time
    RUN_TEST(test_INA226_Set_Bus_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Null_Pointer);
    RUN_TEST(test_INA226_Set_Bus_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Invalid_Conv_Time_Options);
    RUN_TEST(test_INA226_Set_Bus_Voltage_Conversion_Time_Should_Write_Correct_Conv_Time_Option_To_Register);
    RUN_TEST(test_INA226_Set_Bus_Voltage_Conversion_Time_Should_Return_Invalid_State_Error_On_Non_Init_Handle);

    // INA226_Set_Shunt_Voltage_Conversion_Time
    RUN_TEST(test_INA226_Set_Shunt_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Null_Pointer);
    RUN_TEST(test_INA226_Set_Shunt_Voltage_Conversion_Time_Should_Return_Invalid_Param_Error_On_Invalid_Conv_Time_Options);
    RUN_TEST(test_INA226_Set_Shunt_Voltage_Conversion_Time_Should_Write_Correct_Conv_Time_Option_To_Register);
    RUN_TEST(test_INA226_Set_Shunt_Voltage_Conversion_Time_Should_Return_Invalid_State_Error_On_Non_Init_Handle);

    // INA226_Reset
    RUN_TEST(test_INA226_Reset_Should_Return_Invalid_Param_Error_On_Null_Pointer);
    RUN_TEST(test_INA226_Reset_Should_Return_Invalid_State_On_Non_Init_Handle);
    RUN_TEST(test_INA226_Reset_Should_Write_Reset_Command_And_Clear_Handle_Calibration);
    RUN_TEST(test_INA226_Reset_Should_Return_I2C_Error_On_I2C_Write_Fail_And_Keep_State);

    // INA226_Prepare_Meas_Config
    RUN_TEST(test_INA226_Prepare_Meas_Config_Should_Return_Error_Invalid_Param_On_Invalid_Inputs);
    RUN_TEST(test_INA226_Prepare_Meas_Config_Should_Keep_Meas_Config_State_On_Invalid_Meas_Cfg);
    RUN_TEST(test_INA226_Prepare_Meas_Config_Should_Update_Meas_Config_Struct_On_Correct_Inputs);

    // INA226_Configure_Measurement
    RUN_TEST(test_INA226_Configure_Measurement_Should_Return_Err_Invalid_Param_And_Invalid_State_On_Invalid_Inputs_And_States);
    RUN_TEST(test_INA226_Configure_Measurement_Should_Change_Handle_Config_Reg_And_Device_Config_Reg_Correctly);
    RUN_TEST(test_INA226_Configure_Measurement_Should_Use_Only_And_One_I2C_Write_Operation);
    RUN_TEST(test_INA226_Configure_Measurement_Should_Not_Call_I2C_And_Keep_State_On_Invalid_Param_Or_State);

    // INA226_Power_Down
    RUN_TEST(test_INA226_Power_Down_Should_Set_Mode_Bits_And_Keep_Averaging_And_Conversion_Time_Options_Correctly);
    RUN_TEST(test_INA226_Power_Down_Should_Return_Err_Invalid_Param_And_Invalid_State_On_Invalid_Input_And_State);
    RUN_TEST(test_INA226_Power_Down_Should_Not_Call_I2C_And_Keep_State_On_Invalid_Param_Or_State);
    RUN_TEST(test_INA226_Power_Down_Should_Return_Err_I2C_On_I2C_Failure_And_Keep_Handle_And_Sensor_State);
    RUN_TEST(test_INA226_Power_Down_Should_Use_Only_One_I2C_Write_Call);
    
    return UNITY_END();
}
