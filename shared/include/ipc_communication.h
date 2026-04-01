/******************************************************************************
* File Name:   ipc_communication.h
*
* Description: This file contains definitions of constants and structures for
*              setting up user pipe and function prototypes for configuring
*              user IPC pipe.
*
* Related Document: See README.md
*
*
*******************************************************************************
 * (c) 2025, Infineon Technologies AG, or an affiliate of Infineon
 * Technologies AG. All rights reserved.
 * This software, associated documentation and materials ("Software") is
 * owned by Infineon Technologies AG or one of its affiliates ("Infineon")
 * and is protected by and subject to worldwide patent protection, worldwide
 * copyright laws, and international treaty provisions. Therefore, you may use
 * this Software only as provided in the license agreement accompanying the
 * software package from which you obtained this Software. If no license
 * agreement applies, then any use, reproduction, modification, translation, or
 * compilation of this Software is prohibited without the express written
 * permission of Infineon.
 *
 * Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
 * IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
 * THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
 * SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
 * Infineon reserves the right to make changes to the Software without notice.
 * You are responsible for properly designing, programming, and testing the
 * functionality and safety of your intended application of the Software, as
 * well as complying with any legal requirements related to its use. Infineon
 * does not guarantee that the Software will be free from intrusion, data theft
 * or loss, or other breaches ("Security Breaches"), and Infineon shall have
 * no liability arising out of any Security Breaches. Unless otherwise
 * explicitly approved by Infineon, the Software may not be used in any
 * application where a failure of the Product or any consequences of the use
 * thereof can reasonably be expected to result in personal injury.
*******************************************************************************/

#ifndef SOURCE_IPC_COMMUNICATION_H
#define SOURCE_IPC_COMMUNICATION_H

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cy_pdl.h"


/*******************************************************************************
* Macros
*******************************************************************************/
/* NVIC MUX number definition */
#define USER_IPC_PIPE_INTR_IRQ_CM0          (NvicMux3_IRQn)
#define USER_IPC_PIPE_INTR_IRQ_CM4          (NvicMux0_IRQn)

/* Endpoint 0 interrupt configuration: IPC interrupt, priority, NVIC MUX for IPC */
#define USER_IPC_PIPE_EP0_INTR              (CY_IPC_INTR_USER)
#define USER_IPC_PIPE_EP0_INTR_PRIORITY     (1U)
#define USER_IPC_PIPE_EP0_INTR_MUX          (USER_IPC_PIPE_INTR_IRQ_CM0)

/* Endpoint 0 indexes in the pipe array */
#define USER_IPC_PIPE_EP0_ADDR              (0UL)

/* Endpoint 0 configuration: IPC channel, priority, IRQ MUX */
#define USER_IPC_PIPE_EP0_CHAN              (CY_IPC_CHAN_USER)

/* Endpoint 1 interrupt configuration: IPC interrupt, priority, NVIC MUX for IPC */
#define USER_IPC_PIPE_EP1_INTR              (CY_IPC_INTR_USER+1)
#define USER_IPC_PIPE_EP1_INTR_PRIORITY     (1U)
#define USER_IPC_PIPE_EP1_INTR_MUX          (USER_IPC_PIPE_INTR_IRQ_CM4)

/* Endpoint 1 indexes in the pipe array */
#define USER_IPC_PIPE_EP1_ADDR              (1UL)

/* Endpoint 1 configuration: IPC channel, priority, IRQ MUX */
#define USER_IPC_PIPE_EP1_CHAN              (CY_IPC_CHAN_USER+1)


#define USER_IPC_PIPE_INTR_MASK             (uint32_t)((1UL << USER_IPC_PIPE_EP0_CHAN) |\
                                                   (1UL << USER_IPC_PIPE_EP1_CHAN))


#define USER_IPC_PIPE_EP0_CONFIG            (_VAL2FLD(CY_IPC_PIPE_CFG_IMASK, USER_IPC_PIPE_INTR_MASK) |\
                                            _VAL2FLD(CY_IPC_PIPE_CFG_INTR,  USER_IPC_PIPE_EP0_INTR) |\
                                             _VAL2FLD(CY_IPC_PIPE_CFG_CHAN,  USER_IPC_PIPE_EP0_CHAN))

#define USER_IPC_PIPE_EP1_CONFIG            (_VAL2FLD(CY_IPC_PIPE_CFG_IMASK, USER_IPC_PIPE_INTR_MASK) |\
                                            _VAL2FLD(CY_IPC_PIPE_CFG_INTR,  USER_IPC_PIPE_EP1_INTR) |\
                                            _VAL2FLD(CY_IPC_PIPE_CFG_CHAN,  USER_IPC_PIPE_EP1_CHAN))

/* Number of clients on each endpoint */
#define USER_IPC_PIPE_CLIENT_CNT            (4UL)

/* IPC pipe client ID definition */
#define IPC_CM0_TO_CM4_CLIENT_ID            (1U)
#define IPC_CM4_TO_CM0_CLIENT_ID            (2U)

/* IPC pipe user command definition */
#define IPC_CMD_START                       0x81
#define IPC_CMD_STOP                        0x82
#define IPC_CMD_STATUS                      0x41

/* The endpoint address of user IPC pipe */
#define USER_IPC_PIPE_EP_ADDR_CM0           (USER_IPC_PIPE_EP0_ADDR)
#define USER_IPC_PIPE_EP_ADDR_CM4           (USER_IPC_PIPE_EP1_ADDR)

/*******************************************************************************
* Enumerations
*******************************************************************************/
typedef struct CY_ALIGN(4UL)
{
    uint8_t     client_id;
    uint8_t     user_data;
    uint16_t    intr_mask;
    uint8_t     cmd;
    uint8_t     reserve[3];
    uint32_t    value;
} ipc_msg_t;

/*******************************************************************************
* Function prototypes
*******************************************************************************/


#endif /* SOURCE_IPC_COMMUNICATION_H */

/* [] END OF FILE */
