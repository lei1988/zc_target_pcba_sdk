#include "zc_usb_api.h"
#include "stm32f3xx_hal.h"

#ifdef BSP_USING_USB

/*
 * USB CDC VCP 驱动
 *
 * 本文件实现底层 PCD 初始化和 CDC 数据收发。
 * 上层通过 zc_usb_cdc_send / zc_usb_cdc_recv 与 zc_proto 物理层对接。
 *
 * 依赖：
 *   - stm32f4xx_hal_pcd.c / stm32f4xx_ll_usb.c（由 SConscript 从 HAL 子仓库编入）
 *   - USB 中间件：建议使用 STM32 USB Device Library（usbd_cdc.c / usbd_core.c 等），
 *     作为独立子仓库或直接放在 user/usb_lib/ 目录下。
 *     本驱动仅做底层 PCD 硬件初始化，CDC 数据接口通过下面的环形缓冲对接。
 */

#include <string.h>
#include <stdint.h>

/* ---- 简单环形缓冲（用于 CDC 接收）---- */
#define CDC_RX_BUF_SIZE  512

typedef struct {
    uint8_t  buf[CDC_RX_BUF_SIZE];
    uint16_t head;
    uint16_t tail;
} ring_buf_t;

static ring_buf_t s_rx_buf;

static inline uint16_t ring_used(const ring_buf_t *r)
{
    return (uint16_t)((r->tail - r->head + CDC_RX_BUF_SIZE) % CDC_RX_BUF_SIZE);
}

static inline void ring_put(ring_buf_t *r, const uint8_t *data, uint16_t len)
{
    for (uint16_t i = 0; i < len; i++) {
        r->buf[r->tail] = data[i];
        r->tail = (uint16_t)((r->tail + 1) % CDC_RX_BUF_SIZE);
    }
}

static inline uint8_t ring_get_byte(ring_buf_t *r)
{
    uint8_t b = r->buf[r->head];
    r->head = (uint16_t)((r->head + 1) % CDC_RX_BUF_SIZE);
    return b;
}

/* ---- PCD 句柄 ---- */
static PCD_HandleTypeDef s_hpcd_fs;
static PCD_HandleTypeDef s_hpcd_hs;
static uint8_t           s_connected[2];   /* [0]=FS, [1]=HS */

/* USB CDC 上层发送回调（由 USB Device 中间件注册，此处提供弱引用供集成）*/
__attribute__((weak))
int usbd_cdc_transmit(uint8_t *buf, uint16_t len) { (void)buf; (void)len; return -1; }

/* USB Device 中间件接收数据后调用此函数送入环形缓冲 */
void zc_usb_cdc_receive_callback(const uint8_t *data, uint16_t len)
{
    ring_put(&s_rx_buf, data, len);
}

/* ---- 公共接口 ---- */

int zc_usb_init(const zc_usb_cfg_t *cfg)
{
    if (!cfg || cfg->id < 1 || cfg->id > 2) return -1;

    memset(&s_rx_buf, 0, sizeof(s_rx_buf));
    s_connected[cfg->id - 1] = 0;

    if (cfg->id == 1) {
        /* USB OTG FS */
        __HAL_RCC_USB_OTG_FS_CLK_ENABLE();
        memset(&s_hpcd_fs, 0, sizeof(s_hpcd_fs));
        s_hpcd_fs.Instance                     = USB_OTG_FS;
        s_hpcd_fs.Init.dev_endpoints            = 4;
        s_hpcd_fs.Init.speed                    = PCD_SPEED_FULL;
        s_hpcd_fs.Init.dma_enable               = DISABLE;
        s_hpcd_fs.Init.phy_itface               = PCD_PHY_EMBEDDED;
        s_hpcd_fs.Init.Sof_enable               = DISABLE;
        s_hpcd_fs.Init.low_power_enable         = DISABLE;
        s_hpcd_fs.Init.lpm_enable               = DISABLE;
        s_hpcd_fs.Init.vbus_sensing_enable       = DISABLE;
        s_hpcd_fs.Init.use_dedicated_ep1         = DISABLE;
        if (HAL_PCD_Init(&s_hpcd_fs) != HAL_OK) return -1;

        HAL_NVIC_SetPriority(OTG_FS_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(OTG_FS_IRQn);
        HAL_PCD_Start(&s_hpcd_fs);
    } else {
        /* USB OTG HS */
        __HAL_RCC_USB_OTG_HS_CLK_ENABLE();
        memset(&s_hpcd_hs, 0, sizeof(s_hpcd_hs));
        s_hpcd_hs.Instance                     = USB_OTG_HS;
        s_hpcd_hs.Init.dev_endpoints            = 6;
        s_hpcd_hs.Init.speed                    = PCD_SPEED_FULL;  /* HS 以 FS 速度运行（内部 PHY）*/
        s_hpcd_hs.Init.dma_enable               = DISABLE;
        s_hpcd_hs.Init.phy_itface               = PCD_PHY_EMBEDDED;
        s_hpcd_hs.Init.Sof_enable               = DISABLE;
        s_hpcd_hs.Init.low_power_enable         = DISABLE;
        s_hpcd_hs.Init.lpm_enable               = DISABLE;
        s_hpcd_hs.Init.vbus_sensing_enable       = DISABLE;
        s_hpcd_hs.Init.use_dedicated_ep1         = DISABLE;
        if (HAL_PCD_Init(&s_hpcd_hs) != HAL_OK) return -1;

        HAL_NVIC_SetPriority(OTG_HS_IRQn, 5, 0);
        HAL_NVIC_EnableIRQ(OTG_HS_IRQn);
        HAL_PCD_Start(&s_hpcd_hs);
    }
    s_connected[cfg->id - 1] = 1;
    return 0;
}

int zc_usb_deinit(uint8_t id)
{
    if (id < 1 || id > 2) return -1;
    if (id == 1) { HAL_PCD_Stop(&s_hpcd_fs); HAL_PCD_DeInit(&s_hpcd_fs); }
    else         { HAL_PCD_Stop(&s_hpcd_hs); HAL_PCD_DeInit(&s_hpcd_hs); }
    s_connected[id - 1] = 0;
    return 0;
}

int zc_usb_is_connected(uint8_t id)
{
    if (id < 1 || id > 2) return 0;
    return s_connected[id - 1];
}

int zc_usb_cdc_send(uint8_t id, const uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    (void)id; (void)timeout_ms;
    if (!buf || len == 0) return -1;
    /* 调用 USB Device 中间件的发送接口（由用户在 usbd_cdc_if.c 中实现）*/
    return usbd_cdc_transmit((uint8_t *)buf, len);
}

int zc_usb_cdc_recv(uint8_t id, uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    if (!buf) return -1;
    uint32_t tick = HAL_GetTick();
    uint16_t cnt  = 0;
    while (cnt < len) {
        if (ring_used(&s_rx_buf) > 0) {
            buf[cnt++] = ring_get_byte(&s_rx_buf);
        } else if ((HAL_GetTick() - tick) >= timeout_ms) {
            break;
        }
    }
    return (cnt > 0) ? (int)cnt : -1;
}

int zc_usb_cdc_recv_byte(uint8_t id, uint8_t *byte, uint32_t timeout_ms)
{
    return zc_usb_cdc_recv(id, byte, 1, timeout_ms);
}

/* USB 中断处理 */
void OTG_FS_IRQHandler(void) { HAL_PCD_IRQHandler(&s_hpcd_fs); }
void OTG_HS_IRQHandler(void) { HAL_PCD_IRQHandler(&s_hpcd_hs); }

#endif /* BSP_USING_USB */
