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

// =========================================================================
// Tests for INA226_Start_Continuous_Measurement
// =========================================================================

void test_INA226_Start_Continuous_Measurement_Should_Update_Mode_And_Meas_Config_Correctly(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);

    // First config sets high bits; second clears them to verify proper bit masking.
    const ina226_meas_config_t meas_configs[] = {
        INA226_MEAS_CONFIG_INIT(INA226_AVG_1024, INA226_CT_8244_US, INA226_CT_4156_US),
        INA226_MEAS_CONFIG_INIT(INA226_AVG_1,    INA226_CT_140_US,  INA226_CT_204_US)
    };
    const size_t num_configs = sizeof(meas_configs) / sizeof(meas_configs[0]);

    const INA226_Mode_t initial_modes[] = {
        INA226_SHUT_DOWN,
        INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE,
        INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE
    };
    const size_t num_initial_modes = sizeof(initial_modes) / sizeof(initial_modes[0]);

    const INA226_Mode_t continuous_modes[] = {
        INA226_CONTINUOUS_SHUNT_VOLTAGE,
        INA226_CONTINUOUS_BUS_VOLTAGE,
        INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE
    };
    const size_t num_continuous_modes = sizeof(continuous_modes) / sizeof(continuous_modes[0]);

    const uint16_t updated_fields_mask = (uint16_t)(INA226_CONFIG_AVG_MASK |
                                                    INA226_CONFIG_BUS_CT_MASK |
                                                    INA226_CONFIG_SHUNT_CT_MASK |
                                                    INA226_CONFIG_MODE_MASK);

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK."
    );

    for (size_t im = 0U; im < num_initial_modes; im++) {
        sensor.configuration_shadow_reg = (uint16_t)((sensor.configuration_shadow_reg & (uint16_t)~INA226_CONFIG_MODE_MASK) |
                                                     ((uint16_t)initial_modes[im] << INA226_CONFIG_MODE_POS));
        mock_ina226_registers[INA226_CONFIG_REG] = sensor.configuration_shadow_reg;

        for (size_t m = 0U; m < num_continuous_modes; m++) {
            INA226_Mode_t target_mode = continuous_modes[m];

            for (size_t c = 0U; c < num_configs; c++) {
                const ina226_meas_config_t *mc = &meas_configs[c];
                uint16_t expected_reg = (uint16_t)((sensor.configuration_shadow_reg & (uint16_t)~updated_fields_mask) |
                                                   ((uint16_t)mc->avg_mode << INA226_CONFIG_AVG_POS) |
                                                   ((uint16_t)mc->vbus_ct << INA226_CONFIG_BUS_CT_POS) |
                                                   ((uint16_t)mc->vsh_ct << INA226_CONFIG_SHUNT_CT_POS) |
                                                   ((uint16_t)target_mode << INA226_CONFIG_MODE_POS));

                TEST_ASSERT_EQUAL(INA226_OK, INA226_Start_Continuous_Measurement(&sensor, mc, target_mode));
                TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
                TEST_ASSERT_EQUAL_HEX16(expected_reg, sensor.configuration_shadow_reg);
            }
        }
    }
}

void test_INA226_Start_Continuous_Measurement_Should_Preserve_Meas_Settings_When_Meas_Cfg_Is_Null(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    const ina226_meas_config_t non_default_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_64, INA226_CT_588_US, INA226_CT_2116_US);

    const INA226_Mode_t continuous_modes[] = {
        INA226_CONTINUOUS_SHUNT_VOLTAGE,
        INA226_CONTINUOUS_BUS_VOLTAGE,
        INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE
    };
    const size_t num_modes = sizeof(continuous_modes) / sizeof(continuous_modes[0]);

    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Init(&sensor, &cfg), "INA226_Init not return INA226_OK.");
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Configure_Measurement(&sensor, &non_default_cfg), "INA226_Configure_Measurement not return INA226_OK.");
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Power_Down(&sensor), "INA226_Power_Down not return INA226_OK.");

    uint16_t preserved_upper_bits = (uint16_t)(sensor.configuration_shadow_reg & (uint16_t)~INA226_CONFIG_MODE_MASK);

    // Transition from power-down and between continuous modes with meas_cfg == NULL.
    for (size_t i = 0U; i < num_modes; i++) {
        uint16_t expected_reg = (uint16_t)(preserved_upper_bits | ((uint16_t)continuous_modes[i] << INA226_CONFIG_MODE_POS));

        TEST_ASSERT_EQUAL(INA226_OK, INA226_Start_Continuous_Measurement(&sensor, NULL, continuous_modes[i]));
        TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
        TEST_ASSERT_EQUAL_HEX16(expected_reg, sensor.configuration_shadow_reg);
    }

    // Transition from triggered mode with meas_cfg == NULL must also preserve measurement settings.
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Trigger_Measurement(&sensor, NULL, INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE),
        "INA226_Trigger_Measurement not return INA226_OK."
    );
    uint16_t expected_reg = (uint16_t)(preserved_upper_bits | ((uint16_t)INA226_CONTINUOUS_BUS_VOLTAGE << INA226_CONFIG_MODE_POS));
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Start_Continuous_Measurement(&sensor, NULL, INA226_CONTINUOUS_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_reg, sensor.configuration_shadow_reg);
}

void test_INA226_Start_Continuous_Measurement_Should_Use_Only_One_I2C_Write_Operation(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    const ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_16, INA226_CT_588_US, INA226_CT_332_US);

    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Init(&sensor, &cfg), "INA226_Init not return INA226_OK.");

    // With non-NULL meas_cfg: 1 write, 0 reads.
    mock_i2c_read_count = 0U;
    mock_i2c_write_count = 0U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Start_Continuous_Measurement(&sensor, &meas_cfg, INA226_CONTINUOUS_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL_UINT64(1U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);

    // With NULL meas_cfg: 1 write, 0 reads.
    mock_i2c_read_count = 0U;
    mock_i2c_write_count = 0U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Start_Continuous_Measurement(&sensor, NULL, INA226_CONTINUOUS_SHUNT_VOLTAGE));
    TEST_ASSERT_EQUAL_UINT64(1U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
}

void test_INA226_Start_Continuous_Measurement_Should_Return_Error_On_Invalid_Params_And_State(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_DEFAULT;
    const ina226_meas_config_t invalid_meas_cfg = { .avg_mode = 8U, .vbus_ct = INA226_CT_140_US, .vsh_ct = INA226_CT_140_US };

    // Uninitialized handle: valid params -> INVALID_STATE; invalid params -> INVALID_PARAM (error precedence).
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Start_Continuous_Measurement(&sensor, &meas_cfg, INA226_CONTINUOUS_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Start_Continuous_Measurement(&sensor, NULL, INA226_CONTINUOUS_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(&sensor, NULL, INA226_SHUT_DOWN));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(&sensor, &invalid_meas_cfg, INA226_CONTINUOUS_BUS_VOLTAGE));

    // NULL sensor pointer.
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(NULL, &meas_cfg, INA226_CONTINUOUS_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(NULL, NULL, INA226_CONTINUOUS_BUS_VOLTAGE));

    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Init(&sensor, &cfg), "INA226_Init not return INA226_OK.");

    // Exhaustive mode validation across [0..255]: only 0x05, 0x06, 0x07 are valid continuous modes.
    for (uint16_t mode = 0U; mode <= UINT8_MAX; mode++) {
        bool is_valid = (mode == INA226_CONTINUOUS_SHUNT_VOLTAGE) ||
                        (mode == INA226_CONTINUOUS_BUS_VOLTAGE) ||
                        (mode == INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE);
        if (!is_valid) {
            TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(&sensor, NULL, (INA226_Mode_t)mode));
            TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(&sensor, &meas_cfg, (INA226_Mode_t)mode));
        }
    }

    // Independent meas_cfg field validation across [8..255].
    for (uint16_t i = (uint16_t)INA226_AVG_1024 + 1U; i <= UINT8_MAX; i++) {
        meas_cfg.avg_mode = (INA226_Avg_Time_t)i;
        meas_cfg.vbus_ct = INA226_CT_140_US;
        meas_cfg.vsh_ct = INA226_CT_140_US;
        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(&sensor, &meas_cfg, INA226_CONTINUOUS_BUS_VOLTAGE));
    }

    for (uint16_t i = (uint16_t)INA226_CT_8244_US + 1U; i <= UINT8_MAX; i++) {
        meas_cfg.avg_mode = INA226_AVG_1;
        meas_cfg.vbus_ct = (INA226_Conv_Time_t)i;
        meas_cfg.vsh_ct = INA226_CT_140_US;
        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(&sensor, &meas_cfg, INA226_CONTINUOUS_BUS_VOLTAGE));

        meas_cfg.avg_mode = INA226_AVG_1;
        meas_cfg.vbus_ct = INA226_CT_140_US;
        meas_cfg.vsh_ct = (INA226_Conv_Time_t)i;
        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(&sensor, &meas_cfg, INA226_CONTINUOUS_BUS_VOLTAGE));
    }
}

void test_INA226_Start_Continuous_Measurement_Should_Not_Call_I2C_And_Keep_State_On_Invalid_Param_Or_State(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    ina226_meas_config_t valid_meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_1024, INA226_CT_140_US, INA226_CT_204_US);

    // 1. Uninitialized handle -> INVALID_STATE, 0 I2C, state unchanged.
    uint16_t expected_shadow = sensor.configuration_shadow_reg;
    uint16_t expected_config_reg = mock_ina226_registers[INA226_CONFIG_REG];

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Start_Continuous_Measurement(&sensor, &valid_meas_cfg, INA226_CONTINUOUS_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    // 2. Initialized handle in non-default state: invalid params -> 0 I2C, state unchanged.
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Init(&sensor, &cfg), "INA226_Init not return INA226_OK.");
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Set_Averaging_Mode(&sensor, INA226_AVG_16), "INA226_Set_Averaging_Mode not return INA226_OK.");
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Power_Down(&sensor), "INA226_Power_Down not return INA226_OK.");

    mock_i2c_read_count = 0U;
    mock_i2c_write_count = 0U;
    expected_shadow = sensor.configuration_shadow_reg;
    expected_config_reg = mock_ina226_registers[INA226_CONFIG_REG];

    ina226_meas_config_t bad_avg = { .avg_mode = 8U, .vbus_ct = INA226_CT_140_US, .vsh_ct = INA226_CT_140_US };
    ina226_meas_config_t bad_vbus = { .avg_mode = INA226_AVG_1, .vbus_ct = 8U, .vsh_ct = INA226_CT_140_US };
    ina226_meas_config_t bad_vsh = { .avg_mode = INA226_AVG_1, .vbus_ct = INA226_CT_140_US, .vsh_ct = 8U };

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(NULL, &valid_meas_cfg, INA226_CONTINUOUS_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(&sensor, NULL, INA226_SHUT_DOWN));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(&sensor, &valid_meas_cfg, INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(&sensor, &bad_avg, INA226_CONTINUOUS_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(&sensor, &bad_vbus, INA226_CONTINUOUS_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Start_Continuous_Measurement(&sensor, &bad_vsh, INA226_CONTINUOUS_BUS_VOLTAGE));

    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);
}

void test_INA226_Start_Continuous_Measurement_Should_Return_I2C_Error_And_Keep_State_On_Write_Fail(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    const ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_1024, INA226_CT_140_US, INA226_CT_204_US);

    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Init(&sensor, &cfg), "INA226_Init not return INA226_OK.");
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Set_Averaging_Mode(&sensor, INA226_AVG_16), "INA226_Set_Averaging_Mode not return INA226_OK.");
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Power_Down(&sensor), "INA226_Power_Down not return INA226_OK.");

    uint16_t expected_shadow = sensor.configuration_shadow_reg;
    uint16_t expected_config_reg = mock_ina226_registers[INA226_CONFIG_REG];

    mock_i2c_read_count = 0U;
    mock_i2c_write_count = 0U;
    mock_i2c_write_fail = true;

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Start_Continuous_Measurement(&sensor, NULL, INA226_CONTINUOUS_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
    TEST_ASSERT_EQUAL_UINT64(1U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Start_Continuous_Measurement(&sensor, &meas_cfg, INA226_CONTINUOUS_SHUNT_VOLTAGE));
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
    TEST_ASSERT_EQUAL_UINT64(2U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    mock_i2c_write_fail = false;
}

// =========================================================================
// Tests for INA226_Trigger_Measurement
// =========================================================================

void test_INA226_Trigger_Measurement_Should_Update_Mode_And_Meas_Config_Correctly(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);

    // First config sets high bits; second clears them to verify proper bit masking.
    const ina226_meas_config_t meas_configs[] = {
        INA226_MEAS_CONFIG_INIT(INA226_AVG_1024, INA226_CT_8244_US, INA226_CT_4156_US),
        INA226_MEAS_CONFIG_INIT(INA226_AVG_1,    INA226_CT_140_US,  INA226_CT_204_US)
    };
    const size_t num_configs = sizeof(meas_configs) / sizeof(meas_configs[0]);

    const INA226_Mode_t initial_modes[] = {
        INA226_SHUT_DOWN,
        INA226_TRIGGERED_SHUNT_VOLTAGE,
        INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE
    };
    const size_t num_initial_modes = sizeof(initial_modes) / sizeof(initial_modes[0]);

    const INA226_Mode_t triggered_modes[] = {
        INA226_TRIGGERED_SHUNT_VOLTAGE,
        INA226_TRIGGERED_BUS_VOLTAGE,
        INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE
    };
    const size_t num_triggered_modes = sizeof(triggered_modes) / sizeof(triggered_modes[0]);

    const uint16_t updated_fields_mask = (uint16_t)(INA226_CONFIG_AVG_MASK |
                                                    INA226_CONFIG_BUS_CT_MASK |
                                                    INA226_CONFIG_SHUNT_CT_MASK |
                                                    INA226_CONFIG_MODE_MASK);

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK."
    );

    for (size_t im = 0U; im < num_initial_modes; im++) {
        sensor.configuration_shadow_reg = (uint16_t)((sensor.configuration_shadow_reg & (uint16_t)~INA226_CONFIG_MODE_MASK) |
                                                     ((uint16_t)initial_modes[im] << INA226_CONFIG_MODE_POS));
        mock_ina226_registers[INA226_CONFIG_REG] = sensor.configuration_shadow_reg;

        for (size_t m = 0U; m < num_triggered_modes; m++) {
            INA226_Mode_t target_mode = triggered_modes[m];

            for (size_t c = 0U; c < num_configs; c++) {
                const ina226_meas_config_t *mc = &meas_configs[c];
                uint16_t expected_reg = (uint16_t)((sensor.configuration_shadow_reg & (uint16_t)~updated_fields_mask) |
                                                   ((uint16_t)mc->avg_mode << INA226_CONFIG_AVG_POS) |
                                                   ((uint16_t)mc->vbus_ct << INA226_CONFIG_BUS_CT_POS) |
                                                   ((uint16_t)mc->vsh_ct << INA226_CONFIG_SHUNT_CT_POS) |
                                                   ((uint16_t)target_mode << INA226_CONFIG_MODE_POS));

                TEST_ASSERT_EQUAL(INA226_OK, INA226_Trigger_Measurement(&sensor, mc, target_mode));
                TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
                TEST_ASSERT_EQUAL_HEX16(expected_reg, sensor.configuration_shadow_reg);
            }
        }
    }
}

void test_INA226_Trigger_Measurement_Should_Preserve_Meas_Settings_When_Meas_Cfg_Is_Null(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    const ina226_meas_config_t non_default_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_64, INA226_CT_588_US, INA226_CT_2116_US);

    const INA226_Mode_t triggered_modes[] = {
        INA226_TRIGGERED_SHUNT_VOLTAGE,
        INA226_TRIGGERED_BUS_VOLTAGE,
        INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE
    };
    const size_t num_modes = sizeof(triggered_modes) / sizeof(triggered_modes[0]);

    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Init(&sensor, &cfg), "INA226_Init not return INA226_OK.");
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Configure_Measurement(&sensor, &non_default_cfg), "INA226_Configure_Measurement not return INA226_OK.");

    uint16_t preserved_upper_bits = (uint16_t)(sensor.configuration_shadow_reg & (uint16_t)~INA226_CONFIG_MODE_MASK);

    // Transition from continuous mode and re-trigger across all triggered modes with meas_cfg == NULL.
    for (size_t i = 0U; i < num_modes; i++) {
        uint16_t expected_reg = (uint16_t)(preserved_upper_bits | ((uint16_t)triggered_modes[i] << INA226_CONFIG_MODE_POS));

        TEST_ASSERT_EQUAL(INA226_OK, INA226_Trigger_Measurement(&sensor, NULL, triggered_modes[i]));
        TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
        TEST_ASSERT_EQUAL_HEX16(expected_reg, sensor.configuration_shadow_reg);
    }

    // Triggering from power-down with meas_cfg == NULL must also preserve measurement settings.
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Power_Down(&sensor), "INA226_Power_Down not return INA226_OK.");
    uint16_t expected_reg = (uint16_t)(preserved_upper_bits | ((uint16_t)INA226_TRIGGERED_BUS_VOLTAGE << INA226_CONFIG_MODE_POS));
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Trigger_Measurement(&sensor, NULL, INA226_TRIGGERED_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL_HEX16(expected_reg, mock_ina226_registers[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(expected_reg, sensor.configuration_shadow_reg);
}

void test_INA226_Trigger_Measurement_Should_Use_Only_One_I2C_Write_Operation(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    const ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_16, INA226_CT_588_US, INA226_CT_332_US);

    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Init(&sensor, &cfg), "INA226_Init not return INA226_OK.");

    // With non-NULL meas_cfg: 1 write, 0 reads.
    mock_i2c_read_count = 0U;
    mock_i2c_write_count = 0U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Trigger_Measurement(&sensor, &meas_cfg, INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE));
    TEST_ASSERT_EQUAL_UINT64(1U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);

    // With NULL meas_cfg: 1 write, 0 reads.
    mock_i2c_read_count = 0U;
    mock_i2c_write_count = 0U;
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Trigger_Measurement(&sensor, NULL, INA226_TRIGGERED_SHUNT_VOLTAGE));
    TEST_ASSERT_EQUAL_UINT64(1U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
}

void test_INA226_Trigger_Measurement_Should_Return_Error_On_Invalid_Params_And_State(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_DEFAULT;
    const ina226_meas_config_t invalid_meas_cfg = { .avg_mode = 8U, .vbus_ct = INA226_CT_140_US, .vsh_ct = INA226_CT_140_US };

    // Uninitialized handle: valid params -> INVALID_STATE; invalid params -> INVALID_PARAM (error precedence).
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Trigger_Measurement(&sensor, &meas_cfg, INA226_TRIGGERED_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Trigger_Measurement(&sensor, NULL, INA226_TRIGGERED_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(&sensor, NULL, INA226_SHUT_DOWN));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(&sensor, &invalid_meas_cfg, INA226_TRIGGERED_BUS_VOLTAGE));

    // NULL sensor pointer.
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(NULL, &meas_cfg, INA226_TRIGGERED_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(NULL, NULL, INA226_TRIGGERED_BUS_VOLTAGE));

    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Init(&sensor, &cfg), "INA226_Init not return INA226_OK.");

    // Exhaustive mode validation across [0..255]: only 0x01, 0x02, 0x03 are valid triggered modes.
    for (uint16_t mode = 0U; mode <= UINT8_MAX; mode++) {
        bool is_valid = (mode == INA226_TRIGGERED_SHUNT_VOLTAGE) ||
                        (mode == INA226_TRIGGERED_BUS_VOLTAGE) ||
                        (mode == INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE);
        if (!is_valid) {
            TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(&sensor, NULL, (INA226_Mode_t)mode));
            TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(&sensor, &meas_cfg, (INA226_Mode_t)mode));
        }
    }

    // Independent meas_cfg field validation across [8..255].
    for (uint16_t i = (uint16_t)INA226_AVG_1024 + 1U; i <= UINT8_MAX; i++) {
        meas_cfg.avg_mode = (INA226_Avg_Time_t)i;
        meas_cfg.vbus_ct = INA226_CT_140_US;
        meas_cfg.vsh_ct = INA226_CT_140_US;
        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(&sensor, &meas_cfg, INA226_TRIGGERED_BUS_VOLTAGE));
    }

    for (uint16_t i = (uint16_t)INA226_CT_8244_US + 1U; i <= UINT8_MAX; i++) {
        meas_cfg.avg_mode = INA226_AVG_1;
        meas_cfg.vbus_ct = (INA226_Conv_Time_t)i;
        meas_cfg.vsh_ct = INA226_CT_140_US;
        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(&sensor, &meas_cfg, INA226_TRIGGERED_BUS_VOLTAGE));

        meas_cfg.avg_mode = INA226_AVG_1;
        meas_cfg.vbus_ct = INA226_CT_140_US;
        meas_cfg.vsh_ct = (INA226_Conv_Time_t)i;
        TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(&sensor, &meas_cfg, INA226_TRIGGERED_BUS_VOLTAGE));
    }
}

void test_INA226_Trigger_Measurement_Should_Not_Call_I2C_And_Keep_State_On_Invalid_Param_Or_State(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    ina226_meas_config_t valid_meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_1024, INA226_CT_140_US, INA226_CT_204_US);

    // 1. Uninitialized handle -> INVALID_STATE, 0 I2C, state unchanged.
    uint16_t expected_shadow = sensor.configuration_shadow_reg;
    uint16_t expected_config_reg = mock_ina226_registers[INA226_CONFIG_REG];

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Trigger_Measurement(&sensor, &valid_meas_cfg, INA226_TRIGGERED_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    // 2. Initialized handle in non-default state: invalid params -> 0 I2C, state unchanged.
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Init(&sensor, &cfg), "INA226_Init not return INA226_OK.");
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Set_Averaging_Mode(&sensor, INA226_AVG_16), "INA226_Set_Averaging_Mode not return INA226_OK.");

    mock_i2c_read_count = 0U;
    mock_i2c_write_count = 0U;
    expected_shadow = sensor.configuration_shadow_reg;
    expected_config_reg = mock_ina226_registers[INA226_CONFIG_REG];

    ina226_meas_config_t bad_avg = { .avg_mode = 8U, .vbus_ct = INA226_CT_140_US, .vsh_ct = INA226_CT_140_US };
    ina226_meas_config_t bad_vbus = { .avg_mode = INA226_AVG_1, .vbus_ct = 8U, .vsh_ct = INA226_CT_140_US };
    ina226_meas_config_t bad_vsh = { .avg_mode = INA226_AVG_1, .vbus_ct = INA226_CT_140_US, .vsh_ct = 8U };

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(NULL, &valid_meas_cfg, INA226_TRIGGERED_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(&sensor, NULL, INA226_SHUT_DOWN));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(&sensor, &valid_meas_cfg, INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(&sensor, &bad_avg, INA226_TRIGGERED_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(&sensor, &bad_vbus, INA226_TRIGGERED_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Trigger_Measurement(&sensor, &bad_vsh, INA226_TRIGGERED_BUS_VOLTAGE));

    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);
}

void test_INA226_Trigger_Measurement_Should_Return_I2C_Error_And_Keep_State_On_Write_Fail(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40U, 10000U);
    const ina226_meas_config_t meas_cfg = INA226_MEAS_CONFIG_INIT(INA226_AVG_1024, INA226_CT_140_US, INA226_CT_204_US);

    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Init(&sensor, &cfg), "INA226_Init not return INA226_OK.");
    TEST_ASSERT_EQUAL_MESSAGE(INA226_OK, INA226_Set_Averaging_Mode(&sensor, INA226_AVG_16), "INA226_Set_Averaging_Mode not return INA226_OK.");

    uint16_t expected_shadow = sensor.configuration_shadow_reg;
    uint16_t expected_config_reg = mock_ina226_registers[INA226_CONFIG_REG];

    mock_i2c_read_count = 0U;
    mock_i2c_write_count = 0U;
    mock_i2c_write_fail = true;

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Trigger_Measurement(&sensor, NULL, INA226_TRIGGERED_BUS_VOLTAGE));
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
    TEST_ASSERT_EQUAL_UINT64(1U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Trigger_Measurement(&sensor, &meas_cfg, INA226_TRIGGERED_SHUNT_VOLTAGE));
    TEST_ASSERT_EQUAL_UINT64(0U, mock_i2c_read_count);
    TEST_ASSERT_EQUAL_UINT64(2U, mock_i2c_write_count);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_HEX16(expected_config_reg, mock_ina226_registers[INA226_CONFIG_REG]);

    mock_i2c_write_fail = false;
}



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

    // INA226_Start_Continuous_Measurement
    RUN_TEST(test_INA226_Start_Continuous_Measurement_Should_Update_Mode_And_Meas_Config_Correctly);
    RUN_TEST(test_INA226_Start_Continuous_Measurement_Should_Preserve_Meas_Settings_When_Meas_Cfg_Is_Null);
    RUN_TEST(test_INA226_Start_Continuous_Measurement_Should_Use_Only_One_I2C_Write_Operation);
    RUN_TEST(test_INA226_Start_Continuous_Measurement_Should_Return_Error_On_Invalid_Params_And_State);
    RUN_TEST(test_INA226_Start_Continuous_Measurement_Should_Not_Call_I2C_And_Keep_State_On_Invalid_Param_Or_State);
    RUN_TEST(test_INA226_Start_Continuous_Measurement_Should_Return_I2C_Error_And_Keep_State_On_Write_Fail);

    // INA226_Trigger_Measurement
    RUN_TEST(test_INA226_Trigger_Measurement_Should_Update_Mode_And_Meas_Config_Correctly);
    RUN_TEST(test_INA226_Trigger_Measurement_Should_Preserve_Meas_Settings_When_Meas_Cfg_Is_Null);
    RUN_TEST(test_INA226_Trigger_Measurement_Should_Use_Only_One_I2C_Write_Operation);
    RUN_TEST(test_INA226_Trigger_Measurement_Should_Return_Error_On_Invalid_Params_And_State);
    RUN_TEST(test_INA226_Trigger_Measurement_Should_Not_Call_I2C_And_Keep_State_On_Invalid_Param_Or_State);
    RUN_TEST(test_INA226_Trigger_Measurement_Should_Return_I2C_Error_And_Keep_State_On_Write_Fail);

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
