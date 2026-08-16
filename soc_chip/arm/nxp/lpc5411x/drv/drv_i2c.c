#include "zc_i2c_api.h"
#include "fsl_i2c.h"
#include "fsl_clock.h"
#include "fsl_flexcomm.h"
#include "fsl_reset.h"
#include <string.h>

#ifdef BSP_USING_I2C

#define I2C_INST_MAX  10

static I2C_Type *s_i2c_base[I2C_INST_MAX];
static uint32_t  s_i2c_clk[I2C_INST_MAX];

static I2C_Type * const s_inst_map[] = {
    I2C0, I2C1, I2C2, I2C3, I2C4,
    I2C5, I2C6, I2C7, I2C8, I2C9
};

static void i2c_clk_enable(uint8_t id)
{
    switch (id) {
    case 1:  CLOCK_EnableClock(kCLOCK_FlexComm0); break;
    case 2:  CLOCK_EnableClock(kCLOCK_FlexComm1); break;
    case 3:  CLOCK_EnableClock(kCLOCK_FlexComm2); break;
    case 4:  CLOCK_EnableClock(kCLOCK_FlexComm3); break;
    case 5:  CLOCK_EnableClock(kCLOCK_FlexComm4); break;
    case 6:  CLOCK_EnableClock(kCLOCK_FlexComm5); break;
    case 7:  CLOCK_EnableClock(kCLOCK_FlexComm6); break;
    case 8:  CLOCK_EnableClock(kCLOCK_FlexComm7); break;
    case 9:  CLOCK_EnableClock(kCLOCK_FlexComm8); break;
    case 10: CLOCK_EnableClock(kCLOCK_FlexComm9); break;
    default: break;
    }
}

static const uint32_t s_speed_map[] = {
    100000,   /* ZC_I2C_SPEED_STANDARD: 100 kHz */
    400000,   /* ZC_I2C_SPEED_FAST:     400 kHz */
    1000000,  /* ZC_I2C_SPEED_FAST_PLUS: 1 MHz  */
};

int zc_i2c_init(const zc_i2c_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > I2C_INST_MAX) return -1;

    i2c_clk_enable(cfg->id);

    uint8_t idx = cfg->id - 1;
    s_i2c_base[idx] = s_inst_map[idx];

    FLEXCOMM_Init((void *)s_i2c_base[idx], FLEXCOMM_PERIPH_I2C);

    i2c_master_config_t i2c_cfg;
    I2C_MasterGetDefaultConfig(&i2c_cfg);

    i2c_cfg.baudRate_Bps = s_speed_map[cfg->speed];
    i2c_cfg.enableMaster = true;

    s_i2c_clk[idx] = CLOCK_GetFreq(kCLOCK_Fro12M);
    status_t st = I2C_MasterInit(s_i2c_base[idx], &i2c_cfg, s_i2c_clk[idx]);
    return (st == kStatus_Success) ? 0 : -1;
}

int zc_i2c_deinit(uint8_t id)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;
    I2C_MasterDeinit(s_i2c_base[id - 1]);
    return 0;
}

int zc_i2c_write_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                     const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;

    i2c_master_transfer_t xfer;
    memset(&xfer, 0, sizeof(xfer));

    xfer.slaveAddress   = dev_addr;
    xfer.direction      = kI2C_Write;
    xfer.subaddress     = reg_addr;
    xfer.subaddressSize = 1;
    xfer.data           = (uint8_t *)data;
    xfer.dataSize       = len;
    xfer.flags          = kI2C_TransferDefaultFlag;

    status_t st = I2C_MasterTransferBlocking(s_i2c_base[id - 1], &xfer);
    return (st == kStatus_Success) ? 0 : -1;
}

int zc_i2c_read_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                    uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;

    i2c_master_transfer_t xfer;
    memset(&xfer, 0, sizeof(xfer));

    xfer.slaveAddress   = dev_addr;
    xfer.direction      = kI2C_Read;
    xfer.subaddress     = reg_addr;
    xfer.subaddressSize = 1;
    xfer.data           = data;
    xfer.dataSize       = len;
    xfer.flags          = kI2C_TransferDefaultFlag;

    status_t st = I2C_MasterTransferBlocking(s_i2c_base[id - 1], &xfer);
    return (st == kStatus_Success) ? 0 : -1;
}

int zc_i2c_probe(uint8_t id, uint8_t dev_addr, uint32_t timeout_ms)
{
    if (id < 1 || id > I2C_INST_MAX) return -1;

    i2c_master_transfer_t xfer;
    memset(&xfer, 0, sizeof(xfer));

    xfer.slaveAddress   = dev_addr;
    xfer.direction      = kI2C_Write;
    xfer.subaddress     = 0;
    xfer.subaddressSize = 0;
    xfer.data           = NULL;
    xfer.dataSize       = 0;
    xfer.flags          = kI2C_TransferDefaultFlag;

    status_t st = I2C_MasterTransferBlocking(s_i2c_base[id - 1], &xfer);
    return (st == kStatus_Success) ? 0 : -1;
}

#endif /* BSP_USING_I2C */
