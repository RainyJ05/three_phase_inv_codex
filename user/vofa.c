#include "vofa.h"

VOFA_Frame_t vofa_frame;

static volatile uint16_t vofa_tx_buffer[VOFA_TX_BUFFER_SIZE];
static volatile uint16_t vofa_rx_buffer[VOFA_RX_BUFFER_SIZE];
static volatile uint16_t vofa_tx_head;
static volatile uint16_t vofa_tx_tail;
static volatile uint16_t vofa_rx_head;
static volatile uint16_t vofa_rx_tail;
static volatile uint32_t vofa_tx_drop_count;
static volatile uint32_t vofa_rx_overflow_count;
static volatile uint32_t vofa_rx_error_count;
static volatile bool vofa_initialized;
static volatile bool vofa_rx_lost;

typedef union
{
    float value;
    uint16_t word[2];
} VOFA_FloatBits_t;

static uint16_t VOFA_NextIndex(uint16_t index, uint16_t size)
{
    // 环形缓冲区到末尾后回到 0。
    index++;
    return (index < size) ? index : 0U;
}

static uint32_t VOFA_ReadCounter(volatile uint32_t *counter)
{
    uint32_t value;
    bool interruptsDisabled = Interrupt_disableGlobal();

    value = *counter;
    if(!interruptsDisabled)
    {
        Interrupt_enableGlobal();
    }
    return value;
}

static void VOFA_ConfigureSCI(void)
{
    // 保留独立引脚配置能力，默认与 SysConfig 的 SCIB 设置一致。
    GPIO_setControllerCore(VOFA_SCI_RX_GPIO, GPIO_CORE_CPU1);
    GPIO_setPinConfig(VOFA_SCI_RX_PIN_CONFIG);
    GPIO_setPadConfig(VOFA_SCI_RX_GPIO, GPIO_PIN_TYPE_STD | GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(VOFA_SCI_RX_GPIO, GPIO_QUAL_ASYNC);

    GPIO_setControllerCore(VOFA_SCI_TX_GPIO, GPIO_CORE_CPU1);
    GPIO_setPinConfig(VOFA_SCI_TX_PIN_CONFIG);
    GPIO_setPadConfig(VOFA_SCI_TX_GPIO, GPIO_PIN_TYPE_STD | GPIO_PIN_TYPE_PULLUP);
    GPIO_setQualificationMode(VOFA_SCI_TX_GPIO, GPIO_QUAL_ASYNC);

    SCI_disableInterrupt(VOFA_SCI_BASE, SCI_INT_TXFF | SCI_INT_RXFF | SCI_INT_RXERR);
    SCI_clearInterruptStatus(VOFA_SCI_BASE, SCI_INT_TXFF | SCI_INT_RXFF | SCI_INT_RXERR);
    SCI_clearOverflowStatus(VOFA_SCI_BASE);
    SCI_resetTxFIFO(VOFA_SCI_BASE);
    SCI_resetRxFIFO(VOFA_SCI_BASE);
    SCI_resetChannels(VOFA_SCI_BASE);
    SCI_setConfig(VOFA_SCI_BASE, VOFA_LSPCLK_HZ, VOFA_BAUDRATE,
                  SCI_CONFIG_WLEN_8 | SCI_CONFIG_STOP_ONE | SCI_CONFIG_PAR_NONE);
    SCI_disableLoopback(VOFA_SCI_BASE);
    SCI_performSoftwareReset(VOFA_SCI_BASE);
    // RX 设为低门槛，短串口命令可以尽快进入软件缓冲区。
    SCI_setFIFOInterruptLevel(VOFA_SCI_BASE, SCI_FIFO_TX8, VOFA_RX_FIFO_LEVEL);
    SCI_enableFIFO(VOFA_SCI_BASE);
    SCI_enableModule(VOFA_SCI_BASE);
    SCI_clearInterruptStatus(VOFA_SCI_BASE, SCI_INT_TXFF | SCI_INT_RXFF | SCI_INT_RXERR);
}

static void VOFA_QueueTxByte(uint16_t *head, uint16_t value)
{
    vofa_tx_buffer[*head] = value & 0x00FFU;
    *head = VOFA_NextIndex(*head, VOFA_TX_BUFFER_SIZE);
}

static void VOFA_QueueFloat(uint16_t *head, float value)
{
    VOFA_FloatBits_t bits;

    bits.value = value;
    VOFA_QueueTxByte(head, bits.word[0] & 0x00FFU);
    VOFA_QueueTxByte(head, bits.word[0] >> 8U);
    VOFA_QueueTxByte(head, bits.word[1] & 0x00FFU);
    VOFA_QueueTxByte(head, bits.word[1] >> 8U);
}

__interrupt void VOFA_SciTxISR(void)
{
    uint16_t tail = vofa_tx_tail;

    // 一次尽量填满 16 字节 SCI FIFO，减少发送中断次数。
    while((tail != vofa_tx_head) &&
          (SCI_getTxFIFOStatus(VOFA_SCI_BASE) != SCI_FIFO_TX16))
    {
        SCI_writeCharNonBlocking(VOFA_SCI_BASE, vofa_tx_buffer[tail]);
        tail = VOFA_NextIndex(tail, VOFA_TX_BUFFER_SIZE);
    }
    vofa_tx_tail = tail;

    if(tail == vofa_tx_head)
    {
        // FIFO 中剩余字节仍会继续发送，不需要在这里等待 TXEMPTY。
        SCI_disableInterrupt(VOFA_SCI_BASE, SCI_INT_TXFF);
    }
    SCI_clearInterruptStatus(VOFA_SCI_BASE, SCI_INT_TXFF);
    Interrupt_clearACKGroup(VOFA_SCI_ACK_GROUP);
}

__interrupt void VOFA_SciRxISR(void)
{
    uint16_t head = vofa_rx_head;
    uint16_t next;
    uint16_t rxStatus = SCI_getRxStatus(VOFA_SCI_BASE);

    // 中断只负责 FIFO 到软件缓冲区的搬运，不解析文本。
    while(SCI_getRxFIFOStatus(VOFA_SCI_BASE) != SCI_FIFO_RX0)
    {
        next = VOFA_NextIndex(head, VOFA_RX_BUFFER_SIZE);
        if(next != vofa_rx_tail)
        {
            vofa_rx_buffer[head] = SCI_readCharNonBlocking(VOFA_SCI_BASE);
            head = next;
        }
        else
        {
            // 软件缓冲区满时仍然读取硬件 FIFO，避免 SCI 硬件继续溢出。
            (void)SCI_readCharNonBlocking(VOFA_SCI_BASE);
            vofa_rx_overflow_count++;
            vofa_rx_lost = true;
        }
    }
    vofa_rx_head = head;

    if(SCI_getOverflowStatus(VOFA_SCI_BASE))
    {
        vofa_rx_overflow_count++;
        vofa_rx_lost = true;
        SCI_clearOverflowStatus(VOFA_SCI_BASE);
    }
    if((rxStatus & SCI_RXSTATUS_ERROR) != 0U)
    {
        vofa_rx_error_count++;
        vofa_rx_lost = true;
        SCI_performSoftwareReset(VOFA_SCI_BASE);
        SCI_resetRxFIFO(VOFA_SCI_BASE);
    }

    SCI_clearInterruptStatus(VOFA_SCI_BASE, SCI_INT_RXFF | SCI_INT_RXERR);
    Interrupt_clearACKGroup(VOFA_SCI_ACK_GROUP);
}

void VOFA_Init(void)
{
    uint16_t i;

    vofa_tx_head = 0U;
    vofa_tx_tail = 0U;
    vofa_rx_head = 0U;
    vofa_rx_tail = 0U;
    vofa_tx_drop_count = 0U;
    vofa_rx_overflow_count = 0U;
    vofa_rx_error_count = 0U;
    vofa_initialized = false;
    vofa_rx_lost = false;

    vofa_frame.tail[0] = 0x0000U;
    vofa_frame.tail[1] = 0x7F80U;
    for(i = 0U; i < VOFA_CHANNELS; i++)
    {
        vofa_frame.fdata[i] = 0.0f;
    }

    VOFA_ConfigureSCI();
    Interrupt_register(VOFA_SCI_RX_INT, &VOFA_SciRxISR);
    Interrupt_register(VOFA_SCI_TX_INT, &VOFA_SciTxISR);
    SCI_enableInterrupt(VOFA_SCI_BASE, SCI_INT_RXFF | SCI_INT_RXERR);
    Interrupt_enable(VOFA_SCI_RX_INT);
    Interrupt_enable(VOFA_SCI_TX_INT);
    Interrupt_clearACKGroup(VOFA_SCI_ACK_GROUP);
    vofa_initialized = true;
}

void VOFA_SetChannel(uint16_t channel, float value)
{
    if(channel < VOFA_CHANNELS)
    {
        vofa_frame.fdata[channel] = value;
    }
}

void VOFA_SetAllChannels(const float values[])
{
    uint16_t i;

    if(values == 0)
    {
        return;
    }
    for(i = 0U; i < VOFA_CHANNELS; i++)
    {
        vofa_frame.fdata[i] = values[i];
    }
}

bool VOFA_SendNonBlocking(void)
{
    uint16_t head;
    uint16_t tail;
    uint16_t used;
    uint16_t next;
    uint16_t i;
    bool interruptsDisabled;

    if(!vofa_initialized)
    {
        return false;
    }

    // 先检查空闲空间，空间不足时整帧丢弃，不阻塞控制环。
    head = vofa_tx_head;
    tail = vofa_tx_tail;
    used = (uint16_t)(head >= tail ? head - tail :
                      VOFA_TX_BUFFER_SIZE - tail + head);
    if((VOFA_TX_BUFFER_SIZE - 1U - used) < VOFA_FRAME_BYTES)
    {
        vofa_tx_drop_count++;
        return false;
    }

    next = head;
    for(i = 0U; i < VOFA_CHANNELS; i++)
    {
        VOFA_QueueFloat(&next, vofa_frame.fdata[i]);
    }
    VOFA_QueueTxByte(&next, 0x00U);
    VOFA_QueueTxByte(&next, 0x00U);
    VOFA_QueueTxByte(&next, 0x80U);
    VOFA_QueueTxByte(&next, 0x7FU);
    interruptsDisabled = Interrupt_disableGlobal();
    vofa_tx_head = next;

    // 最后发布 head，TX ISR 不会看到半帧数据。
    SCI_clearInterruptStatus(VOFA_SCI_BASE, SCI_INT_TXFF);
    SCI_enableInterrupt(VOFA_SCI_BASE, SCI_INT_TXFF);
    if(!interruptsDisabled)
    {
        Interrupt_enableGlobal();
    }
    return true;
}

void VOFA_Send(void)
{
    (void)VOFA_SendNonBlocking();
}

uint16_t VOFA_Read(uint16_t data[], uint16_t length)
{
    uint16_t count = 0U;
    uint16_t tail;
    uint16_t head;

    if((data == 0) || (length == 0U))
    {
        return 0U;
    }

    tail = vofa_rx_tail;
    head = vofa_rx_head;
    while((tail != head) && (count < length))
    {
        data[count++] = vofa_rx_buffer[tail];
        tail = VOFA_NextIndex(tail, VOFA_RX_BUFFER_SIZE);
    }
    vofa_rx_tail = tail;
    return count;
}

bool VOFA_ReadByte(uint16_t *data)
{
    if((data != 0) && vofa_rx_lost)
    {
        // 丢字节后清空积压数据，让命令解析器重新等下一行。
        bool masked = Interrupt_disableGlobal();
        vofa_rx_tail = vofa_rx_head;
        vofa_rx_lost = false;
        if(!masked) Interrupt_enableGlobal();
        *data = 0U;
        return true;
    }
    if((data == 0) || (vofa_rx_tail == vofa_rx_head))
    {
        return false;
    }
    *data = vofa_rx_buffer[vofa_rx_tail];
    vofa_rx_tail = VOFA_NextIndex(vofa_rx_tail, VOFA_RX_BUFFER_SIZE);
    return true;
}

uint16_t VOFA_TxPending(void)
{
    uint16_t head = vofa_tx_head;
    uint16_t tail = vofa_tx_tail;

    return (uint16_t)(head >= tail ? head - tail :
                      VOFA_TX_BUFFER_SIZE - tail + head);
}

uint16_t VOFA_RxAvailable(void)
{
    uint16_t head = vofa_rx_head;
    uint16_t tail = vofa_rx_tail;

    return (uint16_t)(head >= tail ? head - tail :
                      VOFA_RX_BUFFER_SIZE - tail + head);
}

uint32_t VOFA_GetTxDropCount(void)
{
    return VOFA_ReadCounter(&vofa_tx_drop_count);
}

uint32_t VOFA_GetRxOverflowCount(void)
{
    return VOFA_ReadCounter(&vofa_rx_overflow_count);
}

uint32_t VOFA_GetRxErrorCount(void)
{
    return VOFA_ReadCounter(&vofa_rx_error_count);
}
