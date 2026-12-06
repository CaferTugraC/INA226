/**
 * @file ina226.c
 * @author Cafer Tura Çetin (cafercetin.tr@gmail.com)
 * @brief INA226 sensor driver source file.
 * @version 0.3
 * @date 2026-07-25
 * 
 * @copyright Copyright (c) 2026 Cafer Tura Çetin
 * SPDX-License-Identifier: MIT
 * 
 * Distributed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

/* ========================================================================= */
/*                                  INCLUDES                                 */
/* ========================================================================= */

#include "ina226.h"
#include "ina226_regs.h"
#include <stddef.h>
#include <stdint.h>

/* ========================================================================= */
/*                              PRIVATE FUNCTIONS                            */
/* ========================================================================= */

/**
 * @brief Read 16-bit register value from INA226.
 * 
 * @param cfg      Pointer to INA226 device configuration containing I2C address, handle, and read callback.
 * @param reg_addr Address of register to be read. 
 * @param value    Pointer where the read 16-bit value will be stored.
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; Error from cfg->i2c_read.
 *         - 2 : INA226_ERR_INVALID_PARAM; cfg, cfg->i2c_read, or value is NULL.
 * @details The INA226 transmits data in Big-Endian format. To avoid hardware
 *          architecture discrepancies, the data is fetched into a byte buffer and then
 *          safely shifted into the destination pointer in MSB-first order.
 */
static INA226_Status_t INA226_Read_Reg(const ina226_config_t *cfg, uint8_t reg_addr, uint16_t *value) {

    if (cfg == NULL || cfg->i2c_read == NULL || value == NULL) {
        return INA226_ERR_INVALID_PARAM;
    }

    uint8_t buffer[2] = {0U, 0U}; // buffer[0] = MSB, buffer[1] = LSB
    uint8_t i2c_status;

    i2c_status = cfg->i2c_read(cfg->platform_i2c_handle, cfg->i2c_addr, reg_addr, buffer, 2U);

    if (i2c_status != 0U) {
        return INA226_ERR_I2C; 
    }

    (*value) = (uint16_t)(((uint16_t)buffer[0] << 8U) | buffer[1]);

    return INA226_OK;
}

/**
 * @brief Write 16-bit value to INA226 register.
 * 
 * @param cfg      Pointer to INA226 device configuration containing I2C address, handle, and write callback.
 * @param reg_addr Address of register to write. 
 * @param value    16-bit value to be written to the register.
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; Error from cfg->i2c_write.
 *         - 2 : INA226_ERR_INVALID_PARAM; cfg or cfg->i2c_write is NULL.
 * @details The INA226 expects data in Big-Endian format. To avoid hardware
 *          architecture discrepancies, the 16-bit value is split and formatted 
 *          into a byte buffer (MSB first) before being sent over I2C.
 */
static INA226_Status_t INA226_Write_Reg(const ina226_config_t *cfg, uint8_t reg_addr, uint16_t value) {

    if (cfg == NULL || cfg->i2c_write == NULL) {
        return INA226_ERR_INVALID_PARAM;
    }

    uint8_t buffer[2] = {0U, 0U};
    uint8_t i2c_status;

    buffer[0] = (uint8_t)(value >> 8U);
    buffer[1] = (uint8_t)(value & 0xFFU);

    i2c_status = cfg->i2c_write(cfg->platform_i2c_handle, cfg->i2c_addr, reg_addr, buffer, 2U);

    if (i2c_status != 0U) {
        return INA226_ERR_I2C; 
    }

    return INA226_OK;
}

/**
 * @brief 
 * 
 * @param sensor 
 * @param option 
 * @param pos 
 * @return INA226_Status_t 
 */
static INA226_Status_t ina226_handle_update_config_shadow_reg(ina226_handle_t *sensor, INA226_Config_Option_t option, uint16_t pos) {

    uint16_t temp = sensor->configuration_shadow_reg;
    if (temp >> 12 != 0x4U) {
        return INA226_ERR_INVALID_STATE;
    }

    temp &= (uint16_t)(~(0x07U << pos));
    temp |= (uint16_t)((option & 0x07U) << pos);

    sensor->configuration_shadow_reg = temp;

    return INA226_OK;
}

/* 

    !THIS MULTI COMMETN BRACKET WILL DELETE WHEN THIS HELPER IS USED

static INA226_Status_t ina226_handle_write_config_shadow_reg(ina226_handle_t *sensor, uint16_t reg_val) {

    if (sensor->configuration_shadow_reg >> 12 != 0x4U) {
        return INA226_ERR_INVALID_STATE;
    }

    sensor->configuration_shadow_reg = reg_val;

    return INA226_OK;
}
*/

/**
 * @brief 
 * 
 * @param sensor 
 * @param reg_val 
 * @return INA226_Status_t 
 */
static INA226_Status_t ina226_handle_read_config_shadow_reg(ina226_handle_t *sensor, uint16_t *reg_val) {

    if (sensor->configuration_shadow_reg >> 12 != 0x4U) {
        return INA226_ERR_INVALID_STATE;
    }

    *reg_val = sensor->configuration_shadow_reg;

    return INA226_OK;
}

/**
 * @brief Helper function to perform read-modify-write on the configuration register.
 * 
 * @param cfg    Pointer to INA226 device configuration.
 * @param option Configuration field value to set.
 * @param mask   Bitmask corresponding to the configuration field.
 * @param pos    Bit shift position for the field.
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; Error during I2C read or write.
 *         - 2 : INA226_ERR_INVALID_PARAM; cfg or required I2C callback is NULL.
 */
static INA226_Status_t set_config_option(ina226_handle_t *sensor, INA226_Config_Option_t option, uint16_t mask, uint8_t pos) {

    if (sensor == NULL || sensor->cfg == NULL) {
        return INA226_ERR_INVALID_PARAM;
    }

    uint16_t reg_value = 0U;

    // Read the shadow register value.
    INA226_Status_t op_status;
    op_status = ina226_handle_read_config_shadow_reg(sensor, &reg_value);

    // check the I2C operation result.
    if (op_status != INA226_OK) {
        return op_status;
    }

    // Modify the interested bitfield of register: First clear the interested bitfield by using mask variable,
    // followed by setting the interested bitfield with the option.
    reg_value &= (uint16_t)(~mask);
    reg_value |= (uint16_t)((uint16_t)option << pos);

    op_status = INA226_Write_Reg(sensor->cfg, INA226_CONFIG_REG, reg_value);
    if (op_status != INA226_OK) {
        return INA226_ERR_I2C;
    }

    return ina226_handle_update_config_shadow_reg(sensor, option, pos);
}

static INA226_Status_t validate_configurations(const ina226_meas_config_t *meas_cfg) {

    if (meas_cfg == NULL
         || (meas_cfg->avg_mode > INA226_AVG_1024)
         || (meas_cfg->vbus_ct > INA226_CT_8244_US)
         || (meas_cfg->vsh_ct > INA226_CT_8244_US)) 
    {
        return INA226_ERR_INVALID_PARAM;
    }

    return INA226_OK;
}

/* ========================================================================= */
/*                              PUBLIC FUNCTIONS                             */
/* ========================================================================= */

INA226_Status_t INA226_Reset(ina226_handle_t *sensor) {
    if (sensor == NULL || sensor->cfg == NULL) return INA226_ERR_INVALID_PARAM;
   
    uint16_t config_reg_val = INA226_CONFIG_RESET_MASK;
    
    // Setting the reset bit (15) is resets all register to default values. And this bit its self-clears.
    // There is no need to read current value of register, write reset mask directly to register. 
    INA226_Status_t op_status;
    op_status = INA226_Write_Reg(sensor->cfg, INA226_CONFIG_REG, config_reg_val);
    if (op_status != INA226_OK) {
        return op_status;
    }

    sensor->current_lsb_q16_16_uA = 0;
    sensor->configuration_shadow_reg = INA226_CONFIG_DEFAULT_VAL;

    return INA226_OK;
}

INA226_Status_t INA226_Init(ina226_handle_t *sensor, const ina226_config_t *cfg) {

    if (sensor == NULL || cfg == NULL) {
        return INA226_ERR_INVALID_PARAM;
    }

    if (cfg->i2c_read == NULL || cfg->i2c_write == NULL || cfg->r_shunt_uOhm == 0U) {
        return INA226_ERR_INVALID_PARAM;
    }

    sensor->cfg = cfg;
    sensor->configuration_shadow_reg = INA226_CONFIG_DEFAULT_VAL;
    sensor->current_lsb_q16_16_uA = 0U;

    return INA226_OK;
}

INA226_Status_t INA226_Power_Down(ina226_handle_t *sensor) {

    if (sensor == NULL || sensor->cfg == NULL) {
        return INA226_ERR_INVALID_PARAM;
    }

    INA226_Status_t status;
    uint16_t reg_val;

    status = ina226_handle_read_config_shadow_reg(sensor, &reg_val);
    if (status != INA226_OK) {
        return status;
    }

    reg_val &= (uint16_t)(~INA226_CONFIG_MODE_MASK);
    reg_val |= ((uint16_t)INA226_SHUT_DOWN << INA226_CONFIG_MODE_POS);

    status = INA226_Write_Reg(sensor->cfg, INA226_CONFIG_REG, reg_val);
    if (status != INA226_OK) {
        return INA226_ERR_I2C;
    }

    return ina226_handle_update_config_shadow_reg(sensor, INA226_SHUT_DOWN, INA226_CONFIG_MODE_POS);
}

INA226_Status_t INA226_Prepare_Meas_Config(ina226_meas_config_t *meas_cfg, INA226_Avg_Time_t avg_mode, INA226_Conv_Time_t vbus_ct, INA226_Conv_Time_t vsh_ct) {
    
    // TODO bu kısımda meas_cfg değil girilen diğer parametreler doğrulanamlı
    // ilk çözüm olarka bir struct olşturulup oraya koşulsuz parametre olarak geçilir
    // eğer geçerliyse meas_cfg ye de aynı işelmler yapılır.
    if (meas_cfg == NULL || validate_configurations(meas_cfg) != INA226_OK) {
        return INA226_ERR_INVALID_PARAM;
    }

    meas_cfg->avg_mode = avg_mode;
    meas_cfg->vbus_ct = vbus_ct;
    meas_cfg->vsh_ct = vsh_ct;

    return INA226_OK;
}

INA226_Status_t INA226_Start_Continuous_Measurement(ina226_handle_t *sensor, const ina226_meas_config_t *meas_cfg, INA226_Mode_t mode) {

    if (sensor == NULL || sensor->cfg == NULL) {
        return INA226_ERR_INVALID_PARAM;
    }

    // Validate mode option
    if (mode > INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE || mode < INA226_CONTINUOUS_SHUNT_VOLTAGE) {
        return INA226_ERR_INVALID_PARAM;
    }

    if (validate_configurations(meas_cfg) != INA226_OK) {
        return INA226_ERR_INVALID_PARAM;
    }

    // read sensor->configuration_shadow_reg to local varibale
    uint16_t reg_val = sensor->configuration_shadow_reg;

    // modify the mode bits with mode parameter
    reg_val &= (uint16_t)(~INA226_CONFIG_MODE_MASK);
    reg_val |= (uint16_t)((uint16_t)mode << INA226_CONFIG_MODE_POS);

    // if meas_cfg != NULL modify measurement config bits with meas_cfg->* parameter
    if (meas_cfg != NULL) {
        reg_val &= (uint16_t)(~INA226_CONFIG_AVG_MASK | ~INA226_CONFIG_BUS_CT_MASK | ~INA226_CONFIG_SHUNT_CT_MASK);
        reg_val |= (uint16_t)(((uint16_t)meas_cfg->avg_mode << INA226_CONFIG_AVG_POS) 
                               | ((uint16_t)meas_cfg->vbus_ct << INA226_CONFIG_BUS_CT_POS)
                               | ((uint16_t)meas_cfg->vsh_ct << INA226_CONFIG_SHUNT_CT_POS));
    }

    // write local register value to device with sensor->cfg->i2c_write
    INA226_Status_t status = INA226_Write_Reg(sensor->cfg, INA226_CONFIG_REG, reg_val);
    if (status != INA226_OK) {
        return INA226_ERR_I2C;
    }

    sensor->configuration_shadow_reg = reg_val;

    return INA226_OK;
}

INA226_Status_t INA226_Configure_Measurement(ina226_handle_t *sensor, const ina226_meas_config_t *meas_cfg) {

    if (sensor == NULL || sensor->cfg == NULL || meas_cfg == NULL) {
        return INA226_ERR_INVALID_PARAM;
    }

    if (validate_configurations(meas_cfg) != INA226_OK) {
        return INA226_ERR_INVALID_PARAM;
    }

    uint16_t reg_val = sensor->configuration_shadow_reg;

    // If the current device state is any triggered mode, then return INA226_ERR_INVALID_STATE
    if ((reg_val & 0x0007U) > INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE || (reg_val & 0x0007U) < INA226_TRIGGERED_SHUNT_VOLTAGE) {
        return INA226_ERR_INVALID_STATE;
    }
    
    reg_val &= (uint16_t)(~INA226_CONFIG_AVG_MASK | ~INA226_CONFIG_BUS_CT_MASK | ~INA226_CONFIG_SHUNT_CT_MASK);
    reg_val |= (uint16_t)(((uint16_t)meas_cfg->avg_mode << INA226_CONFIG_AVG_POS) 
                            | ((uint16_t)meas_cfg->vbus_ct << INA226_CONFIG_BUS_CT_POS)
                            | ((uint16_t)meas_cfg->vsh_ct << INA226_CONFIG_SHUNT_CT_POS));
    
    INA226_Status_t status = INA226_Write_Reg(sensor->cfg, INA226_CONFIG_REG, reg_val);
    if (status != INA226_OK) {
        return INA226_ERR_I2C;
    }

    sensor->configuration_shadow_reg = reg_val;

    return INA226_OK;
}

INA226_Status_t INA226_Set_Shunt_Voltage_Conversion_Time(ina226_handle_t *sensor, INA226_Conv_Time_t conv_time) {
    if (sensor == NULL || sensor->cfg == NULL) return INA226_ERR_INVALID_PARAM;

    // Validate the conv_time parameter
    if (conv_time > INA226_CT_8244_US) {
        return INA226_ERR_INVALID_PARAM;
    }

    // Set with Read Modify Write.
    return set_config_option(sensor, conv_time, INA226_CONFIG_SHUNT_CT_MASK, INA226_CONFIG_SHUNT_CT_POS);
}

INA226_Status_t INA226_Set_Bus_Voltage_Conversion_Time(ina226_handle_t *sensor, INA226_Conv_Time_t conv_time) {
    if (sensor == NULL || sensor->cfg == NULL) return INA226_ERR_INVALID_PARAM;

    // Validate the conv_time parameter
    if (conv_time > INA226_CT_8244_US) {
        return INA226_ERR_INVALID_PARAM;
    }

    // Set with Read Modify Write.
    return set_config_option(sensor, conv_time, INA226_CONFIG_BUS_CT_MASK, INA226_CONFIG_BUS_CT_POS);
}

INA226_Status_t INA226_Set_Averaging_Mode( ina226_handle_t *sensor, INA226_Avg_Time_t avg_time) {
    if (sensor == NULL || sensor->cfg == NULL) return INA226_ERR_INVALID_PARAM;

    // Validate the avg_time parameter.
    if (avg_time > INA226_AVG_1024) {
        return INA226_ERR_INVALID_PARAM;
    }
    
    // Set with Read Modify Write.
    return set_config_option(sensor, avg_time, INA226_CONFIG_AVG_MASK, INA226_CONFIG_AVG_POS);
}

INA226_Status_t INA226_Set_Alert_Pin_Function(const ina226_handle_t *sensor, INA226_Alert_Func_t alert_func) {
    
    if (sensor == NULL || sensor->cfg == NULL || sensor->cfg->i2c_write == NULL) return INA226_ERR_INVALID_PARAM;

    // Validate the alert_func parameter using the bit-field structure of the alert function.
    // Extract the main alert source bits (bits [5:1]), excluding the Conversion Ready bit (bit 0).
    uint16_t main_bits = alert_func & INA226_ALERT_FUNC_MAIN_BITS_MASK;

    if (main_bits == 0U) {
        // No main alert source is selected. The only valid option in this case
        // is pure Conversion Ready (bit 0 only). Any other value is invalid.
        if (alert_func != INA226_ALERT_FUNC_CONVERSION_READY) {
            return INA226_ERR_INVALID_PARAM;
        }
    }
    else {
        // A main alert source is selected. Exactly one main bit must be set.
        // Power-of-two check: (x & (x - 1)) == 0 is true only when x has a single bit set.
        if ((main_bits & (main_bits - 1U)) != 0U) {
            return INA226_ERR_INVALID_PARAM;
        }
        // Remaining bits (after removing the main source and CVR bit) must be zero.
        // This rejects values with undefined or reserved bits set.
        if ((alert_func & ~(main_bits | INA226_ALERT_FUNC_CONVERSION_READY)) != 0U) {
            return INA226_ERR_INVALID_PARAM;
        }
    }

    uint16_t mask_en_reg = 0;

    INA226_Status_t op_status = INA226_Read_Reg(sensor->cfg, INA226_MASK_EN_REG, &mask_en_reg);

    if (op_status != INA226_OK) {
        return op_status;
    }

    mask_en_reg &= (uint16_t)(~INA226_MASK_ENABLE_ALERT_FUNC_MASK);
    mask_en_reg |= (uint16_t)((uint16_t)alert_func << (uint16_t)INA226_MASK_ENABLE_ALERT_FUNC_POS);

    return INA226_Write_Reg(sensor->cfg, INA226_MASK_EN_REG, mask_en_reg);
}

INA226_Status_t INA226_Get_Alert_Pin_Function(const ina226_handle_t *sensor, INA226_Alert_Func_t *alert_func) {

    if (sensor == NULL || sensor->cfg == NULL || alert_func == NULL) return INA226_ERR_INVALID_PARAM;

    uint16_t mask_en_reg = 0;
    INA226_Status_t op_status = INA226_Read_Reg(sensor->cfg, INA226_MASK_EN_REG, &mask_en_reg);

    if (op_status != INA226_OK) {
        return op_status;
    }

    *alert_func = (INA226_Alert_Func_t)((mask_en_reg & INA226_MASK_ENABLE_ALERT_FUNC_MASK) >> INA226_MASK_ENABLE_ALERT_FUNC_POS);
    
    return INA226_OK;
}

INA226_Status_t INA226_Set_Alert_Limit(const ina226_handle_t *sensor, int32_t limit_value) {

    if (sensor == NULL || sensor->cfg == NULL || sensor->cfg->i2c_write == NULL) return INA226_ERR_INVALID_PARAM;

    uint16_t alert_limit_reg_val = 0;
    INA226_Alert_Func_t alert_func;

    INA226_Status_t op_status = INA226_Get_Alert_Pin_Function(sensor, &alert_func);

    if (op_status != INA226_OK) {
        return op_status;
    }

    if (alert_func & INA226_ALERT_FUNC_SHUNT_CATEGORY_MASK) {

        // Shunt voltage alert: Convert limit from microvolts to register value.
        // Shunt Voltage LSB = 2.5 uV. Register = limit_value_uV / 2.5.
        // Reject values outside the representable int16 register range before scaling
        // (avoids int32 overflow and 64-bit division libcalls):
        //   (2 *  81918 + 2) / 5 =  32767 (INT16_MAX)
        //   (2 * -81921 - 2) / 5 = -32768 (INT16_MIN)
        const int32_t shunt_limit_max_uV = ((5 * (int32_t)INT16_MAX) + 2) / 2;
        const int32_t shunt_limit_min_uV = ((5 * (int32_t)INT16_MIN) - 2) / 2;
        if (limit_value > shunt_limit_max_uV || limit_value < shunt_limit_min_uV) {
            return INA226_ERR_MATH_OVERFLOW;
        }

        // Integer round-to-nearest: (2 * x + bias) / 5, where bias corrects rounding direction.
        int32_t reg_val = ((2 * limit_value) + (limit_value >= 0 ? 2 : -2)) / 5;

        alert_limit_reg_val = (uint16_t)(int16_t)reg_val;

    }

    else if (alert_func & INA226_ALERT_FUNC_BUS_CATEGORY_MASK) {

        if (limit_value < 0) {
            return INA226_ERR_INVALID_PARAM;
        }

        // Reject before the rounding addition can overflow int32.
        if (limit_value > INT32_MAX - ((int32_t)INA226_BUS_VOLTAGE_LSB_UV / 2)) {
            return INA226_ERR_MATH_OVERFLOW;
        }

        // Bus voltage alert: Convert limit from microvolts to register value.
        // Bus Voltage LSB = 1.25 mV = 1250 uV. Register = limit_value_uV / 1250.
        // Integer round-to-nearest: (limit_value + half_lsb) / lsb.
        int32_t reg_val = (limit_value + ((int32_t)INA226_BUS_VOLTAGE_LSB_UV / 2)) / (int32_t)INA226_BUS_VOLTAGE_LSB_UV;

        if (reg_val > INT16_MAX) {
            return INA226_ERR_MATH_OVERFLOW;
        }

        alert_limit_reg_val = (uint16_t)reg_val;

    }

    else if (alert_func & INA226_ALERT_FUNC_POWER_CATEGORY_MASK) {

        if (limit_value < 0) {
            return INA226_ERR_INVALID_PARAM;
        }

        if (sensor->current_lsb_q16_16_uA == 0) {
            return INA226_ERR_INVALID_STATE;
        }
        
        // Power alert: Convert limit from microwatts to register value.
        // Power LSB in Q16.16 [uW * 2^16] = 25 * current_lsb_q16_16_uA (max 37 bits).
        // Register = round((limit_value * 2^16) / power_lsb_q16_16).
        const uint64_t power_lsb_q16_16 = (uint64_t)sensor->current_lsb_q16_16_uA * 25ULL;
        const uint64_t scaled_limit = ((uint64_t)(uint32_t)limit_value << 16U) + (power_lsb_q16_16 >> 1U);

        // Overflow check before dividing: quotient >= 65536 iff scaled_limit >= power_lsb_q16_16 * 2^16.
        // power_lsb_q16_16 << 16 fits in 53 bits, so no uint64_t overflow is possible.
        if (scaled_limit >= (power_lsb_q16_16 << 16U)) {
            return INA226_ERR_MATH_OVERFLOW;
        }

        // Exact 16-bit restoring division with remainder carrying (avoids __aeabi_uldivmod).
        uint64_t rem = scaled_limit;
        uint64_t divisor = power_lsb_q16_16 << 15U;
        uint16_t reg_val = 0U;
        for (uint32_t bit = 0U; bit < 16U; bit++) {
            reg_val = (uint16_t)(reg_val << 1U);
            if (rem >= divisor) {
                rem -= divisor;
                reg_val |= 1U;
            }
            divisor >>= 1U;
        }

        alert_limit_reg_val = reg_val;

    }

    else {

        // No recognized alert category bit is set. This means either:
        //  - The alert pin is configured as Conversion Ready (no limit needed), or
        //  - The Mask/Enable register contains a corrupted/unexpected value.
        // In both cases, writing to the alert limit register is not meaningful.
        return INA226_ERR_INVALID_STATE;

    }

    return INA226_Write_Reg(sensor->cfg, INA226_ALERT_LIM_REG, alert_limit_reg_val);
}

INA226_Status_t INA226_Get_Alert_Status(const ina226_handle_t *sensor, INA226_Alert_Status_t *alert_status) {

    if (sensor == NULL || sensor->cfg == NULL || alert_status == NULL) return INA226_ERR_INVALID_PARAM;

    uint16_t mask_en_reg = 0;

    INA226_Status_t op_status = INA226_Read_Reg(sensor->cfg, INA226_MASK_EN_REG, &mask_en_reg);

    if (op_status != INA226_OK) {
        return op_status;
    }

    // Check Bit 4 (AFF: Alert Function Flag, 0x0010) and Bit 3 (CVRF: Conversion Ready Flag, 0x0008)
    // 0x0018U = AFF | CVRF
    if ((mask_en_reg & (INA226_MASK_EN_AFF_BIT | INA226_MASK_EN_CVRF_BIT)) == 0U) {
        // Neither AFF nor CVRF flag is set; no alert condition has occurred.
        (*alert_status) = INA226_ALERT_STATUS_NONE;
    }
    else if ((mask_en_reg & (INA226_MASK_EN_AFF_BIT | INA226_MASK_EN_CVRF_BIT)) == (INA226_MASK_EN_AFF_BIT | INA226_MASK_EN_CVRF_BIT)) {
        // Bit 3 (CVRF) and Bit 4 (AFF) are both set; alert was triggered due to Conversion Ready and configured alert function (e.g. over/under limit) was triggered.
        (*alert_status) = INA226_ALERT_STATUS_BOTH;
    }
    else if ((mask_en_reg & INA226_MASK_EN_AFF_BIT) != 0U) {
        // Bit 4 (AFF) is set; configured alert function (e.g. over/under limit) was triggered.
        (*alert_status) = INA226_ALERT_STATUS_LIMIT_EXCEEDED;
    }
    else {
        // Bit 3 (CVRF) is set; alert was triggered due to Conversion Ready.
        (*alert_status) = INA226_ALERT_STATUS_CONVERSION_READY;
    }
    return INA226_OK;
}

INA226_Status_t INA226_Set_Alert_Latch(const ina226_handle_t *sensor, INA226_Alert_Latch_t latch) {
    if (sensor == NULL || sensor->cfg == NULL || sensor->cfg->i2c_write == NULL) return INA226_ERR_INVALID_PARAM;
    if (latch > INA226_ALERT_LATCH_ENABLE) return INA226_ERR_INVALID_PARAM;

    uint16_t mask_en_reg = 0;
    INA226_Status_t op_status = INA226_Read_Reg(sensor->cfg, INA226_MASK_EN_REG, &mask_en_reg);

    if (op_status != INA226_OK) {
        return op_status;
    }

    if (latch == INA226_ALERT_LATCH_ENABLE) {
        mask_en_reg |= INA226_MASK_EN_LEN_BIT;
    } else {
        mask_en_reg &= (uint16_t)(~INA226_MASK_EN_LEN_BIT);
    }

    return INA226_Write_Reg(sensor->cfg, INA226_MASK_EN_REG, mask_en_reg);
}

INA226_Status_t INA226_Calibrate(ina226_handle_t *sensor, uint32_t current_lsb) {
   
    if (sensor == NULL || sensor->cfg == NULL || sensor->cfg->i2c_write == NULL) {
        return INA226_ERR_INVALID_PARAM;
    }

    if (sensor->cfg->r_shunt_uOhm == 0U || current_lsb == 0U) {
        return INA226_ERR_INVALID_PARAM;
    }

    // CAL = 0.00512 / (Current_LSB[A] * Rshunt[Ohm])
    // CAL = 5.12e9 / (current_lsb_uA * r_shunt_uOhm)
    //     = (2 * 2560000000) / denominator
    // Compute with 32-bit sequential division + exact remainder carrying to avoid
    // 64-bit division libcalls (__aeabi_uldivmod) on 32-bit MCUs, while reusing
    // rent_hi and rem0 for the Q16.16 actual Current_LSB computation below.
    const uint32_t r_shunt = sensor->cfg->r_shunt_uOhm;
    const uint64_t denominator = (uint64_t)current_lsb * (uint64_t)r_shunt;

    uint32_t rent_hi  = 2560000000U / r_shunt;
    uint32_t rem0     = 2560000000U % r_shunt;

    uint32_t q1   = rent_hi / current_lsb;
    uint32_t rem1 = rent_hi % current_lsb;

    // Exact remainder of 2560000000 % denominator; guaranteed <= 2560000000U (fits in uint32_t).
    uint32_t rem = (r_shunt * rem1) + rem0;

    // Combine both halves and round-to-nearest: floor((2*rem + floor(denominator/2)) / denominator)
    // Since rem < denominator, the extra quotient is in {0, 1, 2}.
    // 2*rem <= 5.12e9 and (denominator >> 1) < 2^63, so total_rem never overflows uint64_t.
    uint64_t total_rem = (2ULL * (uint64_t)rem) + (denominator >> 1U);

    uint64_t cal = 2ULL * (uint64_t)q1;
    if (total_rem >= denominator) {
        cal += 1ULL;
        total_rem -= denominator;
        if (total_rem >= denominator) {
            cal += 1ULL;
        }
    }
    

    if (cal == 0ULL || cal > INA226_CALIBRATION_MAX_VAL) {
        return INA226_ERR_INVALID_PARAM;
    }

    const uint16_t calibration_reg_val = (uint16_t)cal;

    // actual_curr_lsb_q16_16_uA = (5.12e9 * 2^16) / (calibration_reg_val * r_shunt)
    // Overflows uint32_t (>= 2^32) iff calibration_reg_val * r_shunt <= 5.12e9 / 2^16 = 78125.
    if ((uint64_t)calibration_reg_val * (uint64_t)r_shunt <= (5120000000ULL >> 16U)) {
        return INA226_ERR_MATH_OVERFLOW;
    }

    uint32_t actual_curr_lsb_q16_16_uA;

    /*
     * Recompute the actual Current_LSB in Q16.16 fixed-point [uA * 2^16] from the
     * rounded 15-bit calibration register value so subsequent reads match the chip's
     * true scaling without using floating-point arithmetic:
     *   actual_curr_lsb_q16_16_uA = (5.12e9 * 2^16) / (calibration_reg_val * r_shunt)
     *                             = (2560000000 * 2^17) / (r_shunt * calibration_reg_val)
     */

    // 1) Compute the 17 fractional bits of (2560000000 * 2^17) / r_shunt via a 17-step
    //    shift-subtract loop on a 64-bit remainder. Works across the full uint32_t
    //    r_shunt range (1 uOhm .. UINT32_MAX) without overflow or 64-bit div libcalls.
    uint64_t frac_rem = (uint64_t)rem0;
    uint32_t rent_lo  = 0U;
    for (uint8_t bit = 0U; bit < 17U; bit++) {
        frac_rem <<= 1U;
        rent_lo <<= 1U;
        if (frac_rem >= (uint64_t)r_shunt) {
            frac_rem -= (uint64_t)r_shunt;
            rent_lo |= 1U;
        }
    }

    // 2) Divide the intermediate quotient ((rent_hi << 17) + rent_lo) by
    //    calibration_reg_val (1..32767) with round-to-nearest, then recombine.
    uint32_t cur_hi  = rent_hi / calibration_reg_val;
    uint32_t cur_rem = rent_hi % calibration_reg_val;
    uint32_t cur_lo  = ((cur_rem << 17U) + rent_lo + ((uint32_t)calibration_reg_val >> 1U)) / calibration_reg_val;

    actual_curr_lsb_q16_16_uA = (cur_hi << 17U) + cur_lo;

    // Write the calibration register first; only update handle state on success.
    INA226_Status_t op_status = INA226_Write_Reg(sensor->cfg, INA226_CALIBRATION_REG, calibration_reg_val);
    if (op_status != INA226_OK) {
        return op_status;
    }

    // Store the actual Current_LSB (Q16.16 uA); Power_LSB (25 * Current_LSB) is derived dynamically.
    sensor->current_lsb_q16_16_uA = actual_curr_lsb_q16_16_uA;

    return INA226_OK;
}

INA226_Status_t INA226_Trigger_Measurement(ina226_handle_t *sensor, const ina226_meas_config_t *meas_cfg, INA226_Mode_t trigger_mode) {

    if (sensor == NULL || sensor->cfg == NULL) {
        return INA226_ERR_INVALID_PARAM;
    }

    // Validate the triggered mode option
    if (trigger_mode > 3U || trigger_mode < 1U) {
        return INA226_ERR_INVALID_PARAM;
    }

    if (validate_configurations(meas_cfg) != INA226_OK) {
        return INA226_ERR_INVALID_PARAM;
    }

    INA226_Status_t status;
    uint16_t reg_val;

    status = ina226_handle_read_config_shadow_reg(sensor, &reg_val);
    if (status != INA226_OK) {
        return status;
    }

    reg_val &= (uint16_t)(~INA226_CONFIG_MODE_MASK);
    reg_val |= (uint16_t)((uint16_t)trigger_mode << INA226_CONFIG_MODE_POS);

    if (meas_cfg != NULL) {
        reg_val &= (uint16_t)(~INA226_CONFIG_AVG_MASK | ~INA226_CONFIG_BUS_CT_MASK | ~INA226_CONFIG_SHUNT_CT_MASK);
        reg_val |= (uint16_t)(((uint16_t)meas_cfg->avg_mode << INA226_CONFIG_AVG_POS) 
                               | ((uint16_t)meas_cfg->vbus_ct << INA226_CONFIG_BUS_CT_POS)
                               | ((uint16_t)meas_cfg->vsh_ct << INA226_CONFIG_SHUNT_CT_POS));
    }

    status = INA226_Write_Reg(sensor->cfg, INA226_CONFIG_REG, reg_val);
    if (status != INA226_OK) {
        return INA226_ERR_I2C;
    }

    return ina226_handle_update_config_shadow_reg(sensor, trigger_mode, INA226_CONFIG_MODE_POS);
}

INA226_Status_t INA226_Read_Current(const ina226_handle_t *sensor, int32_t *current) {

    if (sensor == NULL || sensor->cfg == NULL || current == NULL) return INA226_ERR_INVALID_PARAM;

    uint16_t current_reg = 0U;
    
    INA226_Status_t op_status = INA226_Read_Reg(sensor->cfg, INA226_CURRENT_REG, &current_reg);

    if (op_status != INA226_OK) {
        return op_status;
    }

    // current_reg * current_lsb_q16_16_uA is in Q48.16 [uA * 2^16]; round-to-nearest to [uA].
    // With int16_t [-32768..32767] and uint32_t Q16.16 [0..UINT32_MAX], the rounded result is
    // bounded to [INT32_MIN .. 2147418112] and always fits in int32_t.
    int64_t curr_q16_16 = (int64_t)(int16_t)current_reg * (int64_t)sensor->current_lsb_q16_16_uA;
    int64_t curr64_uA = (curr_q16_16 + (curr_q16_16 >= 0 ? 32768LL : -32768LL)) / 65536LL;

    (*current) = (int32_t)curr64_uA;

    return INA226_OK;
}

INA226_Status_t INA226_Read_Shunt_Voltage(const ina226_handle_t *sensor, int32_t *voltage) {

    if (sensor == NULL || sensor->cfg == NULL || voltage == NULL) return INA226_ERR_INVALID_PARAM;

    uint16_t shunt_voltage_reg = 0U;

    INA226_Status_t op_status = INA226_Read_Reg(sensor->cfg, INA226_SH_VOLTAGE_REG, &shunt_voltage_reg);

    if (op_status != INA226_OK) {
        return op_status;
    }

    int32_t raw = (int32_t)(int16_t)shunt_voltage_reg;

    int64_t scaled = (int64_t)raw * 5LL;
    int32_t voltage_uV = (int32_t)((scaled + (scaled >= 0 ? 1LL : -1LL)) / 2LL); // round-to-nearest

    (*voltage) = voltage_uV;

    return INA226_OK;
}

INA226_Status_t INA226_Read_Bus_Voltage(const ina226_handle_t *sensor, uint32_t *voltage) {

    if (sensor == NULL || sensor->cfg == NULL || voltage == NULL) return INA226_ERR_INVALID_PARAM;

    uint16_t bus_voltage_reg = 0U;
    
    INA226_Status_t op_status = INA226_Read_Reg(sensor->cfg, INA226_BUS_VOLTAGE_REG, &bus_voltage_reg);

    if (op_status != INA226_OK) {
        return op_status;
    }

    // Bus Voltage [uV] = Bus Voltage Register Value * Bus Voltage LSB [uV]
    (*voltage) = (uint32_t)bus_voltage_reg * INA226_BUS_VOLTAGE_LSB_UV;

    return INA226_OK;
}

INA226_Status_t INA226_Read_Power(const ina226_handle_t *sensor, uint32_t *power) {

    if (sensor == NULL || sensor->cfg == NULL || power == NULL) return INA226_ERR_INVALID_PARAM;

    uint16_t power_reg = 0U;
    
    INA226_Status_t op_status = INA226_Read_Reg(sensor->cfg, INA226_POWER_REG, &power_reg);

    if (op_status != INA226_OK) {
        return op_status;
    }

    // Power [uW] = Power Register Value * Power LSB [uW]
    uint64_t pwr64_q16_16_uW = (uint64_t)((uint32_t)power_reg * 25U) * (uint64_t)sensor->current_lsb_q16_16_uA;
    uint64_t pwr64_uW =  (pwr64_q16_16_uW + 32768ULL) / 65536ULL;

    if (pwr64_uW > (uint64_t)UINT32_MAX) {
        return INA226_ERR_MATH_OVERFLOW;
    }

    (*power) = (uint32_t)pwr64_uW;

    return INA226_OK;
}

INA226_Status_t INA226_Read_Manufacturer_ID(const ina226_handle_t *sensor, uint16_t *out_mfg_id) {

    if (sensor == NULL || sensor->cfg == NULL || out_mfg_id == NULL) {
        return INA226_ERR_INVALID_PARAM;
    }

    return INA226_Read_Reg(sensor->cfg, INA226_MANUFACTURER_ID_REG, out_mfg_id);
}

INA226_Status_t INA226_Read_Die_ID(const ina226_handle_t *sensor, uint16_t *out_die_id) {
    
    if (sensor == NULL || sensor->cfg == NULL || out_die_id == NULL) {
        return INA226_ERR_INVALID_PARAM;
    } 

    return INA226_Read_Reg(sensor->cfg, INA226_DIE_ID_REG, out_die_id);
}
