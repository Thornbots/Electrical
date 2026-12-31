#include "spi_dma.hpp"

// Standard Includes
#include <stdio.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "pico/binary_info.h"


#include "hardware/spi.h"
#include "hardware/dma.h"


// Protothreads
#include <pico_protothreads1_1_2/brl4_protothreads/pt_cornell_rp2040_v1_1_2.h>




// Manually defining types.. because std int library include isn't working.. apparently?
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;





// Constructor
SPI_DMA::SPI_DMA(spi_inst_t* spiChannel, int rx, int csn, int sck, int tx): spiChannel(spiChannel), rx(rx), csn(csn), sck(sck), tx(tx)
{
    #ifdef Debug
    printf("Setting Up DMA SPI Interface \n");
    printf("Rx: %d \n", rx);
    printf("Tx: %d \n", rx);
    printf("Rx: %d \n", rx);
    printf("Rx: %d \n", rx);
    #endif


    rxbuf = new uint8_t[DEFAULT_SIZE];
    PT_INIT(&tx_pt);

    
    // Configure SPI
    spi_init(spiChannel, 1000*1000);
    gpio_set_function(rx, GPIO_FUNC_SPI);
    gpio_set_function(csn,   GPIO_FUNC_SIO);
    gpio_set_function(sck,  GPIO_FUNC_SPI);
    gpio_set_function(tx, GPIO_FUNC_SPI);
    gpio_init(csn);

    // Chip select is active-low, so we'll initialise it to a driven-high state
    gpio_set_dir(csn, GPIO_OUT);
    gpio_put(csn, 1);



    
    // Configure DMA
    #ifdef Debug 
        printf("Configure TX DMA for spiChannel: "); printf((spiChannel == spi0 ? "spi0 \n" : "spi1 \n"));
    #endif

    // Configure the TX DMA interface (buffer is null, buffer is set by sendData() function)
    channel_config_set_transfer_data_size(&dma_tx_conf, DMA_SIZE_8); // 8 bit transfer size
    channel_config_set_dreq(&dma_tx_conf, spi_get_dreq(spiChannel, true));
    dma_channel_configure(dma_tx, &dma_tx_conf,
                        &spi_get_hw(spiChannel)->dr, // write address
                        nullptr, // read address
                        DEFAULT_SIZE, // number of bits to send
                        false); // don't start yet





    // We set the inbound DMA to transfer from the SPI receive FIFO to a memory buffer paced by the SPI RX FIFO DREQ
    // We configure the read address to remain unchanged for each element, but the write
    // address to increment (so data is written throughout the buffer)
    #ifdef Debug 
        printf("Configure RX DMA for spiChannel: "); printf((spiChannel == spi0 ? "spi0 \n" : "spi1 \n"));
    #endif

    channel_config_set_transfer_data_size(&dma_rx_conf, DMA_SIZE_8); // 8 bit transfer size
    channel_config_set_dreq(&dma_rx_conf, spi_get_dreq(spiChannel, false));
    channel_config_set_read_increment(&dma_rx_conf, false);
    channel_config_set_write_increment(&dma_rx_conf, true);
    dma_channel_configure(dma_rx, &dma_rx_conf,
                        rxbuf, // write address
                        &spi_get_hw(spiChannel)->dr, // read address
                        DEFAULT_SIZE, // number of bits to receive
                        false); // don't start yet
                        
}





// Deconstructor
SPI_DMA::~SPI_DMA()
{
    dma_channel_unclaim(dma_tx);
    dma_channel_unclaim(dma_rx);
}













// ---------------------------------------------------
// DMA Interface Configuration Methods 
// ---------------------------------------------------

// Set SPI out to loop back to spi in for testing
void SPI_DMA::setLoopback()
{
    // SPI Loopback Testing
    hw_set_bits(&spi_get_hw(spi_default)->cr1, SPI_SSPCR1_LBM_BITS);
}



// update buffer size and DMA config to the new transfer size
void SPI_DMA::setTransferBufferSize(int bits){
    txBits = bits;

    // Bits to tranfer updates the dma_channel_configure on running the sendData function 
}


// update buffer size and DMA config to the new receiving size
void SPI_DMA::setReceivingBufferSize(int bits){
    rxBits = bits;
    //rxbuf = new uint8_t[bits];
    rxbuf = (uint8_t*)malloc(bits);

    dma_channel_configure(dma_rx, &dma_rx_conf,
                        rxbuf, // write address
                        &spi_get_hw(spiChannel)->dr, // read address
                        bits, // number of bits to receive
                        false); // don't start yet
}









// ---------------------------------------------------
// Send and Receive Data
// ---------------------------------------------------

//dma_start_channel_mask((1u << dma_tx) | (1u << dma_rx));


// Hardware Interupt 
// Copy incoming SPI data to buffer
void SPI_DMA::handleRX(){
    #ifdef Debug 
        printf("Received Data on  "); printf((spiChannel == spi0 ? "spi0 \n" : "spi1 \n")); 
    #endif


    // Copy Data to Receiving Buffer (rxbuff) w/ DMA
    dma_start_channel_mask((1u << dma_rx));
    


    #ifdef Debug 
        dma_channel_wait_for_finish_blocking(dma_rx);
        printf("Data finished being received! \n");  
    #endif
}








bool SPI_DMA::isChannelBusy()
{
    return dma_channel_is_busy(dma_tx) | dma_channel_is_busy(dma_rx);
}



// Select the ADC by pulling CS low
void SPI_DMA::selectADC()
{
    gpio_put(csn, false);
}




// Deselect the ADC by pulling CS high
void SPI_DMA::deselectADC()
{
    gpio_put(csn, true);
    
}















// ---------------------------------------------------
// SPI interface setup
// ---------------------------------------------------

// Setup RPI pico SPI pinouts
void setupSPI()
{
    #ifdef Debug
    printf("Setting Up SPI");
    #endif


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



