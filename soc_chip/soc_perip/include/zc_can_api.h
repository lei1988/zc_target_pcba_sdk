#ifndef __ZC_CAN_API_H
#define __ZC_CAN_API_H

#include <stdint.h>

typedef enum {
    ZC_CAN_MODE_NORMAL     = 0,
    ZC_CAN_MODE_LOOPBACK   = 1,   /* 自发自收，测试用 */
    ZC_CAN_MODE_SILENT     = 2,
} zc_can_mode_t;

typedef struct {
    uint8_t        id;          /* CAN 实例（CAN1=1, CAN2=2）*/
    uint32_t       baudrate;    /* 波特率（bps），常用 125000/250000/500000/1000000 */
    zc_can_mode_t  mode;
} zc_can_cfg_t;

typedef struct {
    uint32_t id;          /* 帧 ID（标准帧 0~0x7FF，扩展帧 0~0x1FFFFFFF）*/
    uint8_t  ide;         /* 0=标准帧，1=扩展帧 */
    uint8_t  rtr;         /* 0=数据帧，1=远程帧 */
    uint8_t  dlc;         /* 数据长度（0~8）*/
    uint8_t  data[8];
} zc_can_frame_t;

/* 由各芯片 drv/drv_can.c 实现 */
int zc_can_init(const zc_can_cfg_t *cfg);
int zc_can_deinit(uint8_t id);
int zc_can_send(uint8_t id, const zc_can_frame_t *frame, uint32_t timeout_ms);
int zc_can_recv(uint8_t id, zc_can_frame_t *frame, uint32_t timeout_ms);

/* 过滤器：接收所有帧（掩码全 0）*/
int zc_can_filter_accept_all(uint8_t id);

#endif /* __ZC_CAN_API_H */
