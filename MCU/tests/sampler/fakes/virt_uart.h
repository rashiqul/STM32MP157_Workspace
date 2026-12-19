/**
 * @file    virt_uart.h
 * @brief   Host fake of ST's OpenAMP VIRT_UART driver API, for unit tests of apps/sampler.
 *
 * Same types and prototypes as Middlewares/Third_Party/OpenAMP/virtual_driver/virt_uart.h;
 * test_sampler.cpp implements the functions on top of a gmock mock.
 */
#ifndef FAKE_VIRT_UART_H
#define FAKE_VIRT_UART_H

#include <stdint.h>

#include "openamp.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct __VIRT_UART_HandleTypeDef
{
    struct rpmsg_endpoint ept;
    uint8_t *pRxBuffPtr;
    uint16_t RxXferSize;
    void (*RxCpltCallback)(struct __VIRT_UART_HandleTypeDef *huart);
} VIRT_UART_HandleTypeDef;

typedef enum
{
    VIRT_UART_OK      = 0x00U,
    VIRT_UART_ERROR   = 0x01U,
    VIRT_UART_BUSY    = 0x02U,
    VIRT_UART_TIMEOUT = 0x03U
} VIRT_UART_StatusTypeDef;

typedef enum
{
    VIRT_UART_RXCPLT_CB_ID = 0x00U
} VIRT_UART_CallbackIDTypeDef;

VIRT_UART_StatusTypeDef VIRT_UART_Init(VIRT_UART_HandleTypeDef *huart);
VIRT_UART_StatusTypeDef VIRT_UART_RegisterCallback(VIRT_UART_HandleTypeDef *huart,
                                                   VIRT_UART_CallbackIDTypeDef CallbackID,
                                                   void (*pCallback)(VIRT_UART_HandleTypeDef *_huart));
VIRT_UART_StatusTypeDef VIRT_UART_Transmit(VIRT_UART_HandleTypeDef *huart, const void *pData,
                                           uint16_t Size);

#ifdef __cplusplus
}
#endif

#endif /* FAKE_VIRT_UART_H */
