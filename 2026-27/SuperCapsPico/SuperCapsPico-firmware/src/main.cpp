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







int main() {
    stdio_init_all(); // Intitialize Serial Out (UART)
    setupSPI(); 

    SPI_DMA dma1(spi0, SPI0_RX, SPI0_CSN, SPI0_SCK, SPI0_TX);
    SPI_DMA dma2(spi1, SPI1_RX, SPI1_CSN, SPI1_SCK, SPI1_TX);
    





    

    
    


    printf("Starting DMAs...\n");
    // start them exactly simultaneously to avoid races (in extreme cases the FIFO could overflow)
    dma_start_channel_mask((1u << dma_tx) | (1u << dma_rx));
    printf("Wait for RX complete...\n");
    dma_channel_wait_for_finish_blocking(dma_rx);
    if (dma_channel_is_busy(dma_tx)) {
        panic("RX completed before TX");
    }




    printf("Done. Checking...");
    for (uint i = 0; i < TEST_SIZE; ++i) {
        if (rxbuf[i] != txbuf[i]) {
            panic("Mismatch at %d/%d: expected %02x, got %02x",
                  i, TEST_SIZE, txbuf[i], rxbuf[i]
            );
        }
    }

    

    printf("All good\n");

    return 0;
}