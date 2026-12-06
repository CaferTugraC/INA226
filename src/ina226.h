/**
 * @file ina226.h
 * @author Cafer Tura Çetin (cafercetin.tr@gmail.com)
 * @brief INA226 Bi-directional Current and Power Monitor driver header file.
 * @version 0.3
 * @date 2026-07-25
 * 
 * @copyright Copyright (c) 2026 Cafer Tura Çetin
 * SPDX-License-Identifier: MIT
 * 
 * Distributed under the MIT License.
 * See LICENSE file in the project root for full license information.
 */

#ifndef INA226_H_
#define INA226_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/*                                  VERSION                                  */
/* ========================================================================= */

#define INA226_VERSION_MAJOR        (0U) /**< Driver major version (incompatible API/ABI changes). */
#define INA226_VERSION_MINOR        (3U) /**< Driver minor version (backward compatible additions). */
#define INA226_VERSION_PATCH        (0U) /**< Driver patch version (backward compatible fixes). */

/**
 * @brief Driver version as a single comparable number: 0x00MMmmpp (major, minor, patch).
 *
 *        Example: "#if INA226_VERSION >= 0x000300UL" checks for version 0.3.0 or newer.
 *        Uses unsigned long arithmetic so the value is correct on 16-bit int targets (e.g. AVR)
 *        and inside preprocessor conditionals.
 */
#define INA226_VERSION              ((INA226_VERSION_MAJOR * 65536UL) + (INA226_VERSION_MINOR * 256UL) + INA226_VERSION_PATCH)

/**
 * @brief Driver version as a string literal ("MAJOR.MINOR.PATCH").
 */
#define INA226_VERSION_STRING       "0.3.0"

/* ========================================================================= */
/*                              TYPES & DEFINES                              */
/* ========================================================================= */

/**
 * @brief INA226 configuration option type definition.
 * 
 */
typedef uint8_t INA226_Config_Option_t;

/**
 * @brief Return value status codes of the driver functions.
 *
 * @details When multiple error conditions apply to a single API call, upfront checks are
 *          evaluated in order: parameter validation (INA226_ERR_INVALID_PARAM), then
 *          handle/device state (INA226_ERR_INVALID_STATE), then I2C transport
 *          (INA226_ERR_I2C). Checks that depend on handle configuration or a register
 *          read (such as computed CAL range in INA226_Calibrate() or active-alert-dependent
 *          checks in INA226_Set_Alert_Limit()) are evaluated once those prerequisites succeed.
 */
typedef INA226_Config_Option_t INA226_Status_t;
#define INA226_OK                   ((INA226_Status_t)0U) /**< Operation completed successfully. */
#define INA226_ERR_I2C              ((INA226_Status_t)1U) /**< I2C communication failure. */
#define INA226_ERR_INVALID_PARAM    ((INA226_Status_t)2U) /**< NULL pointer or invalid parameter passed. */
#define INA226_ERR_MATH_OVERFLOW    ((INA226_Status_t)3U) /**< Calculated value exceeds representable range. */
#define INA226_ERR_INVALID_STATE    ((INA226_Status_t)4U) /**< Handle not initialized or operation invalid in current configuration. */

/**
 * @brief INA226 Alert pin status macros.
 * 
 */
typedef INA226_Config_Option_t INA226_Alert_Status_t;
#define INA226_ALERT_STATUS_NONE                    ((INA226_Alert_Status_t)0U) /**< No alert asserted. */
#define INA226_ALERT_STATUS_LIMIT_EXCEEDED          ((INA226_Alert_Status_t)1U) /**< Configured alert limit exceeded (AFF). */
#define INA226_ALERT_STATUS_CONVERSION_READY        ((INA226_Alert_Status_t)2U) /**< Conversion ready flag asserted (CVRF). */
#define INA226_ALERT_STATUS_BOTH                    ((INA226_Alert_Status_t)3U) /**< Both limit exceeded and conversion ready asserted. */

/**
 * @brief INA226 Conversion time option macros.
 * 
 */
typedef INA226_Config_Option_t INA226_Conv_Time_t;
#define INA226_CT_140_US            ((INA226_Conv_Time_t)0x00U) /**< 140 µs conversion time. */
#define INA226_CT_204_US            ((INA226_Conv_Time_t)0x01U) /**< 204 µs conversion time. */
#define INA226_CT_332_US            ((INA226_Conv_Time_t)0x02U) /**< 332 µs conversion time. */
#define INA226_CT_588_US            ((INA226_Conv_Time_t)0x03U) /**< 588 µs conversion time. */
#define INA226_CT_1100_US           ((INA226_Conv_Time_t)0x04U) /**< 1.1 ms conversion time (default). */
#define INA226_CT_2116_US           ((INA226_Conv_Time_t)0x05U) /**< 2.116 ms conversion time. */
#define INA226_CT_4156_US           ((INA226_Conv_Time_t)0x06U) /**< 4.156 ms conversion time. */
#define INA226_CT_8244_US           ((INA226_Conv_Time_t)0x07U) /**< 8.244 ms conversion time. */

/**
 * @brief INA226 Averaging time option macros.
 * 
 */
typedef INA226_Config_Option_t INA226_Avg_Time_t;
#define INA226_AVG_1                ((INA226_Avg_Time_t)0x00U) /**< 1 sample (default, no averaging). */
#define INA226_AVG_4                ((INA226_Avg_Time_t)0x01U) /**< 4 samples averaged. */
#define INA226_AVG_16               ((INA226_Avg_Time_t)0x02U) /**< 16 samples averaged. */
#define INA226_AVG_64               ((INA226_Avg_Time_t)0x03U) /**< 64 samples averaged. */
#define INA226_AVG_128              ((INA226_Avg_Time_t)0x04U) /**< 128 samples averaged. */
#define INA226_AVG_256              ((INA226_Avg_Time_t)0x05U) /**< 256 samples averaged. */
#define INA226_AVG_512              ((INA226_Avg_Time_t)0x06U) /**< 512 samples averaged. */
#define INA226_AVG_1024             ((INA226_Avg_Time_t)0x07U) /**< 1024 samples averaged. */

/**
 * @brief INA226 Operation mode option macros.
 * 
 */
typedef INA226_Config_Option_t INA226_Mode_t;
#define INA226_SHUT_DOWN                        ((INA226_Mode_t)0x00U) /**< Power-down / Shutdown mode. */
#define INA226_TRIGGERED_SHUNT_VOLTAGE          ((INA226_Mode_t)0x01U) /**< Shunt voltage, single-shot (triggered). */
#define INA226_TRIGGERED_BUS_VOLTAGE            ((INA226_Mode_t)0x02U) /**< Bus voltage, single-shot (triggered). */
#define INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE  ((INA226_Mode_t)0x03U) /**< Shunt and bus voltage, single-shot (triggered). */
#define INA226_SHUT_DOWN_ALT                    ((INA226_Mode_t)0x04U) /**< Alternative power-down mode (shutdown). */
#define INA226_CONTINUOUS_SHUNT_VOLTAGE         ((INA226_Mode_t)0x05U) /**< Shunt voltage, continuous measurement. */
#define INA226_CONTINUOUS_BUS_VOLTAGE           ((INA226_Mode_t)0x06U) /**< Bus voltage, continuous measurement. */
#define INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE ((INA226_Mode_t)0x07U) /**< Shunt and bus voltage, continuous (default). */

/**
 * @brief INA226 Alert function option macros.
 * 
 */
typedef uint16_t INA226_Alert_Func_t;
#define INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT                  ((INA226_Alert_Func_t)0x20U) /**< Shunt Voltage Over-Limit (SOL). */
#define INA226_ALERT_FUNC_SHUNT_VOLTAGE_UNDER_LIMIT                 ((INA226_Alert_Func_t)0x10U) /**< Shunt Voltage Under-Limit (SUL). */
#define INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT                    ((INA226_Alert_Func_t)0x08U) /**< Bus Voltage Over-Limit (BOL). */
#define INA226_ALERT_FUNC_BUS_VOLTAGE_UNDER_LIMIT                   ((INA226_Alert_Func_t)0x04U) /**< Bus Voltage Under-Limit (BUL). */
#define INA226_ALERT_FUNC_POWER_OVER_LIMIT                          ((INA226_Alert_Func_t)0x02U) /**< Power Over-Limit (POL). */
#define INA226_ALERT_FUNC_CONVERSION_READY                          ((INA226_Alert_Func_t)0x01U) /**< Conversion Ready (CVRF only). */
#define INA226_ALERT_FUNC_SHUNT_VOLTAGE_OVER_LIMIT_CVR              ((INA226_Alert_Func_t)0x21U) /**< Shunt Voltage Over-Limit with Conversion Ready. */
#define INA226_ALERT_FUNC_SHUNT_VOLTAGE_UNDER_LIMIT_CVR             ((INA226_Alert_Func_t)0x11U) /**< Shunt Voltage Under-Limit with Conversion Ready. */
#define INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT_CVR                ((INA226_Alert_Func_t)0x09U) /**< Bus Voltage Over-Limit with Conversion Ready. */
#define INA226_ALERT_FUNC_BUS_VOLTAGE_UNDER_LIMIT_CVR               ((INA226_Alert_Func_t)0x05U) /**< Bus Voltage Under-Limit with Conversion Ready. */
#define INA226_ALERT_FUNC_POWER_OVER_LIMIT_CVR                      ((INA226_Alert_Func_t)0x03U) /**< Power Over-Limit with Conversion Ready. */

/* Backward compatibility aliases */
#define INA226_ALERT_FUNC_SHUNT_VOLTAGE_UNDER_LIMIT_CON_READY_CVR   INA226_ALERT_FUNC_SHUNT_VOLTAGE_UNDER_LIMIT_CVR /**< Backward compatibility alias. */
#define INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT_CON_READY_CVR      INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT_CVR    /**< Backward compatibility alias. */
#define INA226_ALERT_FUNC_BUS_VOLTAGE_UNDER_LIMIT_CON_READY_CVR     INA226_ALERT_FUNC_BUS_VOLTAGE_UNDER_LIMIT_CVR   /**< Backward compatibility alias. */
#define INA226_ALERT_FUNC_POWER_OVER_LIMIT_CON_READY_CVR            INA226_ALERT_FUNC_POWER_OVER_LIMIT_CVR          /**< Backward compatibility alias. */

/**
 * @brief INA226 Alert latch mode option macros.
 * 
 */
typedef INA226_Config_Option_t INA226_Alert_Latch_t;
#define INA226_ALERT_LATCH_TRANSPARENT              ((INA226_Alert_Latch_t)0U) /**< Transparent mode (alert clears when condition clears). */
#define INA226_ALERT_LATCH_ENABLE                   ((INA226_Alert_Latch_t)1U) /**< Latch mode (alert latches until Mask/Enable is read). */


/**
 * @brief Immutable hardware and I2C transport configuration for an INA226 device.
 *
 * @details Separating static board configuration from runtime calibration state allows
 *          this structure to be declared const (and placed in flash/ROM on MCUs) and
 *          supports multiple INA226 devices across independent I2C buses via per-device
 *          platform_i2c_handle and callback pointers.
 *
 * @note The structure pointed to by ina226_handle_t::cfg must remain valid for the
 *       entire lifetime of the handle.
 *
 * @see ina226_handle_t
 */
typedef struct {
    uint8_t i2c_addr;          /**< I2C device address (typically 7-bit, 0x40 .. 0x4F). Passed unmodified to i2c_read and i2c_write. */
    uint32_t r_shunt_uOhm;     /**< Shunt resistor resistance in micro-ohms [µΩ] (valid range: 1 .. 4294967295).
                                    Together with the requested current_lsb in INA226_Calibrate(), it must produce
                                    a CAL register value in [1 .. 32767] and an actual Current_LSB below 65536 µA. */
    void *platform_i2c_handle; /**< Opaque platform/bus context pointer forwarded verbatim to i2c_read and i2c_write
                                    (e.g. a HAL I2C peripheral handle). May be NULL if the callbacks do not need it. */

    /** Platform I2C register read callback. Receives platform_i2c_handle, dev_addr, 8-bit reg_addr,
        destination buffer data (MSB-first), and len (always 2). Must return 0 on success, non-zero on error. */
    uint8_t (*i2c_read)(void *platform_i2c_handle, uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len);

    /** Platform I2C register write callback. Receives platform_i2c_handle, dev_addr, 8-bit reg_addr,
        source buffer data (MSB-first), and len (always 2). Must return 0 on success, non-zero on error. */
    uint8_t (*i2c_write)(void *platform_i2c_handle, uint8_t dev_addr, uint8_t reg_addr, const uint8_t *data, uint16_t len);
} ina226_config_t;

/**
 * @brief Sensor measurement configuration profile.
 *
 * @details Holds the sample averaging mode (avg_mode), bus voltage conversion time (vbus_ct),
 *          and shunt voltage conversion time (vsh_ct). Callers may define immutable const profiles
 *          for reuse or modify fields dynamically at runtime.
 *
 * @see INA226_MEAS_CONFIG_INIT
 * @see INA226_MEAS_CONFIG_DEFAULT
 * @see INA226_Prepare_Meas_Config
 * @see INA226_Start_Continuous_Measurement
 * @see INA226_Trigger_Measurement
 * @see INA226_Configure_Measurement
 */
typedef struct {
    INA226_Avg_Time_t avg_mode; /**< Sample averaging mode option (INA226_AVG_1 .. INA226_AVG_1024). */
    INA226_Conv_Time_t vbus_ct; /**< Bus voltage conversion time option (INA226_CT_140_US .. INA226_CT_8244_US). */
    INA226_Conv_Time_t vsh_ct;  /**< Shunt voltage conversion time option (INA226_CT_140_US .. INA226_CT_8244_US). */
} ina226_meas_config_t;

// TODO Bunlar buradan daha uygun bir yere taşınabilir.
/**
 * @brief Static initializer macro for an ina226_meas_config_t structure.
 *
 * @note All arguments must be valid INA226 configuration option macros. No range validation
 *       is performed by this macro; use INA226_Prepare_Meas_Config() for runtime validation.
 *
 * @param avg    Sample averaging mode option (INA226_AVG_1 .. INA226_AVG_1024).
 * @param vbus   Bus voltage conversion time option (INA226_CT_140_US .. INA226_CT_8244_US).
 * @param vshunt Shunt voltage conversion time option (INA226_CT_140_US .. INA226_CT_8244_US).
 */
#define INA226_MEAS_CONFIG_INIT(avg, vbus, vshunt) \
    { .avg_mode = (avg), .vbus_ct = (vbus), .vsh_ct = (vshunt) }

/**
 * @brief Default initializer macro for an ina226_meas_config_t structure.
 *
 * @note Power-on default measurement settings: 1-sample averaging (INA226_AVG_1),
 *       1.1 ms bus voltage conversion time (INA226_CT_1100_US), and
 *       1.1 ms shunt voltage conversion time (INA226_CT_1100_US).
 */
#define INA226_MEAS_CONFIG_DEFAULT \
    INA226_MEAS_CONFIG_INIT(INA226_AVG_1, INA226_CT_1100_US, INA226_CT_1100_US)


/**
 * @brief INA226 runtime device handle binding a static configuration to calibration and shadow register state.
 *
 * @details Initialize a handle by calling INA226_Init() with a pointer to a valid
 *          ina226_config_t instance, which binds cfg, clears current_lsb_q16_16_uA to 0,
 *          and sets configuration_shadow_reg to the power-on default (0x4127). Call
 *          INA226_Calibrate() to compute and program the device's Calibration Register
 *          and populate current_lsb_q16_16_uA.
 *
 * @note Do not modify cfg, current_lsb_q16_16_uA, or configuration_shadow_reg directly;
 *       all fields are managed by the driver lifecycle, calibration, and configuration
 *       functions.
 *
 * @see ina226_config_t
 * @see INA226_Init
 * @see INA226_Calibrate
 * @see INA226_Reset
 * @see INA226_Configure_Measurement
 */
typedef struct {
    const ina226_config_t *cfg;        /**< Pointer to the device's immutable hardware and I2C configuration. Must not be NULL. */
    uint32_t current_lsb_q16_16_uA;    /**< Actual Current_LSB in unsigned Q16.16 fixed-point microamperes [µA * 2^16],
                                            back-calculated from the rounded 15-bit CAL register by INA226_Calibrate().
                                            Zero indicates an uncalibrated handle. Power_LSB is derived dynamically
                                            as 25 * Current_LSB. */
    uint16_t configuration_shadow_reg; /**< Shadow copy of the 16-bit Configuration Register (0x00) holding the
                                            assumed device state. Initialized to 0x4127 (POR default) by INA226_Init(). */
} ina226_handle_t;

/* ========================================================================= */
/*                            FUNCTION PROTOTYPES                            */
/* ========================================================================= */

/**
 * @defgroup ina226_device_control Device Control
 * @brief Initialize, reset, and control the power state of the INA226 device.
 * @details Error precedence follows INA226_Status_t: parameter validation
 *          (INA226_ERR_INVALID_PARAM), then handle state (INA226_ERR_INVALID_STATE),
 *          then I2C transport (INA226_ERR_I2C).
 * @{
 */

/**
 * @brief Initialize an INA226 device handle with its hardware configuration and default runtime state.
 *
 * @details Performs software-only initialization (no I2C transaction): validates cfg, binds
 *          sensor->cfg to cfg, sets sensor->configuration_shadow_reg to the power-on default
 *          (0x4127), and clears sensor->current_lsb_q16_16_uA to 0. On error, *sensor is left
 *          unchanged.
 *
 * @note The structure pointed to by cfg must remain valid for the entire lifetime of sensor.
 *       Calling INA226_Init() on an already initialized handle updates sensor->cfg and resets
 *       its runtime state back to the power-on defaults (0x4127 and 0) without performing any
 *       I2C access, which may be used as a software-only handle reset.
 *
 * @param sensor Destination INA226 device handle. Must not be NULL.
 * @param cfg    Pointer to the device's hardware and I2C transport configuration. Must not be
 *               NULL, and must have non-NULL i2c_read/i2c_write callbacks and non-zero r_shunt_uOhm.
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor, cfg, cfg->i2c_read, or cfg->i2c_write is NULL,
 *               or cfg->r_shunt_uOhm is 0.
 */
INA226_Status_t INA226_Init(ina226_handle_t *sensor, const ina226_config_t *cfg);

/**
 * @brief Reset the destination INA226 device to power-on default register states and reset handle state.
 *
 * @details Sets the Reset bit (bit 15) of the Configuration Register (0x00). On I2C success,
 *          clears sensor->current_lsb_q16_16_uA to 0 and resets sensor->configuration_shadow_reg
 *          to the power-on default (0x4127) while preserving sensor->cfg. On I2C failure,
 *          the handle state is left unchanged.
 *
 * @note The handle must be initialized with INA226_Init() beforehand.
 *
 * @param sensor Destination INA226 device handle. Must not be NULL.
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while writing to the configuration register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor is NULL.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Reset(ina226_handle_t *sensor);

/**
 * @brief Place the destination INA226 device into power-down (shutdown) mode.
 *
 * @details Sets the operating mode to power-down while preserving the current averaging
 *          and conversion time settings, using a single I2C write to the Configuration
 *          Register (0x00) without performing an I2C read. On parameter or state errors,
 *          no I2C transaction is performed; on I2C failure, the handle's cached
 *          configuration state is left unchanged.
 *
 * @note Returning from power-down mode to an active measurement mode requires a 40 µs
 *       full-recovery time (datasheet SBOS547A).
 *
 * @param sensor Destination INA226 device handle. Must not be NULL.
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while writing to the configuration register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor is NULL.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Power_Down(ina226_handle_t *sensor);

/** @} */ /* end of ina226_device_control */

/**
 * @defgroup ina226_config Configuration
 * @brief Configure conversion times, averaging, and operating mode.
 * @details When multiple error conditions apply to a single call in this group, checks are
 *          evaluated in order: parameter validation (INA226_ERR_INVALID_PARAM), then
 *          handle/device state (INA226_ERR_INVALID_STATE), then I2C transport (INA226_ERR_I2C).
 * @{
 */

/**
 * @name Measurement Configuration Struct
 * @{
 */

/**
 * @brief Validate and populate an ina226_meas_config_t structure.
 *
 * @details Performs software-only validation (no I2C transaction) on the provided
 *          averaging mode and bus/shunt conversion time options. If all inputs are
 *          valid, updates *meas_cfg with the new settings. On error, *meas_cfg is
 *          left unchanged.
 *
 * @param meas_cfg Pointer to the measurement configuration structure to populate. Must not be NULL.
 * @param avg_mode Sample averaging mode option. Valid values:
 *                 INA226_AVG_1, INA226_AVG_4, INA226_AVG_16, INA226_AVG_64,
 *                 INA226_AVG_128, INA226_AVG_256, INA226_AVG_512, INA226_AVG_1024.
 * @param vbus_ct  Bus voltage conversion time option. Valid values:
 *                 INA226_CT_140_US, INA226_CT_204_US, INA226_CT_332_US, INA226_CT_588_US,
 *                 INA226_CT_1100_US, INA226_CT_2116_US, INA226_CT_4156_US, INA226_CT_8244_US.
 * @param vsh_ct   Shunt voltage conversion time option. Valid values:
 *                 INA226_CT_140_US, INA226_CT_204_US, INA226_CT_332_US, INA226_CT_588_US,
 *                 INA226_CT_1100_US, INA226_CT_2116_US, INA226_CT_4156_US, INA226_CT_8244_US.
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 2 : INA226_ERR_INVALID_PARAM; meas_cfg is NULL, or avg_mode, vbus_ct, or vsh_ct
 *               is outside its valid range.
 */
INA226_Status_t INA226_Prepare_Meas_Config(ina226_meas_config_t *meas_cfg, 
                                            INA226_Avg_Time_t avg_mode, 
                                            INA226_Conv_Time_t vbus_ct, 
                                            INA226_Conv_Time_t vsh_ct);

/** @} */

/**
 * @name Direct Configuration
 * @{
 */

/**
 * @brief Configure the device and start continuous measurements.
 *
 * @details Updates the operating mode to the selected continuous mode and, when meas_cfg
 *          is non-NULL, applies its averaging mode and bus/shunt conversion time settings
 *          in a single I2C write to the Configuration Register (0x00) without performing an
 *          I2C read. Passing NULL for meas_cfg preserves the previously configured
 *          measurement settings and updates only the operating mode.
 *
 *          On I2C success, any conversion currently in progress is aborted and continuous
 *          conversions begin under the new settings. On parameter or state errors, no I2C
 *          transaction is performed; on I2C failure, the handle's cached configuration
 *          state is left unchanged.
 *
 * @param sensor   Destination INA226 device handle. Must not be NULL.
 * @param meas_cfg Measurement configuration (averaging and conversion times) to apply, or NULL
 *                 to preserve the current measurement settings.
 * @param mode     Continuous operating mode to start:
 *                 INA226_CONTINUOUS_SHUNT_VOLTAGE (0x05),
 *                 INA226_CONTINUOUS_BUS_VOLTAGE (0x06), or
 *                 INA226_CONTINUOUS_BUS_AND_SHUNT_VOLTAGE (0x07).
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while writing to the configuration register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor is NULL, mode is not a valid continuous
 *               operating mode, or (when meas_cfg is non-NULL) any field in meas_cfg is
 *               outside its valid range.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Start_Continuous_Measurement(ina226_handle_t *sensor, const ina226_meas_config_t *meas_cfg, INA226_Mode_t mode);

/**
 * @brief Configure the device and trigger a single-shot measurement conversion.
 *
 * @details Updates the operating mode to the selected triggered mode and, when meas_cfg
 *          is non-NULL, applies its averaging mode and bus/shunt conversion time settings
 *          in a single I2C write to the Configuration Register (0x00) without performing an
 *          I2C read. Passing NULL for meas_cfg preserves the previously configured
 *          measurement settings and updates only the operating mode.
 *
 *          On I2C success, any conversion currently in progress is aborted and a single-shot
 *          conversion is started. On parameter or state errors, no I2C transaction is
 *          performed; on I2C failure, the handle's cached configuration state is left unchanged.
 *
 * @param sensor   Destination INA226 device handle. Must not be NULL.
 * @param meas_cfg Measurement configuration (averaging and conversion times) to apply, or NULL
 *                 to preserve the current measurement settings.
 * @param mode     Single-shot operating mode to trigger:
 *                 INA226_TRIGGERED_SHUNT_VOLTAGE (0x01),
 *                 INA226_TRIGGERED_BUS_VOLTAGE (0x02), or
 *                 INA226_TRIGGERED_BUS_AND_SHUNT_VOLTAGE (0x03).
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while writing to the configuration register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor is NULL, mode is not a valid triggered
 *               operating mode, or (when meas_cfg is non-NULL) any field in meas_cfg is
 *               outside its valid range.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Trigger_Measurement(ina226_handle_t *sensor, const ina226_meas_config_t *meas_cfg, INA226_Mode_t mode);

/**
 * @brief Update measurement settings while the device is in continuous or power-down mode.
 *
 * @details Applies the averaging mode and bus/shunt conversion time settings from meas_cfg
 *          while preserving the current operating mode, using a single I2C write to the
 *          Configuration Register (0x00) without performing an I2C read.
 *
 *          On I2C success, if the device is in continuous mode, any conversion currently in
 *          progress is aborted and conversions restart with the new settings (in power-down
 *          mode, no conversion is started). On parameter or state errors, no I2C transaction
 *          is performed; on I2C failure, the handle's cached configuration state is left unchanged.
 *
 * @note Measurement settings cannot be updated with this function while the device is in a
 *       triggered mode, because writing to the Configuration Register would start an
 *       unintended single-shot conversion. To change settings in triggered mode, pass the
 *       new configuration directly to INA226_Trigger_Measurement(), or call INA226_Power_Down()
 *       first if you do not want to start a conversion.
 *
 * @see INA226_Trigger_Measurement
 * @see INA226_Power_Down
 *
 * @param sensor   Destination INA226 device handle. Must not be NULL.
 * @param meas_cfg Measurement configuration (averaging and conversion times) to apply. Must not be NULL.
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while writing to the configuration register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor or meas_cfg is NULL, or any field in
 *               meas_cfg is outside its valid range.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init(),
 *               or the device is currently in a triggered operating mode.
 */
INA226_Status_t INA226_Configure_Measurement(ina226_handle_t *sensor, const ina226_meas_config_t *meas_cfg);

/**
 * @brief Set shunt voltage conversion time for destination INA226 device.
 *
 * @details Updates the shunt voltage conversion time while preserving all other
 *          configuration settings, using a single I2C write to the Configuration Register
 *          (0x00) without performing an I2C read. On I2C success, if the device is in
 *          continuous mode, any conversion in progress is aborted and conversions restart
 *          with the new setting (in power-down mode, no conversion is started). On parameter
 *          or state errors, no I2C transaction is performed; on I2C failure, the handle's
 *          cached configuration state is left unchanged.
 *
 * @note Calling this function while the device is in a triggered mode writes to the
 *       Configuration Register and starts a new single-shot conversion. To prevent
 *       unintended conversions in triggered mode, use INA226_Configure_Measurement() or
 *       call INA226_Power_Down() beforehand.
 *
 * @param sensor    Destination INA226 device handle. Must not be NULL.
 * @param conv_time Selected conversion time option (INA226_CT_140_US .. INA226_CT_8244_US).
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while writing to the configuration register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor is NULL, or conv_time is outside valid range.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Set_Shunt_Voltage_Conversion_Time(ina226_handle_t *sensor, INA226_Conv_Time_t conv_time);

/**
 * @brief Set bus voltage conversion time option for destination INA226 device.
 *
 * @details Updates the bus voltage conversion time while preserving all other
 *          configuration settings, using a single I2C write to the Configuration Register
 *          (0x00) without performing an I2C read. On I2C success, if the device is in
 *          continuous mode, any conversion in progress is aborted and conversions restart
 *          with the new setting (in power-down mode, no conversion is started). On parameter
 *          or state errors, no I2C transaction is performed; on I2C failure, the handle's
 *          cached configuration state is left unchanged.
 *
 * @note Calling this function while the device is in a triggered mode writes to the
 *       Configuration Register and starts a new single-shot conversion. To prevent
 *       unintended conversions in triggered mode, use INA226_Configure_Measurement() or
 *       call INA226_Power_Down() beforehand.
 *
 * @param sensor    Destination INA226 device handle. Must not be NULL.
 * @param conv_time Selected conversion time option (INA226_CT_140_US .. INA226_CT_8244_US).
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while writing to the configuration register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor is NULL, or conv_time is outside valid range.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Set_Bus_Voltage_Conversion_Time(ina226_handle_t *sensor, INA226_Conv_Time_t conv_time);

/**
 * @brief Set sample averaging mode for destination INA226 device.
 *
 * @details Updates the sample averaging mode while preserving all other configuration
 *          settings, using a single I2C write to the Configuration Register (0x00) without
 *          performing an I2C read. On I2C success, if the device is in continuous mode,
 *          any conversion in progress is aborted and conversions restart with the new
 *          setting (in power-down mode, no conversion is started). On parameter or state
 *          errors, no I2C transaction is performed; on I2C failure, the handle's cached
 *          configuration state is left unchanged.
 *
 * @note Calling this function while the device is in a triggered mode writes to the
 *       Configuration Register and starts a new single-shot conversion. To prevent
 *       unintended conversions in triggered mode, use INA226_Configure_Measurement() or
 *       call INA226_Power_Down() beforehand.
 *
 * @param sensor   Destination INA226 device handle. Must not be NULL.
 * @param avg_time Selected averaging mode option (INA226_AVG_1 .. INA226_AVG_1024).
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while writing to the configuration register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor is NULL, or avg_time is outside valid range.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Set_Averaging_Mode(ina226_handle_t *sensor, INA226_Avg_Time_t avg_time);

/** @} */

/** @} */ /* end of ina226_config */

/**
 * @defgroup ina226_calibration Calibration
 * @brief Compute and program the INA226 calibration register for current and power scaling.
 * @details Upfront error precedence follows INA226_Status_t (INA226_ERR_INVALID_PARAM,
 *          then INA226_ERR_INVALID_STATE), followed by derived CAL range/overflow validation
 *          and I2C transport (INA226_ERR_I2C).
 * @{
 */

/**
 * @brief Configure current and power measurement scaling by writing to the calibration register.
 *
 * @details Calculates the 15-bit calibration register value using Equation 1 from the datasheet
 *          (SBOS547A Sec. 7.5):
 *          CAL = 0.00512 / (Current_LSB [A] * Rshunt [Ω])
 *              = 5.12e9 / (current_lsb [µA] * r_shunt_uOhm [µΩ])
 *          using round-to-nearest integer arithmetic.
 *
 *          Because the Calibration Register only holds an integer in [1 .. 32767] (bit 15 is
 *          reserved), the device operates with the effective LSB:
 *          actual_Current_LSB = 0.00512 / (CAL * Rshunt).
 *          The driver back-calculates this effective LSB in unsigned Q16.16 fixed-point
 *          microamperes (sensor->current_lsb_q16_16_uA), compensating for CAL integer rounding
 *          without floating-point arithmetic.
 *
 * @note The calibration register is written over I2C before updating the handle. On any error,
 *       sensor->current_lsb_q16_16_uA is left unchanged.
 *
 * @param sensor      Destination INA226 device handle initialized with INA226_Init().
 * @param current_lsb Desired Current_LSB in microamperes [µA] (must be non-zero).
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while writing the calibration register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor is NULL, current_lsb is 0, or calculated CAL
 *               is outside [1 .. 32767].
 *         - 3 : INA226_ERR_MATH_OVERFLOW; Back-calculated actual Current_LSB is >= 65536 µA
 *               (i.e. CAL * r_shunt_uOhm <= 78125) and cannot fit in Q16.16 uint32_t.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Calibrate(ina226_handle_t *sensor, uint32_t current_lsb);

/** @} */ /* end of ina226_calibration */

/**
 * @defgroup ina226_measurements Measurements
 * @brief Read measured current, bus/shunt voltage, and power.
 * @details Error precedence follows INA226_Status_t: parameter validation
 *          (INA226_ERR_INVALID_PARAM), then handle state (INA226_ERR_INVALID_STATE),
 *          then I2C transport (INA226_ERR_I2C) and math overflow (INA226_ERR_MATH_OVERFLOW).
 * @{
 */

/**
 * @brief Read measured current from destination INA226 device.
 *
 * @note Scales the signed 16-bit Current Register using `sensor->current_lsb_q16_16_uA` with
 *       round-to-nearest arithmetic. When the handle is uncalibrated (`current_lsb_q16_16_uA == 0`),
 *       this function still reads the register and returns INA226_OK with `*current` set to 0,
 *       matching hardware behavior when CAL = 0.
 *
 * @param sensor  Destination INA226 device handle.
 * @param current Pointer to store the measured current in microamperes [µA].
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while reading the current register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor or current is NULL.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Read_Current(const ina226_handle_t *sensor, int32_t *current);

/**
 * @brief Read measured shunt voltage from destination INA226 device.
 *
 * @param sensor  Destination INA226 device handle.
 * @param voltage Pointer to store the measured shunt voltage in microvolts [µV].
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while reading the shunt voltage register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor or voltage is NULL.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Read_Shunt_Voltage(const ina226_handle_t *sensor, int32_t *voltage);

/**
 * @brief Read measured bus voltage from destination INA226 device.
 *
 * @param sensor  Destination INA226 device handle.
 * @param voltage Pointer to store the measured bus voltage in microvolts [µV].
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while reading the bus voltage register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor or voltage is NULL.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Read_Bus_Voltage(const ina226_handle_t *sensor, uint32_t *voltage);

/**
 * @brief Read measured power from destination INA226 device.
 *
 * @note Scales the unsigned 16-bit Power Register using `Power_LSB = 25 * Current_LSB` derived
 *       from `sensor->current_lsb_q16_16_uA` with round-to-nearest arithmetic. When the handle is
 *       uncalibrated (`current_lsb_q16_16_uA == 0`), this function still reads the register and
 *       returns INA226_OK with `*power` set to 0, matching hardware behavior when CAL = 0.
 *
 * @param sensor Destination INA226 device handle.
 * @param power  Pointer to store the measured power in microwatts [µW].
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while reading the power register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor or power is NULL.
 *         - 3 : INA226_ERR_MATH_OVERFLOW; Scaled power exceeds 32-bit unsigned range.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Read_Power(const ina226_handle_t *sensor, uint32_t *power);

/** @} */ /* end of ina226_measurements */

/**
 * @defgroup ina226_alert Alert Management
 * @brief Configure alert pin functions, limits, latch mode, and read alert status flags.
 * @details Upfront error precedence follows INA226_Status_t: parameter validation
 *          (INA226_ERR_INVALID_PARAM), then handle state (INA226_ERR_INVALID_STATE),
 *          then I2C transport (INA226_ERR_I2C). Alert-mode-dependent checks in
 *          INA226_Set_Alert_Limit() are evaluated after reading the active alert function.
 * @{
 */

/**
 * @brief Configure alert pin function for destination INA226 device.
 *
 * @param sensor     Destination INA226 device handle.
 * @param alert_func Selected alert function option macro (e.g. INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT).
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while updating the mask/enable register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor is NULL, or alert_func combination is invalid.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Set_Alert_Pin_Function(const ina226_handle_t *sensor, INA226_Alert_Func_t alert_func);

/**
 * @brief Get currently configured alert pin function from destination INA226 device.
 *
 * @param sensor     Destination INA226 device handle.
 * @param alert_func Pointer to store the configured alert function.
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while reading the mask/enable register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor or alert_func is NULL.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Get_Alert_Pin_Function(const ina226_handle_t *sensor, INA226_Alert_Func_t *alert_func);

/**
 * @brief Set alert limit value for destination INA226 device.
 *
 * @note The physical unit of limit_value depends on the currently configured alert function:
 *       - Shunt Voltage Over/Under Limit : limit_value in microvolts  [µV]
 *       - Bus Voltage Over/Under Limit   : limit_value in microvolts  [µV]
 *       - Power Over Limit               : limit_value in microwatts  [µW]
 *
 * @note For Power Over Limit, the conversion uses the handle's calibrated Q16.16 Current_LSB
 *       (Power_LSB = 25 * Current_LSB), so INA226_Calibrate() must be called beforehand.
 *
 * @param sensor      Destination INA226 device handle.
 * @param limit_value Alert limit value in µV for shunt and bus voltage alerts, or in µW for power alerts.
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while reading/writing alert registers.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor is NULL, or limit_value is negative for a
 *               bus voltage or power alert.
 *         - 3 : INA226_ERR_MATH_OVERFLOW; Converted register value exceeds representable range.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init(),
 *               no limit-based alert function is configured (e.g. Conversion Ready), or a power
 *               alert is configured while the handle is uncalibrated (current_lsb_q16_16_uA == 0).
 */
INA226_Status_t INA226_Set_Alert_Limit(const ina226_handle_t *sensor, int32_t limit_value);

/**
 * @brief Read the AFF and CVRF flags from the Mask/Enable register of destination INA226 device.
 *
 * @note This function reads the flags, not the state of the ALERT pin. The device sets CVRF
 *       after every conversion, even when Conversion Ready is not the selected alert function,
 *       so the result can report a ready conversion while the pin is not asserted.
 *
 * @note Reading this status queries the Mask/Enable register, which hardware-clears
 *       the Alert Function Flag (AFF) in latch mode and the Conversion Ready Flag (CVRF).
 *
 * @param sensor       Destination INA226 device handle.
 * @param alert_status Pointer to store the AFF and CVRF flags.
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while reading the mask/enable register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor or alert_status is NULL.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Get_Alert_Status(const ina226_handle_t *sensor, INA226_Alert_Status_t *alert_status);

/**
 * @brief Set alert latch mode for destination INA226 device.
 *
 * @param sensor Destination INA226 device handle.
 * @param latch  Selected alert latch mode (INA226_ALERT_LATCH_TRANSPARENT or INA226_ALERT_LATCH_ENABLE).
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while updating the mask/enable register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor is NULL, or latch is not a valid latch option.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Set_Alert_Latch(const ina226_handle_t *sensor, INA226_Alert_Latch_t latch);

/** @} */ /* end of ina226_alert */

/**
 * @defgroup ina226_device_id Device Identification
 * @brief Read manufacturer and die identification registers from the INA226 device.
 * @details Error precedence follows INA226_Status_t: parameter validation
 *          (INA226_ERR_INVALID_PARAM), then handle state (INA226_ERR_INVALID_STATE),
 *          then I2C transport (INA226_ERR_I2C).
 * @{
 */

/**
 * @brief Read the Manufacturer ID from destination INA226 device.
 *
 * @param sensor     Destination INA226 device handle.
 * @param out_mfg_id Pointer to store the Manufacturer ID (expected value: 0x5449, "TI").
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while reading the register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor or out_mfg_id is NULL.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Read_Manufacturer_ID(const ina226_handle_t *sensor, uint16_t *out_mfg_id);

/**
 * @brief Read the Die ID and revision from destination INA226 device.
 *
 * @param sensor     Destination INA226 device handle.
 * @param out_die_id Pointer to store the Die ID (expected value: 0x2260).
 * @return INA226_Status_t
 *         - 0 : INA226_OK; Success.
 *         - 1 : INA226_ERR_I2C; I2C communication error while reading the register.
 *         - 2 : INA226_ERR_INVALID_PARAM; sensor or out_die_id is NULL.
 *         - 4 : INA226_ERR_INVALID_STATE; Handle has not been initialized with INA226_Init().
 */
INA226_Status_t INA226_Read_Die_ID(const ina226_handle_t *sensor, uint16_t *out_die_id);

/** @} */ /* end of ina226_device_id */

#ifdef __cplusplus
}
#endif

#endif /* INA226_H_ */
