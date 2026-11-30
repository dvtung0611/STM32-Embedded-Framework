#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "string.h"
#include "stm32f407xx.h"
#include "nvic-driver.h"
#include "spi-driver.h"
#include "gpio-driver.h"


void delay();
void Configure_GPIO_ButtonInit(void);
void Configure_GPIO_for_SPI(void);
void Configure_SPI2(void);
void Configure_SPI2_for_Interrupt(void);
uint8_t SPI_VerifyResponse(uint8_t ack_byte);


SPI_Handle_t SPI2_Handle;
GPIO_Handle_t SPI_Pin;
GPIO_Handle_t Button;


/**
 * Arduino command code
 */
#define COMMAND_LED_CONTROL         0x50
#define COMMAND_SENSOR_READ         0x51
#define COMMAND_LED_READ            0x52
#define COMMAND_PRINT               0x53
#define COMMAND_ID_READ             0x54

#define LED_ON                      1
#define LED_OFF                     0


/**
 * Arduino analog pins
 */
#define ANALOG_PIN0                 0
#define ANALOG_PIN1                 1
#define ANALOG_PIN2                 2
#define ANALOG_PIN3                 3
#define ANALOG_PIN4                 4


/**
 * Arduino led
 */
#define LED_PIN                     9


int main(void)
{
    // Initialize peripherals
    Configure_GPIO_ButtonInit();
    Configure_GPIO_for_SPI();
    Configure_SPI2();
    Configure_SPI2_for_Interrupt();

    // Enable hardware NSS output
    SPI_SSOEConfig(SPI2, ENABLE);

    while (1)
    {
        // I. LED CONTROL
        while (GPIO_ReadFrom_InputPin(GPIOA, GPIO_PIN_0) == CLEAR);
        delay();

        SPI_PeripheralControl(SPI2, ENABLE);

        uint8_t cmd = COMMAND_LED_CONTROL;
        uint8_t ack_byte;

        SPI_TransmitIT(&SPI2_Handle, &cmd, sizeof(cmd));
        while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

        SPI_ReceiveIT(&SPI2_Handle, &ack_byte, sizeof(ack_byte));
        while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

        // Check the ACK byte
        if (SPI_VerifyResponse(ack_byte))
        {
            uint8_t argument[2] = {LED_PIN, LED_ON};
            SPI_TransmitIT(&SPI2_Handle, (uint8_t *)(&argument), sizeof(argument));
            while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);
        }
        printf("I. CONTROL LED: DONE\n");
        
        
        // II. READ SENSOR
        while (GPIO_ReadFrom_InputPin(GPIOA, GPIO_PIN_0) == CLEAR);
        delay();

        cmd = COMMAND_SENSOR_READ;

        SPI_TransmitIT(&SPI2_Handle, &cmd, sizeof(cmd));
        while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

        SPI_ReceiveIT(&SPI2_Handle, &ack_byte, sizeof(ack_byte));
        while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

        if (SPI_VerifyResponse(ack_byte))
        {
            uint8_t argument[1] = {ANALOG_PIN0};
            uint8_t analog_read;

            SPI_TransmitIT(&SPI2_Handle, (uint8_t *)(&argument), sizeof(argument));
            while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

            SPI_ReceiveIT(&SPI2_Handle, &analog_read, sizeof(analog_read));
            while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

            printf("SENSOR VALUE = %d\n", analog_read);
        }
        printf("II. READ SENSOR: DONE\n");


        // III. READ LED STATUS
        while (GPIO_ReadFrom_InputPin(GPIOA, GPIO_PIN_0) == CLEAR);
        delay();

        cmd = COMMAND_LED_READ;

        SPI_TransmitIT(&SPI2_Handle, &cmd, sizeof(cmd));
        while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

        SPI_ReceiveIT(&SPI2_Handle, &ack_byte, sizeof(ack_byte));
        while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

        if (SPI_VerifyResponse(ack_byte))
        {
            uint8_t argument[1] = {LED_PIN};
            uint8_t pin_read;

            SPI_TransmitIT(&SPI2_Handle, (uint8_t *)(&argument), sizeof(argument));
            while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

            SPI_ReceiveIT(&SPI2_Handle, &pin_read, sizeof(pin_read));
            while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

            printf("PIN STATUS: %d\n", pin_read);
        }
        printf("III. READ LED STATUS: DONE\n");
        

        // IV. PRINT MESSAGE
        while (GPIO_ReadFrom_InputPin(GPIOA, GPIO_PIN_0) == CLEAR);
        delay();

        cmd = COMMAND_PRINT;

        SPI_TransmitIT(&SPI2_Handle, &cmd, sizeof(cmd));
        while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

        SPI_ReceiveIT(&SPI2_Handle, &ack_byte, sizeof(ack_byte));
        while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

        if (SPI_VerifyResponse(ack_byte))
        {
            char message[] = "Hello Embedded Engineer\n";
            uint8_t size_message = sizeof(message);
            
            SPI_TransmitIT(&SPI2_Handle, &size_message, sizeof(size_message));
            while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

            SPI_TransmitIT(&SPI2_Handle, (uint8_t *)(&message), sizeof(message));
            while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);
        }
        printf("IV. PRINT MESSAGE: DONE\n");


        // V. ID READ
        while (GPIO_ReadFrom_InputPin(GPIOA, GPIO_PIN_0) == CLEAR);
        delay();

        cmd = COMMAND_ID_READ;

        SPI_TransmitIT(&SPI2_Handle, &cmd, sizeof(cmd));
        while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

        SPI_ReceiveIT(&SPI2_Handle, &ack_byte, sizeof(ack_byte));
        while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

        if (SPI_VerifyResponse(ack_byte))
        {
            char id[11];

            SPI_ReceiveIT(&SPI2_Handle, (uint8_t *)(&id), sizeof(id) - 1);
            while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);
            
            id[10] = '\0';
            printf("COMMAND_ID: %s\n", id);
        }
        printf("V. ID READ: DONE\n");


        // Disable SPI2 peripheral (SPE = 0 -> NSS = 1)
        SPI_PeripheralControl(SPI2, DISABLE);

        delay();
    }

    return 0;
}


void SPI2_IRQHandler(void)
{
    SPI_IRQHandling(&SPI2_Handle);
}


void SPI_ApplicationEventCallBack(SPI_Handle_t *pSPI_Handle, SPI_AppEvent_t SPI_AppEventFlag)
{
    (void)(pSPI_Handle);

    if (SPI_AppEventFlag == SPI_APP_EVENT_TX_COMPLETE)
    {
        printf("Transmit data complete!\n");
    }
    else if (SPI_AppEventFlag == SPI_APP_EVENT_RX_COMPLETE)
    {
        printf("Receive data complete!\n");
    }
    else if (SPI_AppEventFlag == SPI_APP_EVENT_ERROR_OVR)
    {
        printf("OVR ERROR\n");
        exit(0);
    }
}


uint8_t SPI_VerifyResponse(uint8_t ack_byte)
{
    if (ack_byte == 0xF5)
        return 1;
    return 0;
}


void delay()
{
    for (uint32_t i = 0; i < 500000; i += 1);
}


void Configure_GPIO_ButtonInit(void)
{
    memset(&Button, 0, sizeof(Button));

    Button.pGPIOx = GPIOA;
    Button.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_0;
    Button.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_INPUT;

    GPIO_Init(&Button);
}


void Configure_GPIO_for_SPI(void)
{
    memset(&SPI_Pin, 0, sizeof(SPI_Pin));

    SPI_Pin.pGPIOx = GPIOB;
    SPI_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    SPI_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF5;
    SPI_Pin.GPIO_PinConfig.GPIO_PinOutputSpeed = GPIO_PIN_SPEED_HIGH;
    SPI_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_PUSHPULL;
    SPI_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_12;
    GPIO_Init(&SPI_Pin);

    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_13;
    GPIO_Init(&SPI_Pin);

    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_14;
    GPIO_Init(&SPI_Pin);

    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_15;
    GPIO_Init(&SPI_Pin);
}


void Configure_SPI2(void)
{
    memset(&SPI2_Handle, 0, sizeof(SPI2_Handle));

    SPI2_Handle.pSPIx = SPI2;

    SPI2_Handle.SPI_Config.SPI_BusConfig = SPI_BUSCONFIG_FULL_DUPLEX;
    SPI2_Handle.SPI_Config.SPI_DeviceMode = SPI_DEVICE_MODE_MASTER;
    SPI2_Handle.SPI_Config.SPI_DFF = SPI_DFF_8BITS;
    SPI2_Handle.SPI_Config.SPI_SCLKSpeed = SPI_SCLK_SPEED_DIV_8; // 2 MHz
    SPI2_Handle.SPI_Config.SPI_CPOL = SPI_CPOL_LOW;
    SPI2_Handle.SPI_Config.SPI_CPHA = SPI_CPHA_FIRST_CLK;
    SPI2_Handle.SPI_Config.SPI_SSM = SPI_SSM_DISABLE;

    SPI_Init(&SPI2_Handle);
}


void Configure_SPI2_for_Interrupt(void)
{
    NVIC_IRQ_InterruptConfig(IRQ_NO_SPI2, ENABLE);
}