/**
 * @file    sampler.c
 * @brief   Sampler feature: samples data every 100 ms and sends it to Linux over RPMsg (VIRT_UART).
 *
 */

#ifdef __cplusplus
extern "C"{
#endif

/*************************************************************************************************
 *                 Includes
 ************************************************************************************************/
#include "sampler.h"
#include "openamp.h"
#include "virt_uart.h"

/*************************************************************************************************
 *                 Public Data
 ************************************************************************************************/
static VIRT_UART_HandleTypeDef vuart;
static uint32_t seq;



 /**
 * @brief   Frame structure for sampled data
 */
typedef struct __attribute__((packed)) 
{   
    uint16_t magic;        // magic number to identify the frame
    uint8_t  version;      // version of the frame format
    uint8_t  count;        // number of valid values in the frame
    uint32_t seq;          // sequence number of the frame
    uint32_t mcu_tick_ms;  // MCU tick in milliseconds
    int16_t  values[16];   // sampled values
} frame_t;

/* RX callback for VIRT_UART */
static void rx_cb(VIRT_UART_HandleTypeDef *h) { (void)h; /* Linux's first write lands here */ }

/*************************************************************************************************
 *                 Function Definitions
 ************************************************************************************************/
/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: sampler_init
 *
 * FUNCTION ARGUMENTS:
 * void
 *
 * RETURN VALUE:
 * void
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * Initializes the sampler feature.
 *
 *----------------------------------------------------------------------------------------------*/
bool sampler_init(void)
{
    /* Initialize OpenAMP */
    if (MX_OPENAMP_Init(RPMSG_REMOTE, NULL) != 0)
    {           
        return false;
    }
    
    /* Initialize VIRT_UART */
    if (VIRT_UART_Init(&vuart) != VIRT_UART_OK)
    {
        return false;
    }             
    
    /* Verify VIRT_UART callback registration */
    if (VIRT_UART_RegisterCallback(&vuart, VIRT_UART_RXCPLT_CB_ID, rx_cb) != VIRT_UART_OK)
    {
        return false;
    }

    return true;
}

/*-----------------------------------------------------------------------------------------------
 *
 * FUNCTION NAME: sampler_run
 *
 * FUNCTION ARGUMENTS:
 * void
 *
 * RETURN VALUE:
 * void
 *
 * FUNCTION DESCRIPTION AND RESTRICTIONS:
 * Samples data and sends it to Linux over RPMsg (VIRT_UART).
 *
 *----------------------------------------------------------------------------------------------*/
void sampler_run(uint32_t now_ms)
{
    /* Check for incoming messages from Linux */
    OPENAMP_check_for_message();
    
    /* Return if the RPMsg endpoint is not ready */
    if (!is_rpmsg_ept_ready(&vuart.ept)) 
    {
        return;
    }

    /* Load frame with sampled data */
    frame_t f = { .magic = 0xA55A, .version = 1, .count = 2, .seq = seq++, .mcu_tick_ms = now_ms };
    /* Simulate sampled value, e.g., a counter */
    f.values[0] = (int16_t)(seq & 0x7FFF);
    /* Simulate sampled value, e.g., a triangular waveform */
    f.values[1] = (int16_t)((seq % 200U) < 100U ? (seq % 200U) * 100 : (200U - seq % 200U) * 100); 
    
    /* Transmit the frame over VIRT_UART */
    (void)VIRT_UART_Transmit(&vuart, &f, sizeof f);
}

#ifdef __cplusplus
}
#endif