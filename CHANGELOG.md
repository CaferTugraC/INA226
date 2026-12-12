# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).
While the major version is `0`, a minor release may contain breaking changes; they are always listed under **Changed** and marked **BREAKING**.

## [Unreleased]

### Added
- `ina226_config_t` structure for immutable per-device hardware and transport settings (`i2c_addr`, `r_shunt_uOhm`, `platform_i2c_handle`, `i2c_read`, and `i2c_write`), enabling `const`/flash storage and multiple INA226 devices on independent I²C buses.
- `ina226_meas_config_t` measurement configuration profile structure, compile-time initializer macros (`INA226_MEAS_CONFIG_INIT`, `INA226_MEAS_CONFIG_DEFAULT`), and runtime validator/builder `INA226_Prepare_Meas_Config`.
- Handle lifecycle and intent-explicit measurement/power control APIs: `INA226_Init`, `INA226_Power_Down`, `INA226_Start_Continuous_Measurement`, `INA226_Trigger_Measurement`, and `INA226_Configure_Measurement`.

### Changed
- **BREAKING (API / ABI):** Redesigned `ina226_handle_t` to hold a `const ina226_config_t *cfg` pointer and driver-managed `current_lsb_q16_16_uA` (unsigned Q16.16 fixed-point µA) and `configuration_shadow_reg` (16-bit shadow copy of the Configuration Register `0x00`) fields, replacing `ina226_i2c_addr`, `shunt_resistor_uOhm`, and `current_lsb_uA`.
- **BREAKING (API / behaviour):** All handle-taking public functions now require prior initialization via `INA226_Init(sensor, cfg)` (software-only, 0 I²C transactions, upfront validation of `cfg`, callbacks, and non-zero `r_shunt_uOhm`) and return `INA226_ERR_INVALID_STATE` on uninitialized handles. Callers no longer assign handle fields directly.
- **BREAKING (API):** Replaced the global `INA226_Platform_I2C_Read` and `INA226_Platform_I2C_Write` link-time hooks with per-device `i2c_read` and `i2c_write` function pointers and an opaque `platform_i2c_handle` in `ina226_config_t`.
- **BREAKING (API):** `INA226_Set_Averaging_Mode`, `INA226_Set_Bus_Voltage_Conversion_Time`, and `INA226_Set_Shunt_Voltage_Conversion_Time` now take a mutable `ina226_handle_t *` and update the Configuration Register via `configuration_shadow_reg` (0 I²C reads, 1 I²C write) instead of read-modify-write. Their triggered-mode behavior is documented via `@note` in `ina226.h`.
- **BREAKING (API):** `INA226_Calibrate` now takes a mutable `ina226_handle_t *` and a `uint32_t current_lsb` parameter in µA. It back-calculates the effective `Current_LSB` from the rounded 15-bit `CAL` register in Q16.16 fixed-point to remove calibration rounding error from current, power, and power-alert scaling, and returns `INA226_ERR_MATH_OVERFLOW` if the effective LSB reaches 65 536 µA (`CAL * r_shunt_uOhm <= 78 125`).
- **BREAKING (API):** `INA226_Reset` now takes a mutable `ina226_handle_t *` and resets `current_lsb_q16_16_uA` to `0` and `configuration_shadow_reg` to `0x4127` on I²C success while preserving `cfg`.
- **BREAKING (behaviour):** `INA226_Set_Alert_Limit` now returns `INA226_ERR_INVALID_STATE` when a power alert is configured on an uncalibrated handle (`current_lsb_q16_16_uA == 0`).
- **BREAKING (behaviour):** `INA226_Calibrate` now returns `INA226_ERR_INVALID_PARAM` when the calculated CAL value is above 32 767. Bit 15 of the Calibration Register is not part of the calibration value, so CAL values from 32 768 to 65 535 used to write bit 15 and set a different calibration than the one the driver computed. Choose a larger `current_lsb` or a larger shunt so that CAL fits in 15 bits ([#74]).
- Power LSB (`25 * Current_LSB`) is now derived dynamically in 64-bit arithmetic from `current_lsb_q16_16_uA` instead of being stored separately, allowing calibration with effective `Current_LSB` values up to `< 65 536 µA`.
- Eliminated 64-bit division libcalls (`__aeabi_uldivmod` / `__aeabi_ldivmod`) from `INA226_Calibrate` and `INA226_Set_Alert_Limit` using 32-bit remainder-carrying division and bounded shift-subtract loops.
- Standardized upfront error precedence across public APIs (`INA226_ERR_INVALID_PARAM` → `INA226_ERR_INVALID_STATE` → `INA226_ERR_I2C`) and organized `ina226.h` prototypes into Doxygen `@defgroup` sections.

### Fixed
- Prevented unintended single-shot conversions when reconfiguring measurement settings in triggered mode via `INA226_Configure_Measurement` (rejects triggered modes with `INA226_ERR_INVALID_STATE`) and atomic configuration-with-trigger in `INA226_Trigger_Measurement` ([#60]).
- `ina226.h` can now be included from C++. Its declarations are wrapped in `extern "C"` guards ([#75]).
- `INA226_Set_Alert_Limit` no longer divides by zero for a power alert on an uncalibrated handle (originally returned `INA226_ERR_INVALID_PARAM` in [#72]; updated to `INA226_ERR_INVALID_STATE` with the calibration redesign).
- `INA226_Set_Alert_Limit` no longer overflows `int32_t` for a bus voltage limit close to `INT32_MAX` ([#73], [#80]) or for extreme shunt voltage limits (`INT32_MIN` / `INT32_MAX`), returning `INA226_ERR_MATH_OVERFLOW` before scaling.
- Read-modify-write paths now validate `cfg->i2c_write != NULL` before reading registers, avoiding spurious I²C reads when the write callback is missing.

### Removed
- **BREAKING (API):** `INA226_Set_Operating_Mode` from `ina226.h` (replaced by `INA226_Start_Continuous_Measurement`, `INA226_Trigger_Measurement`, and `INA226_Power_Down`).
- Global `INA226_Platform_I2C_Read` and `INA226_Platform_I2C_Write` declarations from `ina226.h` (replaced by `ina226_config_t` callbacks).


## [0.3.0] - 2026-10-01

### Added
- Version macros `INA226_VERSION_MAJOR`, `INA226_VERSION_MINOR`, `INA226_VERSION_PATCH`, `INA226_VERSION` and `INA226_VERSION_STRING` in `ina226.h`.
- This changelog.
- GitHub Actions CI: host unit tests, `-Werror` builds with GCC and Clang, and cross builds for ARM Cortex-M0 and AVR ATmega328P with code size and stack usage reports.
  CI jobs have time limits, package downloads are retried, outdated runs are cancelled by newer pushes, and the ARM job installs only the compiler and builds freestanding.
- Doxygen documentation site using the doxygen-awesome-css theme, with `README.md` as the main page and the changelog as a separate page. CI fails on any Doxygen warning and publishes the site to GitHub Pages on every push to `main`.
- Unit tests for `INA226_Calibrate` ([#39]).
- `test` target, Unity submodule check and automatic `build/` directory creation in `tests/host/Makefile` ([#40]).
- On-target test placeholder `tests/test_target_ina226.c` (not yet implemented) ([#41]).
- Shorter alert function names ending in `_CVR` (for example `INA226_ALERT_FUNC_BUS_VOLTAGE_OVER_LIMIT_CVR`) ([#41]).
- Doxygen documentation for every public macro, the `ina226_handle_t` fields and the internal register definitions ([#43]).

### Changed
- **BREAKING (ABI):** `ina226_handle_t::shunt_resistor_uOhm` is now `uint32_t` instead of `uint16_t`, so the handle grows from 8 to 12 bytes. Rebuild all code that uses the handle ([#39]).
- **BREAKING (layout):** The public header moved from `inc/ina226.h` to `src/ina226.h`, and the driver now includes it as `"ina226.h"`. Update your include paths ([#38]).
- Internal register definitions moved to `src/ina226_regs.h`. This file must be added to your project together with `ina226.c` ([#41]).
- `INA226_Calibrate` now takes a `const ina226_handle_t *` ([#41]).
- **BREAKING (behaviour):** `INA226_Set_Alert_Limit` now returns `INA226_ERR_INVALID_PARAM` instead of `INA226_ERR_MATH_OVERFLOW` when a negative limit is given for a bus voltage or power alert. A negative limit is an invalid argument for these alerts, not an overflow.
- Host tests are built with `-std=c99 -pedantic` ([#40]).
- README rewritten as a getting-started guide: installation with all three source files, porting examples, handle and address reference, measured code size and stack usage, usage notes and an API overview that links to the Doxygen site. Detailed API reference moved to the documentation site.

### Deprecated
- The `INA226_ALERT_FUNC_*_CON_READY_CVR` names. They remain as aliases of the new `_CVR` names and will be removed in a future release ([#41]).

### Fixed
- Shunt resistances above 65 535 µΩ, such as the common 0.1 Ω (R100) shunt, were silently truncated and gave a wrong calibration value ([#39]).
- The exhaustive alert function test now also covers `0xFFFF` ([#40]).
- `-Wconversion` warnings in `INA226_Set_Alert_Pin_Function` and `INA226_Set_Alert_Limit` ([#41]).
- Doxygen comments referring to the non-existent `cal_reg_value` parameter, and copy-paste errors in the ID function comments ([#43]).
- Author name spelling in file headers and the README ([#44]).
- `INA226_Read_Reg` could overflow a 16-bit `int` when shifting the register MSB (undefined behaviour on AVR and other 16-bit targets).

### Removed
- The `inc/` directory ([#38]).

## [0.2.0] - 2026-08-10

First versioned state of the driver.

### Added
- Bus voltage, shunt voltage, current and power readings in µV, µA and µW, using integer arithmetic only.
- Calibration register computation from shunt resistance and current LSB.
- Configuration of conversion times, averaging and operating mode.
- Alert system: alert function selection and readback, alert limit in physical units, alert status, latch mode ([#29]).
- `INA226_Read_Manufacturer_ID` and `INA226_Read_Die_ID` ([#32]).
- Host unit test suite based on Unity with a mocked register map.
- README ([#31]).

### Fixed
- Doxygen parameter names ([#36]).

[#29]: https://github.com/CaferTugraC/INA226/pull/29
[#31]: https://github.com/CaferTugraC/INA226/pull/31
[#32]: https://github.com/CaferTugraC/INA226/pull/32
[#36]: https://github.com/CaferTugraC/INA226/pull/36
[#38]: https://github.com/CaferTugraC/INA226/pull/38
[#39]: https://github.com/CaferTugraC/INA226/pull/39
[#40]: https://github.com/CaferTugraC/INA226/pull/40
[#41]: https://github.com/CaferTugraC/INA226/pull/41
[#43]: https://github.com/CaferTugraC/INA226/pull/43
[#44]: https://github.com/CaferTugraC/INA226/pull/44
[#60]: https://github.com/CaferTugraC/INA226/issues/60
[#72]: https://github.com/CaferTugraC/INA226/pull/72
[#73]: https://github.com/CaferTugraC/INA226/pull/73
[#74]: https://github.com/CaferTugraC/INA226/pull/74
[#75]: https://github.com/CaferTugraC/INA226/pull/75
[#80]: https://github.com/CaferTugraC/INA226/pull/80

