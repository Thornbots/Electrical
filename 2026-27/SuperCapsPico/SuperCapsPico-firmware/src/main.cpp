#include <stdio.h>
#include <stdlib.h>


#include "pico-sdk-2.3.1/src/host/pico_stdio/include/pico/stdio.h"
#include "pico/stdlib.h"
#include "pico/binary_info.h"
#include "hardware/spi.h"
#include "hardware/dma.h"


#include "spi_dma.hpp"
#include "ADS8317.hpp"



// Pinout Definitions
// #define SPI0_RX 16
// #define SPI0_CSN 17
// #define SPI0_SCK 18
// #define SPI0_TX 19

// #define SPI1_RX 13
// #define SPI1_CSN 14
// #define SPI1_SCK 15
// #define SPI1_TX 16



// SPI DMA interfaces for ADS8137 Objects
SPI_DMA dma0{spi0, SPI0_RX, SPI0_CSN, SPI0_SCK, SPI0_TX};
SPI_DMA dma1{spi1, SPI1_RX, SPI1_CSN, SPI1_SCK, SPI1_TX};


// External Analog - Digital Converters
ADS8317 adc0{dma0, 2.5};
ADS8317 adc1{dma1, 2.5};


int main() {
    stdio_init_all(); // Intitialize Serial Out (UART)

    setupSPI(); 
    setupInteruptsSPI();
}







// Manual SPI interupts
// (Due to expected function type, the interupt has to be pointing to a function outside the class structue)
void setupInteruptsSPI(){
    // SPI-0 RX Interupt 
    irq_set_exclusive_handler(SPI0_IRQ, SPI0_Interupt);
    irq_set_enabled(SPI0_IRQ, true);

    // SPI-1 RX Interupt
    irq_set_exclusive_handler(SPI1_IRQ, SPI1_Interupt);
    irq_set_enabled(SPI1_IRQ, true);
}


void SPI0_Interupt(){
    dma0.handleRX();
}

void SPI1_Interupt(){
    dma1.handleRX();
}