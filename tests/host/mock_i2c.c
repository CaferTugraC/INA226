#include "mock_i2c.h"
#include "test_ina226.h"
#include <stddef.h>
#include <stdint.h>

// Host-side mock register storage and I2C state for Unity tests.
uint16_t mock_ina226_registers[256];
bool mock_i2c_write_fail = false;
bool mock_i2c_read_fail = false;
uint8_t mock_last_dev_addr = 0U;

uint64_t mock_i2c_write_count = 0U;
uint64_t mock_i2c_read_count = 0U;

// Actual mock I2C write handler invoked via ina226_config_t function pointer.
uint8_t Mock_I2C_Write_Callback(void *platform_i2c_handle, uint8_t dev_addr, uint8_t reg_addr, const uint8_t *data, uint16_t len) {
    (void)platform_i2c_handle;
    mock_last_dev_addr = dev_addr;
    mock_i2c_write_count++;

    if (mock_i2c_write_fail || data == NULL || len != 2U) {
        return INA226_ERR_I2C;
    }

    mock_ina226_registers[reg_addr] = (uint16_t)(((uint16_t)data[0] << 8U) | (uint16_t)data[1]);
    
    return INA226_OK;
}

// Actual mock I2C read handler invoked via ina226_config_t function pointer.
uint8_t Mock_I2C_Read_Callback(void *platform_i2c_handle, uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len) {
    (void)platform_i2c_handle;
    mock_last_dev_addr = dev_addr;
    mock_i2c_read_count++;

    if (mock_i2c_read_fail || data == NULL || len != 2U) {
        return INA226_ERR_I2C;
    }

    uint16_t val = mock_ina226_registers[reg_addr];

    data[0] = (uint8_t)(val >> 8U);
    data[1] = (uint8_t)(val & 0xFFU);

    // Hardware behavior (SBOS547A Sec. 7.6.7): Reading Mask/Enable clears AFF and CVRF.
    if (reg_addr == INA226_MASK_EN_REG) {
        mock_ina226_registers[reg_addr] &= (uint16_t)~(INA226_MASK_EN_AFF_BIT | INA226_MASK_EN_CVRF_BIT);
    }
    
    return INA226_OK;
}

ina226_config_t Make_Mock_Config(uint8_t addr, uint32_t r_shunt_uOhm) {
    ina226_config_t cfg = {
        .i2c_addr = addr,
        .r_shunt_uOhm = r_shunt_uOhm,
        .platform_i2c_handle = NULL,
        .i2c_read = Mock_I2C_Read_Callback,
        .i2c_write = Mock_I2C_Write_Callback
    };
    return cfg;
}

// Now INA226_Init handle this task
ina226_handle_t Make_Mock_Handle(const ina226_config_t *cfg) {
    ina226_handle_t sensor = {
        .cfg = cfg,
        .current_lsb_q16_16_uA = 0U,
        .configuration_shadow_reg = 0U
    };
    return sensor;
}

// Directly seed a mock register value when a test needs a specific device state.
void Mock_I2C_Set_Register(uint8_t reg_addr, uint16_t value) {
    mock_ina226_registers[reg_addr] = value;
}

// Restore the mock device to its default power-on state before each test.
void Mock_I2C_Reset(void) {
    mock_i2c_write_fail = false;
    mock_i2c_read_fail = false;
    mock_last_dev_addr = 0U;
    mock_i2c_read_count = 0U;
    mock_i2c_write_count = 0U;

    for (uint32_t i = 8U; i < 254U; i++) {
        mock_ina226_registers[i] = 0U;
    }

    // Set datasheet power-on reset (POR) default register values (SBOS547A Table 4).
    mock_ina226_registers[INA226_CONFIG_REG] = 0x4127U;
    mock_ina226_registers[INA226_SH_VOLTAGE_REG] = 0U;
    mock_ina226_registers[INA226_BUS_VOLTAGE_REG] = 0U;
    mock_ina226_registers[INA226_POWER_REG] = 0U;
    mock_ina226_registers[INA226_CURRENT_REG] = 0U;
    mock_ina226_registers[INA226_CALIBRATION_REG] = 0U;
    mock_ina226_registers[INA226_MASK_EN_REG] = 0U;
    mock_ina226_registers[INA226_ALERT_LIM_REG] = 0U;
    mock_ina226_registers[INA226_MANUFACTURER_ID_REG] = 0x5449U;
    mock_ina226_registers[INA226_DIE_ID_REG] = 0x2260U;
}
