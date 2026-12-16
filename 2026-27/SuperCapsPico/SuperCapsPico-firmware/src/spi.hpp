#pragma once


#include <stdio.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "pico/binary_info.h"
#include "hardware/spi.h"
#include "hardware/dma.h"

void setupSPI()
{
    // Setup First SPI interface
    // Enable SPI at 1 MHz and connect to GPIOs
    spi_init(spi_default, 1000 * 1000);
    gpio_set_function(SPI0_RX, GPIO_FUNC_SPI);
    gpio_init(SPI0_CSN);
    gpio_set_function(SPI0_SCK, GPIO_FUNC_SPI);
    gpio_set_function(SPI0_TX, GPIO_FUNC_SPI);


    // Setup Second SPI interface
    // Enable SPI at 1 MHz and connect to GPIOs
    spi_init(spi_default, 1000 * 1000);
    gpio_set_function(SPI1_RX, GPIO_FUNC_SPI);
    gpio_init(SPI1_CSN);
    gpio_set_function(SPI1_SCK, GPIO_FUNC_SPI);
    gpio_set_function(SPI1_TX, GPIO_FUNC_SPI);




    // Make the SPI pins available to picotool
    bi_decl(bi_3pins_with_func(SPI0_RX, PICO_DEFAULT_SPI_TX_PIN, PICO_DEFAULT_SPI_SCK_PIN, GPIO_FUNC_SPI));
    bi_decl(bi_3pins_with_func(SPI1_RX, PICO_DEFAULT_SPI_TX_PIN, PICO_DEFAULT_SPI_SCK_PIN, GPIO_FUNC_SPI));


    // Make the CS pin available to picotool
    bi_decl(bi_1pin_with_name(SPI0_RX, "SPI CS"));
    bi_decl(bi_1pin_with_name(SPI1_RX, "SPI CS"));
}



void SPIsend()
{

}


void SPIreceive()
{

}