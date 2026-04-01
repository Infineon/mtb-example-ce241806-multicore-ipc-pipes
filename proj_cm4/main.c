/******************************************************************************
* File Name:   main.c
*
* Description: This is the source code for CM4 in the IPC pipe Application 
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
#include "mtb_hal.h"
#include "cy_retarget_io.h"
#include "ipc_communication.h"

/*******************************************************************************
* Macros
********************************************************************************/
/* User button GPIO interrupt number and priority */
#define GPIO_IRQ_NUM            (NvicMux1_IRQn)
#define GPIO_INTR_NUM           (((GPIO_IRQ_NUM << CY_SYSINT_INTRSRC_MUXIRQ_SHIFT) | CYBSP_USER_BTN_IRQ))
#define GPIO_INTR_PRIORITY      (0u)

/*******************************************************************************
* Global Variables
********************************************************************************/
/* For the Retarget-IO (Debug UART) usage */
static cy_stc_scb_uart_context_t  DEBUG_UART_context;   /* Debug UART context */
static mtb_hal_uart_t DEBUG_UART_hal_obj;               /* Debug UART HAL object */

/* The array of IPC endpoint structures */
static cy_stc_ipc_pipe_ep_t ipcPipeEpArray[CY_IPC_MAX_ENDPOINTS];

/* The array for IPC pipe callback */
static cy_ipc_pipe_callback_ptr_t user_ipc_pipe_cb_array[USER_IPC_PIPE_CLIENT_CNT];

/* Message variables */
static volatile bool msg_flag = false;
static volatile uint32_t msg_value = 0;
static volatile bool start_msg_is_sent= false;

/* IPC message to be sent */
static ipc_msg_t ipc_msg;

/*******************************************************************************
* Function Prototypes
********************************************************************************/
/* User IPC pipe initialization */
void user_ipc_pipe_init(void);

/* Send IPC message */
void user_ipc_pipe_send_msg(ipc_msg_t *msg_p, uint8_t cmd);

/* User button (GPIO) interrupt handler */
void user_button_intr_handler(void);

/* Check if the user button is pressed */
bool user_button_is_pressed(void);


/*******************************************************************************
* Function Definitions
*******************************************************************************/

/*******************************************************************************
* Function Name: main
********************************************************************************
* Summary:
* This is the main function for CM4 CPU.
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

    /* Initialize the device and board peripherals */
    result = cybsp_init();
    /* Board init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Initialize the debug UART */
    result = Cy_SCB_UART_Init(DEBUG_UART_HW, &DEBUG_UART_config, &DEBUG_UART_context);
    /* UART init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }
    Cy_SCB_UART_Enable(CYBSP_DEBUG_UART_HW);

    /* Setup the HAL UART */
    result = mtb_hal_uart_setup(&DEBUG_UART_hal_obj, &DEBUG_UART_hal_config, &DEBUG_UART_context, NULL);
    /* HAL UART init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Initialize retarget-io to use the debug UART port */
    result = cy_retarget_io_init(&DEBUG_UART_hal_obj);
    /* retarget-io init failed. Stop program execution */
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Initialize GPIO interrupt and enable IRQ */
    const cy_stc_sysint_t user_button_intr_config =
    {
        .intrSrc = (cy_sysint_int_src_t)GPIO_INTR_NUM,
        .intrPriority = GPIO_INTR_PRIORITY,
    };
    Cy_SysInt_Init(&user_button_intr_config, user_button_intr_handler);
    NVIC_EnableIRQ(GPIO_IRQ_NUM);

    /* Initialize IPC pipe */
    user_ipc_pipe_init();

    /* \x1b[2J\x1b[;H - ANSI ESC sequence for clear screen */
    printf("\x1b[2J\x1b[;H");
    printf("********************************************************************************\r\n");
    printf("IPC pipes example\r\n");
    printf("********************************************************************************\r\n");
    printf("Press the User Button once to start random number generation, press again to stop\r\n");

    /* Enable global interrupts */
    __enable_irq();

    for (;;)
    {
        /* Wait for UART traffic to stop */
        while(cy_retarget_io_is_tx_active());
        
        /* Sets CPU to the Deep Sleep mode */
        Cy_SysPm_CpuEnterDeepSleep(CY_SYSPM_WAIT_FOR_INTERRUPT);

        /* Check if a message was received from CM0+ */
        if (msg_flag)
        {
            msg_flag = false;
            /* Print random number received from CM0+ */
            printf(" 0x%.8x\r\n", (unsigned int) msg_value);
        }

        /* Check if user button was pressed */
        if(user_button_is_pressed())
        {
            if(!start_msg_is_sent)
            {
                start_msg_is_sent = true;
                /* Send START command to CM0+ */
                printf("\r\n<---Start--->\r\n");
                user_ipc_pipe_send_msg(&ipc_msg, IPC_CMD_START);
            }
            else
            {
                start_msg_is_sent = false;
                /* Send STOP command to CM0+ */
                printf("<---Stop---->\r\n");
                user_ipc_pipe_send_msg(&ipc_msg, IPC_CMD_STOP);
            }
        }
    }
}

/*******************************************************************************
* Function Name: user_ipc_pipe_intr_handler
********************************************************************************
* Summary:
*  User IRQ handler function that is called when IPC receives data from CM0+ 
*  to CM4 through USER_PIPE.
*
*******************************************************************************/
void user_ipc_pipe_intr_handler(void)
{
    Cy_IPC_Pipe_ExecuteCallback(USER_IPC_PIPE_EP_ADDR_CM4);
}

/*******************************************************************************
* Function Name: user_ipc_pipe_msg_callback
********************************************************************************
* Summary:
*   Callback function to execute when receiving a message from CM0+ to CM4.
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
        /* Cast received message to the IPC message structure */
        ipc_recv_msg = (ipc_msg_t *) msg;

        /* Extract the message value */
        msg_value = ipc_recv_msg->value;

        /* Set message flag */
        msg_flag = true;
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
            USER_IPC_PIPE_EP1_INTR,             /* .ipcNotifierNumber       */
            USER_IPC_PIPE_EP1_INTR_PRIORITY,    /* .ipcNotifierPriority     */
            USER_IPC_PIPE_EP1_INTR_MUX,         /* .ipcNotifierMuxNumber    */
            USER_IPC_PIPE_EP1_ADDR,             /* .epAddress               */
            USER_IPC_PIPE_EP1_CONFIG            /* .epConfig                */
        },
        /* .ep1ConfigData: Sender endpoint */
        {
            USER_IPC_PIPE_EP0_INTR,             /* .ipcNotifierNumber       */
            USER_IPC_PIPE_EP0_INTR_PRIORITY,    /* .ipcNotifierPriority     */
            USER_IPC_PIPE_EP0_INTR_MUX,         /* .ipcNotifierMuxNumber    */
            USER_IPC_PIPE_EP0_ADDR,             /* .epAddress               */
            USER_IPC_PIPE_EP0_CONFIG            /* .epConfig                */
        },
        USER_IPC_PIPE_CLIENT_CNT,               /* .endpointClientsCount     */  
        user_ipc_pipe_cb_array,                 /* .endpointsCallbacksArray  */  
        &user_ipc_pipe_intr_handler             /* .userPipeIsrHandler       */  
    };

    /* Initializes the user IPC pipe */
    Cy_IPC_Pipe_Init(&user_ipc_pipe_config);

    /* Register the Message Callback */
    ipc_status = Cy_IPC_Pipe_RegisterCallback(USER_IPC_PIPE_EP_ADDR_CM4, \
                                              user_ipc_pipe_msg_callback, \
                                              IPC_CM0_TO_CM4_CLIENT_ID);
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
*   *msg_p: point to message structure buffer.
*   cmd: the command of send message.
*
* Return:
*  void
*
*******************************************************************************/
void user_ipc_pipe_send_msg(ipc_msg_t *msg_p, uint8_t cmd)
{
    cy_en_ipc_pipe_status_t ipc_status;

    msg_p->client_id = IPC_CM4_TO_CM0_CLIENT_ID;
    msg_p->user_data = 0;
    msg_p->intr_mask = USER_IPC_PIPE_INTR_MASK;
    msg_p->cmd = cmd;

    /* send a message from one endpoint to another */
    ipc_status = Cy_IPC_Pipe_SendMessage(USER_IPC_PIPE_EP_ADDR_CM0, USER_IPC_PIPE_EP_ADDR_CM4, 
                                         (void *) msg_p, NULL);
    if(CY_IPC_PIPE_SUCCESS != ipc_status)
    {
        CY_ASSERT(0);
    }
}

/*******************************************************************************
* Function Name: user_button_intr_handler
********************************************************************************
* Summary:
* This function is the user button (GPIO) interrupt handler.
*
*******************************************************************************/
void user_button_intr_handler(void)
{
    Cy_GPIO_ClearInterrupt(CYBSP_USER_BTN_PORT, CYBSP_USER_BTN_PIN);
}

/*******************************************************************************
* Function Name: user_button_is_pressed
****************************************************************************//**
* Summary:
*  Check if the user button is pressed.
*
* Return:
*  Returns the status of user button.
*
*******************************************************************************/
bool user_button_is_pressed(void)
{
    uint32_t pressCount = 0;

    if(Cy_GPIO_Read(CYBSP_USER_BTN_PORT, CYBSP_USER_BTN_NUM) != CYBSP_BTN_PRESSED)
    {
        return false;
    }
    /* Check if User button is pressed */
    while (Cy_GPIO_Read(CYBSP_USER_BTN_PORT, CYBSP_USER_BTN_NUM) == CYBSP_BTN_PRESSED)
    {
        /* Wait for 10 ms */
        Cy_SysLib_Delay(10);
        pressCount++;
    }
    /* Add a delay to avoid glitches */
    Cy_SysLib_Delay(10);

    if(10 < pressCount)
    {
        return true;
    }
    else
    {
        return false;
    }
}

/* [] END OF FILE */
