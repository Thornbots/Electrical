// Standard Libraries
#include <stdio.h>
#include "stdint.h"  // For uint16_t


// RPI PICO libraries
#include "pico/stdlib.h"
#include "pico/binary_info.h"
#include "hardware/spi.h"
#include "hardware/dma.h"




// Protothreads
#include <pico_protothreads1_1_2/brl4_protothreads/pt_cornell_rp2040_v1_1_2.h>

// Custom Libraries
#include "spi_dma.hpp"
#include "ADS8684/ADS868X.h" // Modified Opensource Library
#include "MCB-communication.hpp"



// Forward Function Declarations
void setupInteruptsSPI();
void loop();



#define Debug // Enable Debug Printing



// Communication with Type-C MCB microcontroller
MCB_SPI mcbCOM{};


// SPI DMA interfaces for ADS8137 Objects
SPI_DMA dma0{spi0, SPI0_RX, SPI0_CSN, SPI0_SCK, SPI0_TX};
SPI_DMA dma1{spi1, SPI1_RX, SPI1_CSN, SPI1_SCK, SPI1_TX};


// External Analog - Digital Converters
//ADS868X(SPI_DMA dma, uint8_t cs_pin, Ranges range, References reference, double referenceVoltage);
ads868x::ADS868X adc0 (&dma0, SPI0_CSN, ads868x::pm3Vref, ads868x::External, 2.4);
ads868x::ADS868X adc1 (&dma1, SPI1_CSN, ads868x::pm3Vref, ads868x::External, 2.4);






int main() {
    stdio_init_all(); // Intitialize Serial Out (UART)
    setupSPI(); 
    setupInteruptsSPI();



    // Enable auto channel sequencing on all ADCs (cycles between each pin)
    adc0.enableAutoSequencing(0b11111111); 
    adc1.enableAutoSequencing(0b11111111); 

    


    // while(true)
    // {loop();}
}


// IMPORTANT AAAAAAAAHHHHH
// Check the datasheet for the default address, use that and configure any prefered address of the SPI interface
// or nothing will get received by the ADC








void loop(){


    if (adc0.updateADC(&adc0.readADC_pt) == PT_ENDED) 
    {
        // ADC was updated
        // Send Sensor Reading to MCB
        int SelectedChannel = (adc0.selectedChannel == 0 ? ChanNum : adc0.selectedChannel - 1); // Last Updated Channel (update adc cycles the index each time it's run, we need to go one back)
        mcbCOM.reportSensorReading(SelectedChannel, adc0.voltage[SelectedChannel]);
    }
    
    
    if (adc1.updateADC(&adc0.readADC_pt) == PT_ENDED) 
    {
        // ADC was updated
        // Send Sensor Reading to MCB
        int SelectedChannel = (adc0.selectedChannel == 0 ? ChanNum : adc0.selectedChannel - 1) + 4; // Last Updated Channel (update adc cycles the index each time it's run, we need to go one back)
        mcbCOM.reportSensorReading(SelectedChannel, adc0.voltage[SelectedChannel]);
    }
    

}










// Manual SPI interupts
// (Due to expected function type, the interupt has to be pointing to a function outside the class structue)
void SPI0_Interupt(){
    dma0.handleRX();
}

void SPI1_Interupt(){
    dma1.handleRX();
}


void setupInteruptsSPI(){

    #ifdef Debug
    printf("Setting Up SPI Interupts \n");
    #endif

    // SPI-0 RX Interupt 
    irq_set_exclusive_handler(SPI0_IRQ, SPI0_Interupt);
    irq_set_enabled(SPI0_IRQ, true);

    // SPI-1 RX Interupt
    irq_set_exclusive_handler(SPI1_IRQ, SPI1_Interupt);
    irq_set_enabled(SPI1_IRQ, true);
}