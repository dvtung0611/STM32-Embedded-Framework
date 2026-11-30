#include <stdint.h>
#include "tiny-string.h"
#include "stm32f407xx.h"
#include "gpio-driver.h"
#include "spi-driver.h"


void Configure_GPIO_for_SPI(void);
void Configure_SPI2(void);


SPI_Handle_t SPI2_Handle;


int main(void)
{
    Configure_GPIO_for_SPI();
    Configure_SPI2();

    // Enable internal NSS (required when SSM = ENABLE)
    SPI_SSIConfig(SPI2, ENABLE);

    // Enable SPI peripheral
    SPI_PeripheralControl(SPI2, ENABLE);

    char data[] = "Hello Embedded World :)\n";

    // Transmit data
    SPI_TransmitIT(&SPI2_Handle, (uint8_t *)(data), sizeof(data));
    
    // Disable SPI after transmission
    SPI_PeripheralControl(SPI2, DISABLE);
    
    while (1);

    return 0;
}


void Configure_GPIO_for_SPI(void)
{
    GPIO_Handle_t SPI_Pin;
    memset(&SPI_Pin, 0, sizeof(SPI_Pin));

    SPI_Pin.pGPIOx = GPIOB;
    SPI_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    SPI_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF5;
    SPI_Pin.GPIO_PinConfig.GPIO_PinOutputSpeed = GPIO_PIN_SPEED_HIGH;
    SPI_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_PUSHPULL;
    SPI_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    // SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_12;
    // GPIO_Init(&SPI_Pin);

    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_13;
    GPIO_Init(&SPI_Pin);

    // SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_NO_14;
    // GPIO_Init(&SPI_Pin);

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
    SPI2_Handle.SPI_Config.SPI_SCLKSpeed = SPI_SCLK_SPEED_DIV_2; // 8MHz
    SPI2_Handle.SPI_Config.SPI_CPOL = SPI_CPOL_LOW;
    SPI2_Handle.SPI_Config.SPI_CPHA = SPI_CPHA_FIRST_CLK;
    SPI2_Handle.SPI_Config.SPI_SSM = SPI_SSM_ENABLE;

    SPI_Init(&SPI2_Handle);
}