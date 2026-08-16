#include "zc_i2c_api.h"
#include "tm4c12x_hal_conf.h"
#include <string.h>

#ifdef BSP_USING_I2C

#define I2C_INST_MAX  4

/* TM4C12x I2C 基址映射表 */
static uint32_t const s_inst_map[] = {
    I2C0_BASE,
    I2C1_BASE,
    I2C2_BASE,
    I2C3_BASE,
};

static void i2c_clk_enable(uint8_t id)
{
    switch (id) {
    case 1: SysCtlPeripheralEnable(SYSCTL_PERIPH_I2C0); break;
    case 2: SysCtlPeripheralEnable(SYSCTL_PERIPH_I2C1); break;
    case 3: SysCtlPeripheralEnable(SYSCTL_PERIPH_I2C2); break;
    case 4: SysCtlPeripheralEnable(SYSCTL_PERIPH_I2C3); break;
    default: break;
    }
}

static const uint32_t s_speed_map[] = {
    100000,   /* ZC_I2C_SPEED_STANDARD: 100 kHz */
    400000,   /* ZC_I2C_SPEED_FAST:     400 kHz */
    1000000,  /* ZC_I2C_SPEED_FAST_PLUS: 1 MHz */
};

int zc_i2c_init(const zc_i2c_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > I2C_INST_MAX) return -1;

    i2c_clk_enable(cfg->id);

    uint32_t ui32Base = s_inst_map[cfg->id - 1];

    /* 初始化 I2C 主机模式 */
    I2CMasterInitExpClk(ui32Base, SysCtlClockGet(), s_speed_map[cfg->speed]);

    /* 使能 I2C */
    I2CMasterEnable(ui32Base);

    return 0;
}

int zc_i2c_deinit(uint8_t id)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;

    uint32_t ui32Base = s_inst_map[id - 1];
    I2CMasterDisable(ui32Base);
    return 0;
}

int zc_i2c_write_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                     const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > I2C_INST_MAX || !data) return -1;

    uint32_t ui32Base = s_inst_map[id - 1];
    uint32_t tick_start = 0;
    uint32_t tick_now  = 0;

    if (timeout_ms != 0xFFFFFFFF) {
        tick_start = SysTickValueGet();
    }

    /* 设置从机地址（写操作）*/
    I2CMasterSlaveAddrSet(ui32Base, dev_addr, false);

    /* 发送寄存器地址 */
    I2CMasterDataPut(ui32Base, reg_addr);
    I2CMasterControl(ui32Base, I2C_MASTER_CMD_BURST_SEND_START);

    /* 等待操作完成 */
    while (I2CMasterBusy(ui32Base)) {
        if (timeout_ms != 0xFFFFFFFF) {
            tick_now = SysTickValueGet();
            if ((tick_now - tick_start) > timeout_ms) return -1;
        }
    }

    /* 发送数据 */
    for (uint16_t i = 0; i < len; i++) {
        I2CMasterDataPut(ui32Base, data[i]);

        if (i == (len - 1)) {
            I2CMasterControl(ui32Base, I2C_MASTER_CMD_BURST_SEND_FINISH);
        } else {
            I2CMasterControl(ui32Base, I2C_MASTER_CMD_BURST_SEND_CONT);
        }

        while (I2CMasterBusy(ui32Base)) {
            if (timeout_ms != 0xFFFFFFFF) {
                tick_now = SysTickValueGet();
                if ((tick_now - tick_start) > timeout_ms) return -1;
            }
        }
    }

    return 0;
}

int zc_i2c_read_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                    uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > I2C_INST_MAX || !data) return -1;

    uint32_t ui32Base = s_inst_map[id - 1];
    uint32_t tick_start = 0;
    uint32_t tick_now  = 0;

    if (timeout_ms != 0xFFFFFFFF) {
        tick_start = SysTickValueGet();
    }

    /* 设置从机地址（写操作，发送寄存器地址）*/
    I2CMasterSlaveAddrSet(ui32Base, dev_addr, false);

    /* 发送寄存器地址 */
    I2CMasterDataPut(ui32Base, reg_addr);
    I2CMasterControl(ui32Base, I2C_MASTER_CMD_BURST_SEND_START);

    while (I2CMasterBusy(ui32Base)) {
        if (timeout_ms != 0xFFFFFFFF) {
            tick_now = SysTickValueGet();
            if ((tick_now - tick_start) > timeout_ms) return -1;
        }
    }

    /* 设置从机地址（读操作）*/
    I2CMasterSlaveAddrSet(ui32Base, dev_addr, true);

    /* 读取数据 */
    for (uint16_t i = 0; i < len; i++) {
        if (i == 0) {
            I2CMasterControl(ui32Base, I2C_MASTER_CMD_BURST_RECEIVE_START);
        } else if (i == (len - 1)) {
            I2CMasterControl(ui32Base, I2C_MASTER_CMD_BURST_RECEIVE_FINISH);
        } else {
            I2CMasterControl(ui32Base, I2C_MASTER_CMD_BURST_RECEIVE_CONT);
        }

        while (I2CMasterBusy(ui32Base)) {
            if (timeout_ms != 0xFFFFFFFF) {
                tick_now = SysTickValueGet();
                if ((tick_now - tick_start) > timeout_ms) return -1;
            }
        }

        data[i] = (uint8_t)I2CMasterDataGet(ui32Base);
    }

    return 0;
}

int zc_i2c_probe(uint8_t id, uint8_t dev_addr, uint32_t timeout_ms)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;

    uint32_t ui32Base = s_inst_map[id - 1];
    uint32_t tick_start = 0;
    uint32_t tick_now  = 0;

    if (timeout_ms != 0xFFFFFFFF) {
        tick_start = SysTickValueGet();
    }

    /* 设置从机地址（写操作）*/
    I2CMasterSlaveAddrSet(ui32Base, dev_addr, false);

    /* 发送单字节 START + STOP 检测 ACK */
    I2CMasterDataPut(ui32Base, 0);
    I2CMasterControl(ui32Base, I2C_MASTER_CMD_SINGLE_SEND);

    while (I2CMasterBusy(ui32Base)) {
        if (timeout_ms != 0xFFFFFFFF) {
            tick_now = SysTickValueGet();
            if ((tick_now - tick_start) > timeout_ms) return -1;
        }
    }

    /* 检查是否有 ACK 错误 */
    if (I2CMasterErr(ui32Base) == I2C_MASTER_ERR_NONE) {
        return 0;  /* 设备存在 */
    }

    return -1;  /* 设备无响应 */
}

#endif /* BSP_USING_I2C */
