#ifndef VOFA_H
#define VOFA_H

#include "board.h"
#include <stdbool.h>
#include <stdint.h>

// VOFA+ JustFloat 协议配置。
#ifndef VOFA_CHANNELS
#define VOFA_CHANNELS 6U
#endif

#ifndef VOFA_SCI_BASE
#define VOFA_SCI_BASE SCIB_BASE
#endif

#ifndef VOFA_BAUDRATE
#define VOFA_BAUDRATE 115200L
#endif

#ifndef VOFA_LSPCLK_HZ
#define VOFA_LSPCLK_HZ DEVICE_LSPCLK_FREQ
#endif

// 建议使用 2 的幂，实际可用容量为配置值减 1。
#ifndef VOFA_TX_BUFFER_SIZE
#define VOFA_TX_BUFFER_SIZE 128U
#endif

#ifndef VOFA_RX_BUFFER_SIZE
#define VOFA_RX_BUFFER_SIZE 128U
#endif

// RX1 保证短命令也能及时进入软件缓冲区；高吞吐场景可改为 RX4/RX8。
#ifndef VOFA_RX_FIFO_LEVEL
#define VOFA_RX_FIFO_LEVEL SCI_FIFO_RX1
#endif

// 默认使用 SCIB 的中断和 GPIO22/GPIO23；切换 SCI 实例时在工程宏中覆盖这些定义。
#ifndef VOFA_SCI_RX_INT
#define VOFA_SCI_RX_INT INT_SCIB_RX
#endif

#ifndef VOFA_SCI_TX_INT
#define VOFA_SCI_TX_INT INT_SCIB_TX
#endif

#ifndef VOFA_SCI_ACK_GROUP
#define VOFA_SCI_ACK_GROUP INTERRUPT_ACK_GROUP9
#endif

#ifndef VOFA_SCI_RX_GPIO
#define VOFA_SCI_RX_GPIO 23U
#endif

#ifndef VOFA_SCI_TX_GPIO
#define VOFA_SCI_TX_GPIO 22U
#endif

#ifndef VOFA_SCI_RX_PIN_CONFIG
#define VOFA_SCI_RX_PIN_CONFIG GPIO_23_SCIB_RX
#endif

#ifndef VOFA_SCI_TX_PIN_CONFIG
#define VOFA_SCI_TX_PIN_CONFIG GPIO_22_SCIB_TX
#endif

#define VOFA_FRAME_BYTES (VOFA_CHANNELS * 4U + 4U)

#if (VOFA_TX_BUFFER_SIZE < 2U) || (VOFA_RX_BUFFER_SIZE < 2U)
#error "VOFA ring buffer size must be at least 2"
#endif

#if (VOFA_TX_BUFFER_SIZE <= VOFA_FRAME_BYTES)
#error "VOFA_TX_BUFFER_SIZE must hold one frame plus one reserved slot"
#endif

// C28x 中 float 为 32 位，帧尾为 00 00 80 7F。
typedef struct
{
    float fdata[VOFA_CHANNELS];
    uint16_t tail[2];
} VOFA_Frame_t;

extern VOFA_Frame_t vofa_frame;

// 初始化 SCI、FIFO、中断和软件环形缓冲区。
void VOFA_Init(void);

// 设置单个通道数据。
void VOFA_SetChannel(uint16_t channel, float value);

// 设置所有通道数据。
void VOFA_SetAllChannels(const float values[]);

// 尝试把当前帧放入发送缓冲区；成功返回 true，缓冲区不足时整帧丢弃。
bool VOFA_SendNonBlocking(void);

// 兼容原有调用方式。该函数现在不等待 SCI FIFO，也不会阻塞。
void VOFA_Send(void);

// 从接收环形缓冲区读取数据，最多读取 length 个字节，立即返回实际读取数量。
uint16_t VOFA_Read(uint16_t data[], uint16_t length);

// 读取一个字节；没有数据时返回 false。
bool VOFA_ReadByte(uint16_t *data);

// 查询当前软件缓冲区中的待发送/待接收字节数。
uint16_t VOFA_TxPending(void);
uint16_t VOFA_RxAvailable(void);

// 查询发送丢帧、接收溢出和 SCI 错误计数。
uint32_t VOFA_GetTxDropCount(void);
uint32_t VOFA_GetRxOverflowCount(void);
uint32_t VOFA_GetRxErrorCount(void);

#endif
