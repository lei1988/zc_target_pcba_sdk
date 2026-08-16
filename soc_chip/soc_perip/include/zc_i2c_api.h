#ifndef __ZC_I2C_API_H
#define __ZC_I2C_API_H

#include <stdint.h>

typedef enum {
    ZC_I2C_SPEED_STANDARD = 0,   /* 100 kHz */
    ZC_I2C_SPEED_FAST     = 1,   /* 400 kHz */
    ZC_I2C_SPEED_FAST_PLUS= 2,   /* 1 MHz   */
} zc_i2c_speed_t;

typedef struct {
    uint8_t        id;          /* I2C 实例编号，从 1 开始（I2C1=1...）*/
    zc_i2c_speed_t speed;
} zc_i2c_cfg_t;

/* 由各芯片 drv/drv_i2c.c 实现 */
int zc_i2c_init(const zc_i2c_cfg_t *cfg);
int zc_i2c_deinit(uint8_t id);

/* 写寄存器：发送 dev_addr + reg_addr + data */
int zc_i2c_write_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                     const uint8_t *data, uint16_t len, uint32_t timeout_ms);

/* 读寄存器：先写 reg_addr，再读 len 字节 */
int zc_i2c_read_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                    uint8_t *data, uint16_t len, uint32_t timeout_ms);

/* 总线扫描：检测 addr 是否有设备响应，返回 0=存在 */
int zc_i2c_probe(uint8_t id, uint8_t dev_addr, uint32_t timeout_ms);

/*
 * 裸读写原语：不携带寄存器地址字节，用于操作码/裸数据协议的设备（如 BH1750）。
 * write_reg/read_reg 系列始终会先发送一个 reg_addr 字节，对这类设备会被误当作
 * 一条新指令，破坏协议；因此新增这两个函数，仅发送/接收原始字节。
 */

/* 裸写：START, dev_addr|W, data[0..len-1], STOP，不含寄存器地址字节 */
int zc_i2c_write(uint8_t id, uint8_t dev_addr, const uint8_t *data,
                 uint16_t len, uint32_t timeout_ms);

/* 裸读：START, dev_addr|R, 读取 len 字节, STOP，不含寄存器地址字节 */
int zc_i2c_read(uint8_t id, uint8_t dev_addr, uint8_t *data,
                uint16_t len, uint32_t timeout_ms);

#endif /* __ZC_I2C_API_H */
