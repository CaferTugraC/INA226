#include "ina226_regs.h"
#include "mock_i2c.h"
#include "test_ina226.h"
#include "unity.h"
#include "ina226.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

void setUp(void) {
    Mock_I2C_Reset();
}

void tearDown(void) {}

// =========================================================================
// Tests for INA226_Init <-- This will maybe move another test suit 
// =========================================================================

void test_INA226_Init_Should_Return_Invalid_Param_On_Null_Pointer(void) {
    ina226_handle_t sensor = {0};
    ina226_config_t cfg = Make_Mock_Config(0x40, 100000U);

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Init(NULL, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Init(NULL, &cfg));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Init(&sensor, NULL));
    TEST_ASSERT_NULL(sensor.cfg);
    TEST_ASSERT_EQUAL_HEX16(0U, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_UINT32(0U, sensor.current_lsb_q16_16_uA);
}

void test_INA226_Init_Should_Write_Correct_Initial_State_To_Handle(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40, 10000U);
    ina226_handle_t sensor;

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK, 
        INA226_Init(&sensor, &cfg), 
        "INA226_Init not return INA226_OK.");

    TEST_ASSERT_EQUAL_HEX16(INA226_CONFIG_DEFAULT_VAL, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_HEX32(0U, sensor.current_lsb_q16_16_uA);
    TEST_ASSERT_EQUAL(&cfg, sensor.cfg);
}

void test_INA226_Init_Should_Return_Invalid_Param_On_Invalid_Cfg_Struct(void) {
/*
    Invalid ina226_config_t when i2c_read or i2c_write is NULL or r_shunt_uOhm is 0 (r_shunt_uOhm must bigger then 0).
    platform_i2c_handle or i2c_addr is free to assigment but when those is invalid in I2C layer will occur error.

    ina226_config_t cfg = { 
        .i2c_addr = 0x40,
        .i2c_read = NULL,
        .i2c_write = NULL,
        .platform_i2c_handle = NULL,
        .r_shunt_uOhm = 0U
    };
    
*/
    ina226_handle_t sensor = {0};

    ina226_config_t cfg_rshunt_is_zero = { 
        .i2c_addr = 0x40, 
        .i2c_write = Mock_I2C_Write_Callback, 
        .i2c_read = Mock_I2C_Read_Callback,
        .platform_i2c_handle = NULL,
        .r_shunt_uOhm = 0U                  // Invalid Value
        };
    ina226_config_t cfg_read_null = { 
        .i2c_addr = 0x40, 
        .i2c_write = Mock_I2C_Write_Callback, 
        .i2c_read = NULL,                   // Invalid Value
        .platform_i2c_handle = NULL,
        .r_shunt_uOhm = 100000U
        };
    ina226_config_t cfg_write_null = { 
        .i2c_addr = 0x40, 
        .i2c_write = NULL,                  // Invalid Value
        .i2c_read = Mock_I2C_Read_Callback,
        .platform_i2c_handle = NULL,
        .r_shunt_uOhm = 100000U
        };

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Init(&sensor, &cfg_rshunt_is_zero));
    TEST_ASSERT_NULL(sensor.cfg);
    TEST_ASSERT_EQUAL_HEX16(0U, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_UINT32(0U, sensor.current_lsb_q16_16_uA);

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Init(&sensor, &cfg_read_null));
    TEST_ASSERT_NULL(sensor.cfg);
    TEST_ASSERT_EQUAL_HEX16(0U, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_UINT32(0U, sensor.current_lsb_q16_16_uA);

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Init(&sensor, &cfg_write_null));
    TEST_ASSERT_NULL(sensor.cfg);
    TEST_ASSERT_EQUAL_HEX16(0U, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_UINT32(0U, sensor.current_lsb_q16_16_uA);

    // On an already initialized handle, invalid cfg must leave existing state unchanged.
    ina226_config_t valid_cfg = Make_Mock_Config(0x40U, 100000U);
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Init(&sensor, &valid_cfg));
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 100U));
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Averaging_Mode(&sensor, INA226_AVG_16));

    uint16_t expected_shadow = sensor.configuration_shadow_reg;
    uint32_t expected_lsb = sensor.current_lsb_q16_16_uA;

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Init(&sensor, &cfg_rshunt_is_zero));
    TEST_ASSERT_EQUAL_PTR(&valid_cfg, sensor.cfg);
    TEST_ASSERT_EQUAL_HEX16(expected_shadow, sensor.configuration_shadow_reg);
    TEST_ASSERT_EQUAL_UINT32(expected_lsb, sensor.current_lsb_q16_16_uA);
}

// =========================================================================
// Tests for INA226_Read_Manufacturer_ID
// =========================================================================

void test_INA226_Read_Manufacturer_ID_Should_Return_Invalid_Param_On_Null_Pointer_And_Invalid_State_On_Non_Init_Handle(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor;
    ina226_handle_t sensor_non_init = {0};
    uint16_t manufacturer_id = 0U;

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK, 
        INA226_Init(&sensor, &cfg), 
        "INA226_Init not return INA226_OK.");

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Manufacturer_ID(NULL, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Manufacturer_ID(&sensor, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Manufacturer_ID(NULL, &manufacturer_id));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Read_Manufacturer_ID(&sensor_non_init, &manufacturer_id));
}

void test_INA226_Read_Manufacturer_ID_Should_Return_Correct_Reg_Val(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    uint16_t manufacturer_id = 0U;

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK, 
        INA226_Init(&sensor, &cfg), 
        "INA226_Init not return INA226_OK.");

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Read_Manufacturer_ID(&sensor, &manufacturer_id),
        "INA226_Read_Manufacturer_ID not return INA226_OK."
    );

    TEST_ASSERT_EQUAL_HEX16(0x5449U, manufacturer_id);
    TEST_ASSERT_EQUAL(mock_ina226_registers[INA226_MANUFACTURER_ID_REG], manufacturer_id);
}

// =========================================================================
// Tests for INA226_Read_Die_ID
// =========================================================================

void test_INA226_Read_Die_ID_Should_Return_Invalid_Param_On_Null_Pointer_And_Invalid_State_On_Non_Init_Handle(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    ina226_handle_t sensor_non_init = {0};
    uint16_t die_id = 0U;

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK, 
        INA226_Init(&sensor, &cfg), 
        "INA226_Init not return INA226_OK.");

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Die_ID(NULL, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Die_ID(&sensor, NULL));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Die_ID(NULL, &die_id));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_STATE, INA226_Read_Die_ID(&sensor_non_init, &die_id));
}

void test_INA226_Read_Die_ID_Should_Return_Correct_Reg_Val(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};
    uint16_t die_id = 0U;

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK, 
        INA226_Init(&sensor, &cfg), 
        "INA226_Init not return INA226_OK.");

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Read_Die_ID(&sensor, &die_id),
        "INA226_Read_Die_ID not return INA226_OK."
    );

    TEST_ASSERT_EQUAL_HEX16(0x2260U, die_id);
    TEST_ASSERT_EQUAL(mock_ina226_registers[INA226_DIE_ID_REG], die_id);
}

// =========================================================================
// Cross-cutting I2C Callback, Error Propagation & Addressing Tests
// =========================================================================

/* Artık bu ayarlamalar Init tarafından kontrol ediliyor ve sözleşme gereki kullanıcının bu andan sorna manuel müdahale
 etmemesi gerekiyor bu sözleşmeye göre Null_I2C callbacklerini INA226_Init başta yakalamalı, diğer tüm fonskiyonlar
 Sensör init edilmiş ise (init durumuna sadece INA226_Init alabilir) sensör handle içeriğini tamamen geçerli kabul eder.

void test_INA226_Functions_Should_Return_Invalid_Param_On_Null_I2C_Callbacks(void) {
    ina226_config_t cfg_null_read = {
        .i2c_addr = 0x40U,
        .r_shunt_uOhm = 100000U,
        .platform_i2c_handle = NULL,
        .i2c_read = NULL,
        .i2c_write = Mock_I2C_Write_Callback
    };
    ina226_config_t cfg_null_write = {
        .i2c_addr = 0x40U,
        .r_shunt_uOhm = 100000U,
        .platform_i2c_handle = NULL,
        .i2c_read = Mock_I2C_Read_Callback,
        .i2c_write = NULL
    };

    int32_t s32_out = 0;
    uint32_t u32_out = 0U;
    uint16_t u16_out = 0U;
    INA226_Alert_Func_t alert_func_out = 0U;
    INA226_Alert_Status_t alert_status_out = INA226_ALERT_STATUS_NONE;

    // 1. Missing i2c_read callback: all read and RMW functions must return INA226_ERR_INVALID_PARAM.
    ina226_handle_t sensor_no_read = Make_Mock_Handle(&cfg_null_read);
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Current(&sensor_no_read, &s32_out));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Power(&sensor_no_read, &u32_out));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Shunt_Voltage(&sensor_no_read, &s32_out));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Bus_Voltage(&sensor_no_read, &u32_out));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Manufacturer_ID(&sensor_no_read, &u16_out));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Read_Die_ID(&sensor_no_read, &u16_out));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Get_Alert_Pin_Function(&sensor_no_read, &alert_func_out));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Get_Alert_Status(&sensor_no_read, &alert_status_out));

    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Alert_Pin_Function(&sensor_no_read, INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Alert_Latch(&sensor_no_read, INA226_ALERT_LATCH_ENABLE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Alert_Limit(&sensor_no_read, 1000));

    // 2. Missing i2c_write callback: all write and RMW functions must return INA226_ERR_INVALID_PARAM
    //    without initiating any I2C read transaction.
    mock_ina226_registers[INA226_MASK_EN_REG] = (uint16_t)((uint16_t)INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT << INA226_MASK_ENABLE_ALERT_FUNC_POS);
    mock_last_dev_addr = 0U;

    ina226_handle_t sensor_no_write = Make_Mock_Handle(&cfg_null_write);
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Reset(&sensor_no_write));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Calibrate(&sensor_no_write, 100U));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Averaging_Mode(&sensor_no_write, INA226_AVG_4));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Bus_Voltage_Conversion_Time(&sensor_no_write, INA226_CT_588_US));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Shunt_Voltage_Conversion_Time(&sensor_no_write, INA226_CT_588_US));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Alert_Pin_Function(&sensor_no_write, INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Alert_Latch(&sensor_no_write, INA226_ALERT_LATCH_ENABLE));
    TEST_ASSERT_EQUAL(INA226_ERR_INVALID_PARAM, INA226_Set_Alert_Limit(&sensor_no_write, 1000));
    TEST_ASSERT_EQUAL_HEX8(0U, mock_last_dev_addr);
}
*/

void test_INA226_Read_Functions_Should_Return_I2C_Error_And_Preserve_Output_On_Read_Fail(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK, 
        INA226_Init(&sensor, &cfg), 
        "INA226_Init not return INA226_OK.");
    
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor, 100U));

    int32_t current_out = -123456;
    uint32_t power_out = 654321U;
    int32_t shunt_out = -78901;
    uint32_t bus_out = 98765U;
    uint16_t mfg_out = 0xBEEFU;
    uint16_t die_out = 0xCAFEU;
    INA226_Alert_Func_t alert_func_out = INA226_ALERT_FUNC_POWER_OVER_LIMIT;
    INA226_Alert_Status_t alert_status_out = INA226_ALERT_STATUS_BOTH;

    mock_i2c_read_fail = true;

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Read_Current(&sensor, &current_out));
    TEST_ASSERT_EQUAL_INT32(-123456, current_out);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Read_Power(&sensor, &power_out));
    TEST_ASSERT_EQUAL_UINT32(654321U, power_out);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Read_Shunt_Voltage(&sensor, &shunt_out));
    TEST_ASSERT_EQUAL_INT32(-78901, shunt_out);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Read_Bus_Voltage(&sensor, &bus_out));
    TEST_ASSERT_EQUAL_UINT32(98765U, bus_out);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Read_Manufacturer_ID(&sensor, &mfg_out));
    TEST_ASSERT_EQUAL_HEX16(0xBEEFU, mfg_out);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Read_Die_ID(&sensor, &die_out));
    TEST_ASSERT_EQUAL_HEX16(0xCAFEU, die_out);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Get_Alert_Pin_Function(&sensor, &alert_func_out));
    TEST_ASSERT_EQUAL_HEX16(INA226_ALERT_FUNC_POWER_OVER_LIMIT, alert_func_out);

    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Get_Alert_Status(&sensor, &alert_status_out));
    TEST_ASSERT_EQUAL(INA226_ALERT_STATUS_BOTH, alert_status_out);

    mock_i2c_read_fail = false;
}

void test_INA226_Mask_RMW_Functions_Should_Return_I2C_Error_On_Read_Or_Write_Fail(void) {
    ina226_config_t cfg = Make_Mock_Config(0x40U, 100000U);
    ina226_handle_t sensor = {0};

    uint16_t initial_mask_en = 0x2000U;
    mock_ina226_registers[INA226_MASK_EN_REG] = initial_mask_en;

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK,
        INA226_Init(&sensor, &cfg),
        "INA226_Init not return INA226_OK"
    );

    // 1. I2C Read failure during the Read phase of RMW.
    mock_i2c_read_fail = true;
    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Set_Alert_Pin_Function(&sensor, INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT));
    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Set_Alert_Latch(&sensor, INA226_ALERT_LATCH_ENABLE));
    mock_i2c_read_fail = false;

    TEST_ASSERT_EQUAL_HEX16(initial_mask_en, mock_ina226_registers[INA226_MASK_EN_REG]);

    // 2. I2C Write failure during the Write phase of RMW (after Read succeeds).
    mock_i2c_write_fail = true;
    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Set_Alert_Pin_Function(&sensor, INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT));
    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Set_Alert_Latch(&sensor, INA226_ALERT_LATCH_ENABLE));
    mock_i2c_write_fail = false;

    TEST_ASSERT_EQUAL_HEX16(initial_mask_en, mock_ina226_registers[INA226_MASK_EN_REG]);
}

void test_INA226_Functions_Should_Forward_Configured_I2C_Address(void) {
    ina226_config_t cfg_a = Make_Mock_Config(0x41U, 100000U);
    ina226_config_t cfg_b = Make_Mock_Config(0x4FU, 100000U);
    ina226_handle_t sensor_a = {0};
    ina226_handle_t sensor_b = {0};
    uint16_t id_val = 0U;

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK, 
        INA226_Init(&sensor_a, &cfg_a), 
        "INA226_Init not return INA226_OK.");
    
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK, 
        INA226_Init(&sensor_b, &cfg_b), 
        "INA226_Init not return INA226_OK.");

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Manufacturer_ID(&sensor_a, &id_val));
    TEST_ASSERT_EQUAL_HEX8(0x41U, mock_last_dev_addr);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Die_ID(&sensor_b, &id_val));
    TEST_ASSERT_EQUAL_HEX8(0x4FU, mock_last_dev_addr);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Averaging_Mode(&sensor_a, INA226_AVG_4));
    TEST_ASSERT_EQUAL_HEX8(0x41U, mock_last_dev_addr);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Reset(&sensor_b));
    TEST_ASSERT_EQUAL_HEX8(0x4FU, mock_last_dev_addr);
}

// =========================================================================
// Multi-I2C Bus & platform_i2c_handle Isolation Tests
// =========================================================================

typedef struct {
    uint16_t regs[256];
    uint32_t read_count;
    uint32_t write_count;
    uint8_t  last_dev_addr;
    bool     read_fail;
    bool     write_fail;
} mock_i2c_bus_t;

static uint32_t mock_alt_bus_read_calls = 0U;
static uint32_t mock_alt_bus_write_calls = 0U;
static void *mock_alt_bus_last_handle = NULL;

static void Mock_Bus_Init(mock_i2c_bus_t *bus) {
    for (uint32_t i = 0U; i < 256U; i++) {
        bus->regs[i] = 0U;
    }
    bus->regs[INA226_CONFIG_REG] = 0x4127U;
    bus->regs[INA226_MANUFACTURER_ID_REG] = 0x5449U;
    bus->regs[INA226_DIE_ID_REG] = 0x2260U;
    bus->read_count = 0U;
    bus->write_count = 0U;
    bus->last_dev_addr = 0U;
    bus->read_fail = false;
    bus->write_fail = false;
}

static uint8_t Mock_MultiBus_Write_Callback(void *platform_i2c_handle, uint8_t dev_addr, uint8_t reg_addr, const uint8_t *data, uint16_t len) {
    if (platform_i2c_handle == NULL || data == NULL || len != 2U) {
        return INA226_ERR_I2C;
    }

    mock_i2c_bus_t *bus = (mock_i2c_bus_t *)platform_i2c_handle;
    bus->last_dev_addr = dev_addr;

    if (bus->write_fail) {
        return INA226_ERR_I2C;
    }

    bus->write_count++;
    bus->regs[reg_addr] = (uint16_t)(((uint16_t)data[0] << 8U) | (uint16_t)data[1]);
    return INA226_OK;
}

static uint8_t Mock_MultiBus_Read_Callback(void *platform_i2c_handle, uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len) {
    if (platform_i2c_handle == NULL || data == NULL || len != 2U) {
        return INA226_ERR_I2C;
    }

    mock_i2c_bus_t *bus = (mock_i2c_bus_t *)platform_i2c_handle;
    bus->last_dev_addr = dev_addr;

    if (bus->read_fail) {
        return INA226_ERR_I2C;
    }

    bus->read_count++;
    uint16_t val = bus->regs[reg_addr];
    data[0] = (uint8_t)(val >> 8U);
    data[1] = (uint8_t)(val & 0xFFU);

    if (reg_addr == INA226_MASK_EN_REG) {
        bus->regs[reg_addr] &= (uint16_t)~(INA226_MASK_EN_AFF_BIT | INA226_MASK_EN_CVRF_BIT);
    }

    return INA226_OK;
}

static uint8_t Mock_AltBus_Write_Callback(void *platform_i2c_handle, uint8_t dev_addr, uint8_t reg_addr, const uint8_t *data, uint16_t len) {
    mock_alt_bus_write_calls++;
    mock_alt_bus_last_handle = platform_i2c_handle;
    return Mock_MultiBus_Write_Callback(platform_i2c_handle, dev_addr, reg_addr, data, len);
}

static uint8_t Mock_AltBus_Read_Callback(void *platform_i2c_handle, uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len) {
    mock_alt_bus_read_calls++;
    mock_alt_bus_last_handle = platform_i2c_handle;
    return Mock_MultiBus_Read_Callback(platform_i2c_handle, dev_addr, reg_addr, data, len);
}

void test_INA226_MultiBus_Should_Isolate_Sensors_Sharing_Same_I2C_Address(void) {
    mock_i2c_bus_t bus_a;
    mock_i2c_bus_t bus_b;
    Mock_Bus_Init(&bus_a);
    Mock_Bus_Init(&bus_b);

    // Both sensors use identical 7-bit address 0x40 on separate I2C buses with different shunts.
    const ina226_config_t cfg_a = {
        .i2c_addr = 0x40U,
        .r_shunt_uOhm = 100000U, // 100 mOhm
        .platform_i2c_handle = &bus_a,
        .i2c_read = Mock_MultiBus_Read_Callback,
        .i2c_write = Mock_MultiBus_Write_Callback
    };
    const ina226_config_t cfg_b = {
        .i2c_addr = 0x40U,
        .r_shunt_uOhm = 2000U,   // 2 mOhm
        .platform_i2c_handle = &bus_b,
        .i2c_read = Mock_MultiBus_Read_Callback,
        .i2c_write = Mock_MultiBus_Write_Callback
    };

    ina226_handle_t sensor_a = {0};
    ina226_handle_t sensor_b = {0};

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK, 
        INA226_Init(&sensor_a, &cfg_a), 
        "INA226_Init not return INA226_OK.");
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK, 
        INA226_Init(&sensor_b, &cfg_b), 
        "INA226_Init not return INA226_OK.");

    // MB-1: Write isolation during calibration.
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor_a, 100U));
    TEST_ASSERT_EQUAL_HEX16(512U, bus_a.regs[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_HEX16(0U, bus_b.regs[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_UINT32(1U, bus_a.write_count);
    TEST_ASSERT_EQUAL_UINT32(0U, bus_b.write_count);
    TEST_ASSERT_EQUAL_HEX8(0x40U, bus_a.last_dev_addr);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Calibrate(&sensor_b, 1000U));
    TEST_ASSERT_EQUAL_HEX16(512U, bus_a.regs[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_HEX16(2560U, bus_b.regs[INA226_CALIBRATION_REG]);
    TEST_ASSERT_EQUAL_UINT32(1U, bus_b.write_count);
    TEST_ASSERT_EQUAL_HEX8(0x40U, bus_b.last_dev_addr);
    TEST_ASSERT_EQUAL_UINT32(Q16_16_FROM_INT(100U), sensor_a.current_lsb_q16_16_uA);
    TEST_ASSERT_EQUAL_UINT32(Q16_16_FROM_INT(1000U), sensor_b.current_lsb_q16_16_uA);

    // MB-2: RMW isolation on Configuration Register.
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Set_Averaging_Mode(&sensor_a, INA226_AVG_64));
    uint16_t expected_cfg_a = (uint16_t)((0x4127U & (uint16_t)~INA226_CONFIG_AVG_MASK) |
                                         ((uint16_t)INA226_AVG_64 << INA226_CONFIG_AVG_POS));
    TEST_ASSERT_EQUAL_HEX16(expected_cfg_a, bus_a.regs[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_HEX16(0x4127U, bus_b.regs[INA226_CONFIG_REG]);
    TEST_ASSERT_EQUAL_UINT32(2U, bus_a.write_count);
    TEST_ASSERT_EQUAL_UINT32(1U, bus_b.write_count);

    // MB-3: Read isolation on Current Register.
    bus_a.regs[INA226_CURRENT_REG] = 100U; // 100 * 100 uA = 10,000 uA
    bus_b.regs[INA226_CURRENT_REG] = 200U; // 200 * 1000 uA = 200,000 uA
    int32_t cur_a = 0;
    int32_t cur_b = 0;

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Current(&sensor_a, &cur_a));
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Current(&sensor_b, &cur_b));
    TEST_ASSERT_EQUAL_INT32(10000, cur_a);
    TEST_ASSERT_EQUAL_INT32(200000, cur_b);
    TEST_ASSERT_EQUAL_UINT32(1U, bus_a.read_count);
    TEST_ASSERT_EQUAL_UINT32(1U, bus_b.read_count);

    // MB-4: Bus-local I2C error isolation (read and write).
    bus_a.read_fail = true;
    cur_a = -999;
    cur_b = -999;
    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Read_Current(&sensor_a, &cur_a));
    TEST_ASSERT_EQUAL_INT32(-999, cur_a);
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Current(&sensor_b, &cur_b));
    TEST_ASSERT_EQUAL_INT32(200000, cur_b);
    bus_a.read_fail = false;

    bus_a.write_fail = true;
    TEST_ASSERT_EQUAL(INA226_ERR_I2C, INA226_Reset(&sensor_a));
    TEST_ASSERT_EQUAL_UINT32(Q16_16_FROM_INT(100U), sensor_a.current_lsb_q16_16_uA);
    TEST_ASSERT_EQUAL_HEX16(expected_cfg_a, bus_a.regs[INA226_CONFIG_REG]);

    TEST_ASSERT_EQUAL(INA226_OK, INA226_Reset(&sensor_b));
    TEST_ASSERT_EQUAL_UINT32(0U, sensor_b.current_lsb_q16_16_uA);
    TEST_ASSERT_EQUAL_HEX16(INA226_CONFIG_RESET_MASK, bus_b.regs[INA226_CONFIG_REG]);
    bus_a.write_fail = false;
}

void test_INA226_MultiBus_Should_Dispatch_Distinct_Callbacks_And_Handles(void) {
    mock_i2c_bus_t bus_1;
    mock_i2c_bus_t bus_2;
    Mock_Bus_Init(&bus_1);
    Mock_Bus_Init(&bus_2);
    bus_2.regs[INA226_MANUFACTURER_ID_REG] = 0x1234U;

    mock_alt_bus_read_calls = 0U;
    mock_alt_bus_write_calls = 0U;
    mock_alt_bus_last_handle = NULL;

    const ina226_config_t cfg_1 = {
        .i2c_addr = 0x40U,
        .r_shunt_uOhm = 100000U,
        .platform_i2c_handle = &bus_1,
        .i2c_read = Mock_MultiBus_Read_Callback,
        .i2c_write = Mock_MultiBus_Write_Callback
    };
    const ina226_config_t cfg_2 = {
        .i2c_addr = 0x40U,
        .r_shunt_uOhm = 100000U,
        .platform_i2c_handle = &bus_2,
        .i2c_read = Mock_AltBus_Read_Callback,
        .i2c_write = Mock_AltBus_Write_Callback
    };

    ina226_handle_t sensor_1 = {0};
    ina226_handle_t sensor_2 = {0};
    uint16_t mfg_1 = 0U;
    uint16_t mfg_2 = 0U;

    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK, 
        INA226_Init(&sensor_1, &cfg_1), 
        "INA226_Init not return INA226_OK for sensor 1.");
    
    TEST_ASSERT_EQUAL_MESSAGE(
        INA226_OK, 
        INA226_Init(&sensor_2, &cfg_2), 
        "INA226_Init not return INA226_OK for sensor 2.");

    // Operations on sensor_1 must not invoke sensor_2's callbacks.
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Manufacturer_ID(&sensor_1, &mfg_1));
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Power_Down(&sensor_1));
    TEST_ASSERT_EQUAL_HEX16(0x5449U, mfg_1);
    TEST_ASSERT_EQUAL_UINT32(0U, mock_alt_bus_read_calls);
    TEST_ASSERT_EQUAL_UINT32(0U, mock_alt_bus_write_calls);
    TEST_ASSERT_EQUAL_UINT32(1U, bus_1.read_count); // INA226_Read_Manufacturer_ID read from device
    TEST_ASSERT_EQUAL_UINT32(1U, bus_1.write_count);
    TEST_ASSERT_EQUAL_UINT32(0U, bus_2.read_count);
    TEST_ASSERT_EQUAL_UINT32(0U, bus_2.write_count);

    // Operations on sensor_2 must invoke Mock_AltBus_* with &bus_2 and leave bus_1 untouched.
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Read_Manufacturer_ID(&sensor_2, &mfg_2));
    TEST_ASSERT_EQUAL_PTR(&bus_2, mock_alt_bus_last_handle);
    TEST_ASSERT_EQUAL(INA226_OK, INA226_Power_Down(&sensor_2));
    TEST_ASSERT_EQUAL_PTR(&bus_2, mock_alt_bus_last_handle);
    TEST_ASSERT_EQUAL_HEX16(0x1234U, mfg_2);
    TEST_ASSERT_EQUAL_UINT32(1U, mock_alt_bus_read_calls);
    TEST_ASSERT_EQUAL_UINT32(1U, mock_alt_bus_write_calls);
    TEST_ASSERT_EQUAL_UINT32(1U, bus_1.read_count);
    TEST_ASSERT_EQUAL_UINT32(1U, bus_1.write_count);
    TEST_ASSERT_EQUAL_UINT32(1U, bus_2.read_count);
    TEST_ASSERT_EQUAL_UINT32(1U, bus_2.write_count);
}

// =========================================================================
// Tests for INA226 version macros
// =========================================================================

void test_INA226_Version_Macros_Should_Be_Consistent(void) {
    char expected[16];

    snprintf(expected, sizeof(expected), "%u.%u.%u",
             INA226_VERSION_MAJOR, INA226_VERSION_MINOR, INA226_VERSION_PATCH);

    TEST_ASSERT_EQUAL_STRING_MESSAGE(
        expected,
        INA226_VERSION_STRING,
        "INA226_VERSION_STRING does not match MAJOR.MINOR.PATCH macros."
    );

    TEST_ASSERT_EQUAL_UINT32_MESSAGE(
        INA226_VERSION_MAJOR,
        (uint32_t)((INA226_VERSION >> 16U) & 0xFFU),
        "INA226_VERSION major byte does not match INA226_VERSION_MAJOR."
    );

    TEST_ASSERT_EQUAL_UINT32_MESSAGE(
        INA226_VERSION_MINOR,
        (uint32_t)((INA226_VERSION >> 8U) & 0xFFU),
        "INA226_VERSION minor byte does not match INA226_VERSION_MINOR."
    );

    TEST_ASSERT_EQUAL_UINT32_MESSAGE(
        INA226_VERSION_PATCH,
        (uint32_t)(INA226_VERSION & 0xFFU),
        "INA226_VERSION patch byte does not match INA226_VERSION_PATCH."
    );
}

int main(void) {
    UNITY_BEGIN();

    // INA226_Init
    RUN_TEST(test_INA226_Init_Should_Return_Invalid_Param_On_Null_Pointer);
    RUN_TEST(test_INA226_Init_Should_Write_Correct_Initial_State_To_Handle);
    RUN_TEST(test_INA226_Init_Should_Return_Invalid_Param_On_Invalid_Cfg_Struct);

    // INA226_Read_Manufacturer_ID
    RUN_TEST(test_INA226_Read_Manufacturer_ID_Should_Return_Invalid_Param_On_Null_Pointer_And_Invalid_State_On_Non_Init_Handle);
    RUN_TEST(test_INA226_Read_Manufacturer_ID_Should_Return_Correct_Reg_Val);

    // INA226_Read_Die_ID
    RUN_TEST(test_INA226_Read_Die_ID_Should_Return_Invalid_Param_On_Null_Pointer_And_Invalid_State_On_Non_Init_Handle);
    RUN_TEST(test_INA226_Read_Die_ID_Should_Return_Correct_Reg_Val);

    // Cross-cutting I2C Callback, Error Propagation & Addressing
    // RUN_TEST(test_INA226_Functions_Should_Return_Invalid_Param_On_Null_I2C_Callbacks);
    RUN_TEST(test_INA226_Read_Functions_Should_Return_I2C_Error_And_Preserve_Output_On_Read_Fail);
    RUN_TEST(test_INA226_Mask_RMW_Functions_Should_Return_I2C_Error_On_Read_Or_Write_Fail);
    RUN_TEST(test_INA226_Functions_Should_Forward_Configured_I2C_Address);
    RUN_TEST(test_INA226_MultiBus_Should_Isolate_Sensors_Sharing_Same_I2C_Address);
    RUN_TEST(test_INA226_MultiBus_Should_Dispatch_Distinct_Callbacks_And_Handles);

    // INA226 version macros
    RUN_TEST(test_INA226_Version_Macros_Should_Be_Consistent);

    return UNITY_END();
}
