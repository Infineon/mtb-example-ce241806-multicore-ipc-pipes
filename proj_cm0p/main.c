/******************************************************************************
* File Name:   main.c
*
* Description: This is the source code for CM0+ in the IPC pipe Application 
*              for ModusToolbox.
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

/*******************************************************************************
* Header Files
*******************************************************************************/
#include "cy_pdl.h"
#include "cybsp.h"
#include "ipc_communication.h"

/*******************************************************************************
* Macros
********************************************************************************/
/* User button GPIO interrupt number and priority */
#define MCWDT_IRQ_NUM           (NvicMux4_IRQn)
#define MCWDT_INTR_NUM          (((MCWDT_IRQ_NUM << CY_SYSINT_INTRSRC_MUXIRQ_SHIFT) | MCWDT_IRQ))
#define MCWDT_INTR_PRIORITY     (1u)

/* Waits for some delay in microseconds for MCWDT enable or disable */
#define MCWDT_ENABLE_DELAY      (93u)

/* The maximum length of a random number */
#define MAX_TRNG_BIT_SIZE       (32UL)

/*******************************************************************************
* Global Variables
********************************************************************************/
/* The array of IPC endpoint structures */
static cy_stc_ipc_pipe_ep_t ipcPipeEpArray[CY_IPC_MAX_ENDPOINTS];

/* The array for IPC pipe callback */
static cy_ipc_pipe_callback_ptr_t user_ipc_pipe_cb_array[USER_IPC_PIPE_CLIENT_CNT];

/* The command of received message */
volatile uint8_t msg_cmd = 0;

/* IPC message to be sent */
static ipc_msg_t ipc_msg;

/* MCWDT interrupt flag */
volatile bool mcwdt_int_flag = false;

/*******************************************************************************
* Function Prototypes
********************************************************************************/
/* User IPC pipe initialization */
void user_ipc_pipe_init(void);

/* Send IPC message */
void user_ipc_pipe_send_msg(ipc_msg_t *msg_p, uint8_t cmd, uint32_t value);

/* MCWDT initialization */
void mcwdt_init(void);


/*******************************************************************************
* Function Name: main
********************************************************************************
* Summary:
* This is the main function for CM0+ CPU.
*
* Parameters:
*  void
*
* Return:
*  int
*
*******************************************************************************/
int main(void)
{
    cy_rslt_t result;
    cy_en_crypto_status_t cryptoStatus;
    uint32_t random_number;

    /* Initialize the device and board peripherals */
    result = cybsp_init();
    /* Board init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Initialize IPC pipe */
    user_ipc_pipe_init();

    /* Initialize MCWDT */
    mcwdt_init();

    /* Enable CM4. CY_CORTEX_M4_APPL_ADDR must be updated if CM4 memory layout is changed. */
    Cy_SysEnableCM4(CY_CORTEX_M4_APPL_ADDR);

    /* Enable global interrupts */
    __enable_irq();

    for (;;)
    {
        /* Sets CPU to the Deep Sleep mode */
        Cy_SysPm_CpuEnterDeepSleep(CY_SYSPM_WAIT_FOR_INTERRUPT);

        /* Process IPC commands */
        switch(msg_cmd)
        {
            case IPC_CMD_START:
                /* Enable the MCWDT counters */
                Cy_MCWDT_Unlock(MCWDT_HW);
                Cy_MCWDT_Enable(MCWDT_HW, CY_MCWDT_CTR0, MCWDT_ENABLE_DELAY);
                Cy_MCWDT_Lock(MCWDT_HW);
                /* Enable Crypto IP */
                if(CY_CRYPTO_SUCCESS != Cy_Crypto_Core_Enable(CRYPTO))
                {
                    CY_ASSERT(0);
                }
                /* Clear command */
                msg_cmd = 0;
                break;

            case IPC_CMD_STOP:
                /* Disable the MCWDT counters */
                Cy_MCWDT_Unlock(MCWDT_HW);
                Cy_MCWDT_Disable(MCWDT_HW, CY_MCWDT_CTR0, MCWDT_ENABLE_DELAY);
                Cy_MCWDT_Lock(MCWDT_HW);
                /* Disable Crypto IP */
                if(CY_CRYPTO_SUCCESS != Cy_Crypto_Core_Disable(CRYPTO))
                {
                    CY_ASSERT(0);
                }
                /* Clear command */
                msg_cmd = 0;
                break;

            default:
                break;
        }

        /* Check the interrupt flag of MCWDT */
        if(mcwdt_int_flag)
        {
            mcwdt_int_flag = false;
            /* Generate a random 32 bit number */
            cryptoStatus = Cy_Crypto_Core_Trng_Ext(CRYPTO, MAX_TRNG_BIT_SIZE, &random_number);
            if(CY_CRYPTO_SUCCESS != cryptoStatus)
            {
                CY_ASSERT(0);
            }
            /* Send the random number to CM4 to be printed */
            user_ipc_pipe_send_msg(&ipc_msg, IPC_CMD_STATUS, random_number);
        }
    }
}

/*******************************************************************************
* Function Name: user_ipc_pipe_intr_handler
********************************************************************************
* Summary:
*   User IRQ handler function that is called when IPC receives data from CM4 
*   to CM0+ through USER_PIPE.
*
*******************************************************************************/
void user_ipc_pipe_intr_handler(void)
{
    Cy_IPC_Pipe_ExecuteCallback(USER_IPC_PIPE_EP_ADDR_CM0);
}

/*******************************************************************************
* Function Name: user_ipc_pipe_msg_callback
********************************************************************************
* Summary:
*   Callback function to execute when receiving a message from CM4 to CM0+.
*
* Parameters:
*   msg: message received
*
*******************************************************************************/
void user_ipc_pipe_msg_callback(uint32_t *msg)
{
    ipc_msg_t *ipc_recv_msg;

    if (msg != NULL)
    {
        /* Cast the message received to the IPC structure */
        ipc_recv_msg = (ipc_msg_t *) msg;

        /* Extract the command to be processed in the main loop */
        msg_cmd = ipc_recv_msg->cmd;
    }
}

/*******************************************************************************
* Function Name: user_ipc_pipe_init
********************************************************************************
* Summary:
*   Initialize user IPC pipe.
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
void user_ipc_pipe_init(void)
{
    cy_en_ipc_pipe_status_t ipc_status;

    /* Configure IPC pipe */
    Cy_IPC_Pipe_Config(ipcPipeEpArray);

    const cy_stc_ipc_pipe_config_t user_ipc_pipe_config = 
    {
        /* .ep0ConfigData: Receiver endpoint */
        {
            USER_IPC_PIPE_EP0_INTR,             /* .ipcNotifierNumber       */
            USER_IPC_PIPE_EP0_INTR_PRIORITY,    /* .ipcNotifierPriority     */
            USER_IPC_PIPE_EP0_INTR_MUX,         /* .ipcNotifierMuxNumber    */
            USER_IPC_PIPE_EP0_ADDR,             /* .epAddress               */
            USER_IPC_PIPE_EP0_CONFIG            /* .epConfig                */
        },
        /* .ep1ConfigData: Sender endpoint */
        {
            USER_IPC_PIPE_EP1_INTR,             /* .ipcNotifierNumber       */
            USER_IPC_PIPE_EP1_INTR_PRIORITY,    /* .ipcNotifierPriority     */
            USER_IPC_PIPE_EP1_INTR_MUX,         /* .ipcNotifierMuxNumber    */
            USER_IPC_PIPE_EP1_ADDR,             /* .epAddress               */
            USER_IPC_PIPE_EP1_CONFIG            /* .epConfig                */
        },
        USER_IPC_PIPE_CLIENT_CNT,               /* .endpointClientsCount     */  
        user_ipc_pipe_cb_array,                 /* .endpointsCallbacksArray  */  
        &user_ipc_pipe_intr_handler             /* .userPipeIsrHandler       */  
    };

    /* Initializes the user IPC pipe */
    Cy_IPC_Pipe_Init(&user_ipc_pipe_config);

    /* Register the Message Callback */
    ipc_status = Cy_IPC_Pipe_RegisterCallback(USER_IPC_PIPE_EP_ADDR_CM0, \
                                              user_ipc_pipe_msg_callback, \
                                              IPC_CM4_TO_CM0_CLIENT_ID);
    if(CY_IPC_PIPE_SUCCESS != ipc_status)
    {
        CY_ASSERT(0);
    }
}

/*******************************************************************************
* Function Name: user_ipc_pipe_send_msg
********************************************************************************
* Summary:
*   Send message by IPC pipe.
*
* Parameters:
*   msg_p   : Point to message structure buffer.
*   cmd     : The command of send message.
*   value   : The value of send message. 
*
* Return:
*  void
*
*******************************************************************************/
void user_ipc_pipe_send_msg(ipc_msg_t *msg_p, uint8_t cmd, uint32_t value)
{
    cy_en_ipc_pipe_status_t ipc_status;

    msg_p->client_id = IPC_CM0_TO_CM4_CLIENT_ID;
    msg_p->user_data = 0;
    msg_p->intr_mask = USER_IPC_PIPE_INTR_MASK;
    msg_p->cmd = cmd;
    msg_p->value = value;

    /* send a message from one endpoint to another */
    ipc_status = Cy_IPC_Pipe_SendMessage(USER_IPC_PIPE_EP_ADDR_CM4, USER_IPC_PIPE_EP_ADDR_CM0, 
                                         (void *) msg_p, NULL);
    if(CY_IPC_PIPE_SUCCESS != ipc_status)
    {
        CY_ASSERT(0);
    }
}

/*******************************************************************************
* Function Name: mcwdt_intr_handler
********************************************************************************
* Summary:
* This function is the MCWDT interrupt handler
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
void mcwdt_intr_handler(void)
{
    uint32 mcwdtIsrMask;

    /* Get the Watchdog Interrupt Status */
    mcwdtIsrMask = Cy_MCWDT_GetInterruptStatus(MCWDT_HW);
    if(0u != (MCWDT_INTR_MASKED_CTR0_INT_Msk & mcwdtIsrMask))
    {
        /* Set MCWDT interrupt flag */
        mcwdt_int_flag = true;
    }

    /* Clear Watchdog Interrupt */
    Cy_MCWDT_ClearInterrupt(MCWDT_HW, mcwdtIsrMask);
}

/*******************************************************************************
* Function Name: mcwdt_init
********************************************************************************
* Summary:
* Configure interrupt and MCWDT block.
*
* Parameters:
*  void
*
* Return:
*  void
*
*******************************************************************************/
void mcwdt_init(void)
{
    /* Init the MCWDT */
    cy_en_mcwdt_status_t mcwdt_status = Cy_MCWDT_Init(MCWDT_HW, &MCWDT_config);
    if (mcwdt_status != CY_MCWDT_SUCCESS)
    {
        CY_ASSERT(0);
    }
    Cy_MCWDT_Unlock(MCWDT_HW);
    Cy_MCWDT_SetInterruptMask(MCWDT_HW, CY_MCWDT_CTR0);
    Cy_MCWDT_Lock(MCWDT_HW);

    /* Initialize MCWDT interrupt and enable IRQ */
    const cy_stc_sysint_t mcwdt_intr_config =
    {
        .intrSrc = MCWDT_INTR_NUM,
        .intrPriority = MCWDT_INTR_PRIORITY,
    };
    Cy_SysInt_Init(&mcwdt_intr_config, mcwdt_intr_handler);
    NVIC_ClearPendingIRQ(MCWDT_IRQ_NUM);
    NVIC_EnableIRQ(MCWDT_IRQ_NUM);
}

/* [] END OF FILE */
