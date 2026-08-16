#include "zc_spi_api.h"
#include "tm4c12x_hal_conf.h"
#include <string.h>

#ifdef BSP_USING_SPI

#define SPI_INST_MAX  4

/* TM4C12x SSI 基址映射表 */
static uint32_t const s_inst_map[] = {
    SSI0_BASE,
    SSI1_BASE,
    SSI2_BASE,
    SSI3_BASE,
};

static void spi_clk_enable(uint8_t id)
{
    switch (id) {
    case 1: SysCtlPeripheralEnable(SYSCTL_PERIPH_SSI0); break;
    case 2: SysCtlPeripheralEnable(SYSCTL_PERIPH_SSI1); break;
    case 3: SysCtlPeripheralEnable(SYSCTL_PERIPH_SSI2); break;
    case 4: SysCtlPeripheralEnable(SYSCTL_PERIPH_SSI3); break;
    default: break;
    }
}

/* TM4C12x SSI 协议模式映射 */
static const uint32_t s_mode_map[] = {
    SSI_FRF_MOTO_MODE_0,   /* ZC_SPI_MODE_0: CPOL=0, CPHA=0 */
    SSI_FRF_MOTO_MODE_1,   /* ZC_SPI_MODE_1: CPOL=0, CPHA=1 */
    SSI_FRF_MOTO_MODE_2,   /* ZC_SPI_MODE_2: CPOL=1, CPHA=0 */
    SSI_FRF_MOTO_MODE_3,   /* ZC_SPI_MODE_3: CPOL=1, CPHA=1 */
};

static const uint32_t s_datasize_map[] = {
    8,   /* ZC_SPI_DATASIZE_8 */
    16,  /* ZC_SPI_DATASIZE_16 */
};

int zc_spi_init(const zc_spi_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > SPI_INST_MAX) return -1;

    spi_clk_enable(cfg->id);

    uint32_t ui32Base = s_inst_map[cfg->id - 1];

    /* 先禁用 SSI 以进行配置 */
    SSIDisable(ui32Base);

    /* 配置 SSI：主机模式、协议模式、数据位、时钟频率 */
    SSIConfigSetExpClk(ui32Base, SysCtlClockGet(),
                       s_mode_map[cfg->mode],
                       SSI_MODE_MASTER,
                       cfg->max_hz,
                       s_datasize_map[cfg->datasize]);

    /* 使能 SSI */
    SSIEnable(ui32Base);

    return 0;
}

int zc_spi_deinit(uint8_t id)
{
    if (id < 1 || id > SPI_INST_MAX) return -1;

    uint32_t ui32Base = s_inst_map[id - 1];
    SSIDisable(ui32Base);
    return 0;
}

int zc_spi_transfer(uint8_t id, const uint8_t *tx, uint8_t *rx, uint16_t len, uint32_t timeout_ms)
{
    if (id < 1 || id > SPI_INST_MAX) return -1;

    uint32_t ui32Base = s_inst_map[id - 1];
    uint32_t tick_start = 0;
    uint32_t tick_now  = 0;
    uint32_t ui32Data;

    if (timeout_ms != 0xFFFFFFFF) {
        tick_start = SysTickValueGet();
    }

    for (uint16_t i = 0; i < len; i++) {
        /* 等待发送 FIFO 不满 */
        while (SSIBusy(ui32Base)) {
            if (timeout_ms != 0xFFFFFFFF) {
                tick_now = SysTickValueGet();
                if ((tick_now - tick_start) > timeout_ms) return -1;
            }
        }

        /* 发送数据 */
        SSIDataPut(ui32Base, tx ? tx[i] : 0xFF);

        /* 等待接收 FIFO 非空 */
        while (SSIBusy(ui32Base)) {
            if (timeout_ms != 0xFFFFFFFF) {
                tick_now = SysTickValueGet();
                if ((tick_now - tick_start) > timeout_ms) return -1;
            }
        }

        /* 读取接收数据 */
        SSIDataGet(ui32Base, &ui32Data);
        if (rx) {
            rx[i] = (uint8_t)ui32Data;
        }
    }

    return 0;
}

int zc_spi_send(uint8_t id, const uint8_t *tx, uint16_t len, uint32_t timeout_ms)
{
    return zc_spi_transfer(id, tx, NULL, len, timeout_ms);
}

int zc_spi_recv(uint8_t id, uint8_t *rx, uint16_t len, uint32_t timeout_ms)
{
    return zc_spi_transfer(id, NULL, rx, len, timeout_ms);
}

#endif /* BSP_USING_SPI */
