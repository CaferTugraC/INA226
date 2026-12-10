#ifndef MOCK_I2C_H_
#define MOCK_I2C_H_

#include "ina226.h"
#include <stdbool.h>
#include <stdint.h>

#define Q16_16_SHIFT          (16U)
#define Q16_16_FROM_INT(x)    ((uint32_t)(x) << Q16_16_SHIFT)

extern uint16_t mock_ina226_registers[256];
extern bool mock_i2c_write_fail;
extern bool mock_i2c_read_fail;
extern uint8_t mock_last_dev_addr;
extern uint64_t mock_i2c_write_count;
extern uint64_t mock_i2c_read_count;

uint8_t Mock_I2C_Write_Callback(void *platform_i2c_handle, uint8_t dev_addr, uint8_t reg_addr, const uint8_t *data, uint16_t len);
uint8_t Mock_I2C_Read_Callback(void *platform_i2c_handle, uint8_t dev_addr, uint8_t reg_addr, uint8_t *data, uint16_t len);

ina226_config_t Make_Mock_Config(uint8_t addr, uint32_t r_shunt_uOhm);
ina226_handle_t Make_Mock_Handle(const ina226_config_t *cfg);

void Mock_I2C_Set_Register(uint8_t reg_addr, uint16_t value);
void Mock_I2C_Reset(void);

#endif /* MOCK_I2C_H_ */
