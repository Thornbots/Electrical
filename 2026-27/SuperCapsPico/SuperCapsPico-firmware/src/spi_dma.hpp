#pragma once


#include <stdio.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "pico/binary_info.h"


#include "hardware/spi.h"
#include "hardware/dma.h"


// RPI PICO SPI pinouts
// ------------------------
#define SPI0_RX 16
#define SPI0_CSN 17
#define SPI0_SCK 18
#define SPI0_TX 19

#define SPI1_RX 13
#define SPI1_CSN 14
#define SPI1_SCK 15
#define SPI1_TX 16




#define TEST_SIZE 1024






class SPI_DMA
{
private:
    const int dmaChannel = dma_claim_unused_channel(true); 
    spi_inst_t* spiChannel = spi0;
    

    // Grab some unused dma channels
    const int dma_tx = dma_claim_unused_channel(true);
    const int dma_rx = dma_claim_unused_channel(true);


    int rx;
    int csn;
    int sck;
    int tx;



public:
    SPI_DMA(spi_inst_t* spiChannel, int rx, int csn, int sck, int tx);
   
    ~SPI_DMA();


    // Set SPI send to loopback to DMA receive for testing
    void setLoopback();
    
};




// Constructor
SPI_DMA::SPI_DMA(spi_inst_t* spiChannel, int rx, int csn, int sck, int tx): spiChannel(spiChannel), rx(rx), csn(csn), sck(sck), tx(tx)
{
    printf("Configure TX DMA for spiChannel: "); printf((spiChannel == spi0 ? "spi0 \n" : "spi1 \n"));

    dma_channel_config c = dma_channel_get_default_config(dma_tx);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_8);
    channel_config_set_dreq(&c, spi_get_dreq(spiChannel, true));
    dma_channel_configure(dma_tx, &c,
                        &spi_get_hw(spiChannel)->dr, // write address
                        txbuf, // read address
                        TEST_SIZE, // element count (each element is of size transfer_data_size)
                        false); // don't start yet





    // We set the inbound DMA to transfer from the SPI receive FIFO to a memory buffer paced by the SPI RX FIFO DREQ
    // We configure the read address to remain unchanged for each element, but the write
    // address to increment (so data is written throughout the buffer)

    printf("Configure RX DMA for spiChannel: "); printf((spiChannel == spi0 ? "spi0 \n" : "spi1 \n"));
    
    c = dma_channel_get_default_config(dma_rx);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_8);
    channel_config_set_dreq(&c, spi_get_dreq(spiChannel, false));
    channel_config_set_read_increment(&c, false);
    channel_config_set_write_increment(&c, true);
    dma_channel_configure(dma_rx, &c,
                        rxbuf, // write address
                        &spi_get_hw(spiChannel)->dr, // read address
                        TEST_SIZE, // element count (each element is of size transfer_data_size)
                        false); // don't start yet
}



// Deconstructor
SPI_DMA::~SPI_DMA()
{
    dma_channel_unclaim(dma_tx);
    dma_channel_unclaim(dma_rx);
}





// Set SPI out to loop back to spi in for testing
void SPI_DMA::setLoopback()
{
    // SPI Loopback Testing
    hw_set_bits(&spi_get_hw(spi_default)->cr1, SPI_SSPCR1_LBM_BITS);

    static int8_t txbuf[TEST_SIZE];
    static int8_t rxbuf[TEST_SIZE];
    for (int i = 0; i < TEST_SIZE; ++i) {
        txbuf[i] = rand();
    }
}












// Setup RPI pico SPI pinouts
void setupSPI()
{
    // Setup First SPI interface
    // Enable SPI at 1 MHz and connect to GPIOs
    spi_init(spi0, 1000 * 1000);
    gpio_set_function(SPI0_RX, GPIO_FUNC_SPI);

    gpio_init(SPI0_CSN);
    gpio_set_function(SPI0_SCK, GPIO_FUNC_SPI);
    gpio_set_function(SPI0_TX, GPIO_FUNC_SPI);




    // Setup Second SPI interface
    // Enable SPI at 1 MHz and connect to GPIOs
    spi_init(spi1, 1000 * 1000);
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

