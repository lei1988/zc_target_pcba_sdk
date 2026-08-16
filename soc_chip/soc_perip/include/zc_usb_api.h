#ifndef __ZC_USB_API_H
#define __ZC_USB_API_H

#include <stdint.h>

typedef enum {
    ZC_USB_MODE_CDC_VCP = 0,   /* USB CDC 虚拟串口（最常用于与治具通信）*/
    ZC_USB_MODE_HID     = 1,   /* HID 设备 */
    ZC_USB_MODE_MSC     = 2,   /* 大容量存储 */
} zc_usb_mode_t;

typedef struct {
    uint8_t       id;     /* USB 实例（USB_OTG_FS=1, USB_OTG_HS=2）*/
    zc_usb_mode_t mode;
} zc_usb_cfg_t;

/* 由各芯片 drv/drv_usb.c 实现 */
int zc_usb_init(const zc_usb_cfg_t *cfg);
int zc_usb_deinit(uint8_t id);

/* CDC VCP 接口：发送/接收数据（供 zc_proto 物理层对接）*/
int zc_usb_cdc_send(uint8_t id, const uint8_t *buf, uint16_t len, uint32_t timeout_ms);
int zc_usb_cdc_recv(uint8_t id, uint8_t *buf, uint16_t len, uint32_t timeout_ms);
int zc_usb_cdc_recv_byte(uint8_t id, uint8_t *byte, uint32_t timeout_ms);

/* 连接状态 */
int zc_usb_is_connected(uint8_t id);

#endif /* __ZC_USB_API_H */
