#pragma once

#include <stdio.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "pico/binary_info.h"


#include "hardware/irq.h"
#include "hardware/spi.h"
#include "hardware/dma.h"


// Protothreads
#include <pico_protothreads1_1_2/brl4_protothreads/pt_cornell_rp2040_v1_1_2.h>



#define Debug // Enable Debug Printing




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



#define DEFAULT_SIZE 16 // Default RX and TX transfer sizes 




// SPI DMA Code Example
// https://github.com/raspberrypi/pico-examples/blob/master/spi/spi_dma/spi_dma.c



class SPI_DMA
{

private:

// SPI vars
spi_inst_t* spiChannel = spi0;


// Pins
int rx;
int csn;
int sck;
int tx;



// DMA Interface Configs
dma_channel_config dma_tx_conf = dma_channel_get_default_config(dma_tx); // dma channe
dma_channel_config dma_rx_conf = dma_channel_get_default_config(dma_rx); // dma channe

// Transfer size for DMA
int rxBits = DEFAULT_SIZE;
int txBits = DEFAULT_SIZE;
    





public:


// Grab some unused DMA channels
const int dma_tx = dma_claim_unused_channel(true);
const int dma_rx = dma_claim_unused_channel(true);

uint8_t* rxbuf; // Allocated Memory Buffer for receiving data 
bool isBusy = false; // Not actively sending and receiving data




SPI_DMA(spi_inst_t* spiChannel, int rx, int csn, int sck, int tx);
~SPI_DMA();




// Set SPI send to loopback to DMA receive for testing
void setLoopback();
bool isChannelBusy();


// Copy incoming SPI data to buffer
void handleRX(); 
// int sendData(uint8_t* buffer);


// DMA configuration
void setTransferBufferSize(int bits);
void setReceivingBufferSize(int bits);


// Set CSN pin status for sending data
void selectADC();
void deselectADC();


struct pt tx_pt;
PT_THREAD (sendData(struct pt *pt, uint8_t* buffer))
{
    PT_BEGIN(pt);

    #ifdef Debug 
    if (dma_channel_is_busy(dma_tx))
    {printf("Data already sending on: "); printf((spiChannel == spi0 ? "spi0 \n" : "spi1 \n"));}
    #endif


    // Select ADC (csn pin)
    selectADC();


    // Update DMA to use transfer buffer
    dma_channel_configure(dma_tx, &dma_tx_conf,
                            &spi_get_hw(spiChannel)->dr, // write address
                            buffer, // read address
                            txBits, // number of bits to send
                            false); // don't start yet


    // Copy Data to SPI w/ DMA
    dma_start_channel_mask((1u << dma_tx));
    PT_WAIT_UNTIL(pt, !dma_channel_is_busy(dma_tx));


    // Deselect ADC (csn pin)
    deselectADC();



    #ifdef Debug 
        printf("Finished Sending Data on  "); printf((spiChannel == spi0 ? "spi0 \n" : "spi1 \n")); 
    #endif


    PT_END(pt);
}

};




void setupSPI();



