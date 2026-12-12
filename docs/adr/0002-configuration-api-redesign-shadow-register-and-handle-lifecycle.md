# ADR-0002: Configuration API Redesign, Shadow Register, and Handle Lifecycle

## Status
Accepted

## Context
As reported in Issue #60, `INA226_Set_Averaging_Mode()`, `INA226_Set_Bus_Voltage_Conversion_Time()`, and `INA226_Set_Shunt_Voltage_Conversion_Time()` all call the shared `set_config_option()` static helper, which performs a read-modify-write (RMW) to the Configuration Register (`00h`). Because the INA226 hardware starts a new single-shot conversion and clears the Conversion Ready Flag (`CVRF`) on every write to `00h` while in triggered mode (INA226 Datasheet SBOS547A §7.3.1, p. 11; §7.6.7, p. 26), changing multiple settings in triggered mode triggers unintended conversions.

As a platform- and OS-independent driver, the INA226 driver must not initiate conversions unless explicitly requested. Triggered conversion control, low-power (Power-Down) management, and dynamic reconfiguration at runtime must be exposed through ergonomic, intent-explicit APIs.

Beyond Issue #60 itself, the existing configuration setters (`INA226_Set_Averaging_Mode()`, `INA226_Set_Bus_Voltage_Conversion_Time()`, `INA226_Set_Shunt_Voltage_Conversion_Time()`) and `INA226_Set_Operating_Mode()` did not express caller intent clearly enough for user-friendly usage. In addition, callers could not apply multiple configuration changes atomically, and dynamically updating a full configuration incurred two I²C transactions (read + write) per setter via RMW, wasting bus bandwidth and creating intermediate partially configured states.

## Decision

### Shadow Register and Handle Lifecycle (`INA226_Init`, `INA226_Reset`)
A shadow copy of the 16-bit Configuration Register (`00h`) is maintained in `ina226_handle_t` (`configuration_shadow_reg`). This shadow register stores **only** the last known committed Configuration Register state on the device. Whenever a function modifies a configuration field, it builds the new 16-bit register value from the handle's shadow register instead of reading over I²C, writes it to the device in a single I²C transaction, and updates `configuration_shadow_reg` only after the I²C write succeeds. On any I²C write failure, the handle state is left unchanged.

To provide a cohesive, ergonomic initialization entry point that protects handle integrity, `INA226_Init(ina226_handle_t *sensor, const ina226_config_t *cfg)` binds and validates the device's static hardware and I²C callback configuration (`ina226_config_t`) upfront. `INA226_Init()` is software-only (`0` I²C transactions): it sets `configuration_shadow_reg` to the hardware power-on reset (POR) default `0x4127` (SBOS547A §7.6, Table 4, p. 21) and clears `current_lsb_q16_16_uA` to `0`. Users still construct `ina226_config_t` themselves and pass it as a `const` pointer so that immutable board/bus parameters can reside in Flash (`.rodata`) without consuming RAM.

Because the upper 4 bits of every valid Configuration Register value remain constant (`D15:D12 = 0100b`, i.e. `0x4000`, with `RST = 0`; SBOS547A §7.6.1, Table 5, p. 22), they act as a zero-RAM initialization sentinel for zero-initialized (`{0}`) or static/global handles. To prevent undefined or unintended behavior on uninitialized handles, every handle-taking public function validates its input parameters first and then checks handle initialization, returning `INA226_ERR_INVALID_STATE` without mutating the handle when uninitialized (uniform error precedence: `INA226_ERR_INVALID_PARAM` → `INA226_ERR_INVALID_STATE` → `INA226_ERR_I2C`). When `INA226_Reset()` succeeds (setting bit 15 `RST`; SBOS547A §7.6.1, p. 22), it restores `configuration_shadow_reg` to the POR default `0x4127` and clears `current_lsb_q16_16_uA` to `0`.

### Measurement Configuration Profile (`ina226_meas_config_t`)
To allow applications to define reusable static or dynamic measurement profiles and reconfigure the device in a single write at runtime, `ina226_meas_config_t` bundles sample averaging mode (`avg_mode`) with bus and shunt conversion times (`vbus_ct`, `vsh_ct`; SBOS547A §7.6.1, Tables 6–8, pp. 22–23). Callers may statically initialize `const`-qualified profiles at compile time using `INA226_MEAS_CONFIG_INIT()` or `INA226_MEAS_CONFIG_DEFAULT`, or populate/update mutable profiles at runtime with range validation via `INA226_Prepare_Meas_Config()`. Because only `INA226_Prepare_Meas_Config()` validates fields at construction time, every public configuration function accepting `ina226_meas_config_t` validates all fields before writing over I²C, ensuring unvalidated profiles cannot corrupt the upper bits (`RST` / sentinel) of the Configuration Register.

### Intent-Explicit Mode and Measurement APIs
The generic `INA226_Set_Operating_Mode()` function is removed and replaced by intent-explicit functions separated by operating mode behavior (SBOS547A §7.6.1, Table 9, p. 23). Every configuration or mode transition completes atomically at the hardware/bus level in a single 16-bit I²C write, while dynamic profile selection remains the application's responsibility to keep the driver simple and predictable:

- **`INA226_Start_Continuous_Measurement()`:** Accepts only continuous operating modes; starts continuous conversions in a single I²C write using the supplied `meas_cfg` profile (or `NULL` to preserve the currently committed measurement settings).
- **`INA226_Trigger_Measurement()`:** Accepts only triggered (single-shot) operating modes; starts a single conversion at the exact moment requested using the supplied `meas_cfg` profile (or `NULL` to preserve current settings). Because measurement updates in triggered mode are tied to the next trigger call, unintended conversions cannot occur.
- **`INA226_Configure_Measurement()`:** Updates only the measurement settings (`meas_cfg`) without changing the operating mode. Allowed only in continuous or power-down modes; while the device is in any triggered mode, it returns `INA226_ERR_INVALID_STATE` without performing an I²C write, preventing unintended single-shot conversions.
- **`INA226_Power_Down()`:** Because the INA226 does not automatically enter sleep after a triggered conversion and remains at active quiescent current (`330 µA` typ / `420 µA` max), a dedicated intent-explicit function enters power-down mode (`0.5 µA` typ / `2 µA` max; `40 µs` full-recovery time) while preserving the current measurement settings (SBOS547A §6.5, p. 6; §7.3.1, p. 11).

Per hardware behavior, writing to the Configuration Register in an active measurement mode (continuous or triggered) halts any conversion in progress, restarts conversion with the new settings, and clears `CVRF` (SBOS547A §7.6.1, p. 22; §7.6.7, p. 26). In power-down mode, registers remain accessible without starting a conversion or clearing `CVRF` until an active mode is written (SBOS547A §7.3.1, p. 11; §7.6.7, p. 26).

### Updates to Legacy Single-Field Setters (`INA226_Set_*`)
The existing single-field configuration setters (`INA226_Set_Averaging_Mode()`, `INA226_Set_Bus_Voltage_Conversion_Time()`, `INA226_Set_Shunt_Voltage_Conversion_Time()`) no longer read from the device over I²C. Instead, they read the current state from `configuration_shadow_reg`, modify the target bitfield, issue a single I²C write, and update the shadow register only on success. To update the shadow register, these functions now take a mutable `ina226_handle_t *`, halving their I²C transaction cost.

These three functions retain direct-write behavior for single-field convenience and are not blocked in triggered mode; instead, the public header (`src/ina226.h`) explicitly documents via Doxygen `@note` comments that calling them in triggered mode initiates a new conversion. Callers seeking triggered-mode protection and atomic multi-field updates should use the profile-based functions (`INA226_Configure_Measurement()`, `INA226_Start_Continuous_Measurement()`, `INA226_Trigger_Measurement()`).

### Out of Scope and Deferred Items
Re-synchronization APIs (such as `Sync` / `Init_From_Device`) for cases where the host MCU resets while the INA226 stays powered are deferred to a future release. In such scenarios, the application should restore both handle and device to a known initial state via `INA226_Init()` followed by `INA226_Reset()`. RMW alert APIs operating on the `Mask/Enable` register (`06h`; SBOS547A §7.6.7, Table 15, pp. 25–26) are also outside the scope of this decision.

## Alternatives Considered

### 1. Temporary Power-Down Toggle During Configuration Writes
Temporarily switching to Power-Down mode, writing the updated setting, and restoring the previous mode was rejected: writing a triggered mode back to `MODE[2:0]` initiates a new single-shot conversion on the INA226 (SBOS547A §7.3.1, p. 11), while leaving the device in Power-Down silently alters its operating mode and adds extra I²C transactions.

### 2. Merging Only the Three Measurement Setters into One Function
Combining only `avg_mode`, `vbus_ct`, and `vsh_ct` into a single direct setter without mode separation was rejected because writing to `00h` while in triggered mode would still start one unintended conversion instead of three, failing to separate configuration from conversion triggering.

### 3. Staged `Prepare` / `Apply` Model Using a Single Handle Shadow Register *(Prototype Abandoned on Branch)*
During early development on this branch (`d6bd72b`, `fa284ea`, `6103f14`), a staged `Prepare` / `Apply` model was prototyped using `configuration_shadow_reg` and later replaced by the profile-based architecture in `739bf62`. In that prototype, `INA226_Prepare_*` functions accumulated pending field edits in RAM inside `configuration_shadow_reg`, while I²C-writing functions (`INA226_Apply_Configuration()`, `INA226_Trigger_Measurement()`, `INA226_Power_Down()`) committed the register to hardware.

**Reasons for rejection:**
- **Dual-role state ambiguity:** Overloading a single `configuration_shadow_reg` to represent both committed hardware state and uncommitted staged drafts created synchronization ambiguity.
- **Exception-heavy API and implicit flush:** Calling `Power_Down`, `Trigger_Measurement`, or `Set_*` before `Apply` silently flushed pending staged changes to hardware, making configuration state harder to reason about and track.
- **Persistent desync on I²C failure:** Because `Prepare_*` mutated `configuration_shadow_reg` in place, a failed I²C write left uncommitted draft values in the shadow register while the device retained its previous configuration, shifting failure-tracking burden onto the caller.

## Consequences

### Positive
- **Resolves Issue #60 with predictable conversion control:** Tying triggered-mode updates to `INA226_Trigger_Measurement()` and rejecting `INA226_Configure_Measurement()` in triggered mode with `INA226_ERR_INVALID_STATE` prevents unintended single-shot conversions.
- **Reduced I²C traffic and hardware-level atomicity:** All configuration and mode updates execute with **0 I²C reads / 1 I²C write** via the shadow register. Full initial or dynamic reconfiguration (3 measurement fields + mode) drops from **8 I²C transactions (4 RMWs) to 1 write**, and single-field `INA226_Set_*` updates drop from **2 transactions to 1 write**, eliminating intermediate partially configured states.
- **Cleaner, intent-explicit, and concurrency-friendly API:** Separating `Start_Continuous`, `Trigger`, `Configure`, and `Power_Down` clarifies intent, while `const` `ina226_meas_config_t` profiles can live in Flash and be reused freely. With no multi-step staged state inside the handle, implicit-flush bugs are eliminated and future RTOS/mutex locking can cleanly wrap individual public API calls.
- **Cohesive handle lifecycle and uniform error contract:** `INA226_Init()` enforces configuration validity at a single gate, all handle-taking APIs reject uninitialized handles with `INA226_ERR_INVALID_STATE`, and error precedence (`INVALID_PARAM` → `INVALID_STATE` → `I2C`) is uniform across the driver. Dependencies remain strictly `<stdint.h>` and `<stddef.h>` with zero heap and zero global/static state.

### Trade-offs and Constraints
- **External desynchronization on volatile registers:** Because INA226 registers are volatile (SBOS547A §7.5.4, p. 17), a sensor brown-out/POR ($V_{\text{POR}} = 2\text{ V}$; SBOS547A §6.5, p. 6), MCU warm reset, or external I²C master write can desynchronize hardware state from `configuration_shadow_reg` without automatic detection. Recovery is the application's responsibility via `INA226_Init()` + `INA226_Reset()` (or a full configuration write with `meas_cfg != NULL`).
- **Indeterminate stack handles:** The upper-nibble sentinel check (`D15:D12 = 0100b`) deterministically detects zero-initialized (`{0}`) and static/global handles, but cannot guarantee detection of uninitialized automatic (stack) variables containing arbitrary garbage without undefined behavior in C.
- **Application-owned profile selection and legacy setter caution:** Applications are responsible for selecting the appropriate `ina226_meas_config_t` profile across state transitions, and callers using the retained legacy `INA226_Set_*` functions must avoid calling them in triggered mode if unintended conversions must be prevented.
- **Modest Flash and handle RAM growth:** The shadow register field, new profile APIs, and uniform initialization checks increase handle RAM and driver object size slightly (quantified below).

### Memory, I²C Traffic, and API/ABI Impact
*(Measurements below compare the `dev` base commit `0397056` against branch commit `82e2d99` using `arm-none-eabi-gcc 14.2.1` with `-Os -ffreestanding`.)*

- **RAM (`0397056` → `82e2d99`):** Adding `uint16_t configuration_shadow_reg` grows `ina226_handle_t` by **+2 B** on 8-bit targets (AVR: `6 B → 8 B`) and **+4 B** on 32-bit targets due to 4-byte alignment padding (ARM Cortex-M: `8 B → 12 B`). `ina226_meas_config_t` is **3 B** and uses **0 B RAM** when declared `const` in Flash (`.rodata`). Global/static RAM (`.data` / `.bss`) remains **0 B**.
- **Flash and stack (`0397056` → `82e2d99`, `arm-none-eabi-gcc 14.2.1 -Os`, freestanding):**
  - Driver object `.text` size: `1428 B → 1956 B` (**+528 B**) on ARM Cortex-M3; `1748 B → 2328 B` (**+580 B**) on ARM Cortex-M0. Unused functions (e.g., legacy `INA226_Set_*` when using only profile APIs) can be dead-stripped by the linker via `--gc-sections`.
  - Maximum single-function stack frame is unchanged (**32 B** on Cortex-M3, **64 B** on Cortex-M0), and the libcall profile is preserved (**0** libcalls on Cortex-M3; **0** 64-bit division libcalls on Cortex-M0).
- **I²C traffic:** `INA226_Init()` performs **0** I²C operations; `INA226_Start_Continuous_Measurement()`, `INA226_Trigger_Measurement()`, `INA226_Configure_Measurement()`, `INA226_Power_Down()`, `INA226_Reset()`, and legacy `INA226_Set_*` each perform deterministic **0 reads / 1 write** on the success path.
- **Breaking API / ABI changes (`v0.4.0`):**
  - **ABI:** `ina226_handle_t` gains `uint16_t configuration_shadow_reg`; dependent code must be recompiled.
  - **Lifecycle:** All handle-taking public functions now require prior initialization via `INA226_Init(&handle, &cfg)` (otherwise returning `INA226_ERR_INVALID_STATE`); callers no longer assign `handle.cfg` directly.
  - **Removed / modified signatures:** `INA226_Set_Operating_Mode()` is removed (replaced by `INA226_Start_Continuous_Measurement()`, `INA226_Trigger_Measurement()`, and `INA226_Power_Down()`); `INA226_Set_Averaging_Mode()`, `INA226_Set_Bus_Voltage_Conversion_Time()`, and `INA226_Set_Shunt_Voltage_Conversion_Time()` now accept a mutable `ina226_handle_t *` instead of `const ina226_handle_t *`.

This decision is implemented as part of the configuration API redesign PR targeting `dev`.
