/**
 * @file    drv_i2c.c
 * @brief   I2C 外设驱动（PSoC4）
 *
 * @author  zc_team
 * @date    2026-07-19
 * @version v1.0
 *
 * 使用 Infineon PSoC4 PDL API 实现 zc_i2c_api.h 接口。
 * PSoC4 通过 SCB（Serial Communication Block）实现 I2C，
 * 典型支持 SCB0 ~ SCB1。
 */

#include "cy_pdl.h"
#include "cy_device.h"
#include "zc_i2c_api.h"
#include <string.h>

#ifdef BSP_USING_I2C

/*======================== 私有常量 ================================*/

/** @brief I2C（SCB）实例数量 */
#define I2C_INST_MAX  2

/** @brief I2C 时钟相位（Master 模式）*/
#define I2C_LOW_PHASE_DEFAULT   8U
#define I2C_HIGH_PHASE_DEFAULT  8U

/*======================== 私有变量 ================================*/

/** @brief SCB 外设基址映射 */
static CySCB_Type * const s_scb_map[] = {
    SCB0, SCB1,
};

/** @brief 各实例上下文 */
static cy_stc_scb_i2c_context_t s_i2c_ctx[I2C_INST_MAX];

/** @brief 初始化标志 */
static uint8_t s_i2c_inited = 0U;

/*======================== 接口实现 ================================*/

/**
 * @brief   初始化 I2C 外设（Master 模式）
 *
 * @param   cfg   I2C 配置（id 从 1 开始，speed 指定标准/快速模式）
 * @return  0=成功，-1=失败
 */
int zc_i2c_init(const zc_i2c_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->id < 1) || (cfg->id > I2C_INST_MAX)) {
        return -1;
    }

    CySCB_Type *base = s_scb_map[cfg->id - 1];
    cy_stc_scb_i2c_config_t i2c_cfg;

    memset(&i2c_cfg, 0, sizeof(i2c_cfg));

    i2c_cfg.isMaster        = true;
    i2c_cfg.enableWakeFromSleep = false;
    i2c_cfg.enableDigitalFilter  = false;
    i2c_cfg.acceptAddrInFifo     = false;
    i2c_cfg.ackGeneralAddr       = false;
    i2c_cfg.lowPhaseDutyCycle    = I2C_LOW_PHASE_DEFAULT;
    i2c_cfg.highPhaseDutyCycle   = I2C_HIGH_PHASE_DEFAULT;

    memset(&s_i2c_ctx[cfg->id - 1], 0, sizeof(s_i2c_ctx[cfg->id - 1]));

    if (Cy_SCB_I2C_Init(base, &i2c_cfg, &s_i2c_ctx[cfg->id - 1])
        != CY_SCB_I2C_SUCCESS) {
        return -1;
    }

    Cy_SCB_I2C_Enable(base);

    s_i2c_inited |= (uint8_t)(1U << (cfg->id - 1));
    return 0;
}

/**
 * @brief   反初始化 I2C 外设
 *
 * @param   id   I2C 实例编号
 * @return  0=成功，-1=失败
 */
int zc_i2c_deinit(uint8_t id)
{
    if ((id < 1) || (id > I2C_INST_MAX)) {
        return -1;
    }

    Cy_SCB_I2C_Disable(s_scb_map[id - 1], &s_i2c_ctx[id - 1]);
    Cy_SCB_I2C_DeInit(s_scb_map[id - 1]);

    s_i2c_inited &= (uint8_t)~(1U << (id - 1));
    return 0;
}

/**
 * @brief   向从设备写数据
 *
 * @param   id          I2C 实例编号
 * @param   dev_addr    从设备地址（7bit 左对齐）
 * @param   reg_addr    寄存器地址
 * @param   data        数据缓冲区
 * @param   len         数据长度
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=成功，-1=失败
 */
int zc_i2c_write_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                     const uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > I2C_INST_MAX) || (data == NULL) || (len == 0)) {
        return -1;
    }

    CySCB_Type *base = s_scb_map[id - 1];
    uint8_t *xfer_buf = NULL;
    uint32_t total_len = (uint32_t)len + 1U; /* reg_addr + data */
    uint32_t idx;

    xfer_buf = (uint8_t *)malloc(total_len);
    if (xfer_buf == NULL) {
        return -1;
    }

    xfer_buf[0] = reg_addr;
    for (idx = 0; idx < (uint32_t)len; idx++) {
        xfer_buf[idx + 1U] = data[idx];
    }

    cy_stc_scb_i2c_master_xfer_config_t xfer;
    xfer.slaveAddress = dev_addr;
    xfer.buffer       = xfer_buf;
    xfer.bufferSize   = total_len;
    xfer.xferPending  = false;

    cy_en_scb_i2c_status_t ret = Cy_SCB_I2C_MasterWrite(base, &xfer,
                                                         &s_i2c_ctx[id - 1]);
    free(xfer_buf);

    return (ret == CY_SCB_I2C_SUCCESS) ? 0 : -1;
}

/**
 * @brief   从从设备读数据
 *
 * @param   id          I2C 实例编号
 * @param   dev_addr    从设备地址（7bit 左对齐）
 * @param   reg_addr    寄存器地址
 * @param   data        接收缓冲区
 * @param   len         数据长度
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=成功，-1=失败
 */
int zc_i2c_read_reg(uint8_t id, uint8_t dev_addr, uint8_t reg_addr,
                    uint8_t *data, uint16_t len, uint32_t timeout_ms)
{
    if ((id < 1) || (id > I2C_INST_MAX) || (data == NULL) || (len == 0)) {
        return -1;
    }

    CySCB_Type *base = s_scb_map[id - 1];

    /* 先写寄存器地址 */
    cy_stc_scb_i2c_master_xfer_config_t xfer_write;
    xfer_write.slaveAddress = dev_addr;
    xfer_write.buffer       = &reg_addr;
    xfer_write.bufferSize   = 1U;
    xfer_write.xferPending  = true;  /* send restart instead of stop */

    if (Cy_SCB_I2C_MasterWrite(base, &xfer_write, &s_i2c_ctx[id - 1])
        != CY_SCB_I2C_SUCCESS) {
        return -1;
    }

    /* 再读数据 */
    cy_stc_scb_i2c_master_xfer_config_t xfer_read;
    xfer_read.slaveAddress = dev_addr;
    xfer_read.buffer       = data;
    xfer_read.bufferSize   = (uint32_t)len;
    xfer_read.xferPending  = false;

    if (Cy_SCB_I2C_MasterRead(base, &xfer_read, &s_i2c_ctx[id - 1])
        != CY_SCB_I2C_SUCCESS) {
        return -1;
    }

    return 0;
}

/**
 * @brief   I2C 总线探测 — 检测指定地址是否有设备响应
 *
 * @param   id          I2C 实例编号
 * @param   dev_addr    从设备地址（7bit 左对齐）
 * @param   timeout_ms  超时时间（毫秒）
 * @return  0=设备存在，-1=设备不存在或总线错误
 */
int zc_i2c_probe(uint8_t id, uint8_t dev_addr, uint32_t timeout_ms)
{
    uint8_t dummy = 0;
    int ret = zc_i2c_read_reg(id, dev_addr, 0, &dummy, 1, timeout_ms);
    return (ret == 0) ? 0 : -1;
}

#endif /* BSP_USING_I2C */
