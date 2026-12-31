#include <stdio.h>
#include "math.h"

#include "pico/stdlib.h"
#include <stdint.h>  // For uint16_t


#include "ADS868X.h" // Include the renamed header file
#include "../spi_dma.hpp"

// Protothreads
#include <pico_protothreads1_1_2/brl4_protothreads/pt_cornell_rp2040_v1_1_2.h>




// Manually defining types.. because std int library include isn't working.. apparently?
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;





using namespace ads868x;

// Main constructor
ADS868X::ADS868X(SPI_DMA* dma, uint8_t cs_pin, Ranges range, References reference, double referenceVoltage)
    : cs_pin(cs_pin), range(range), reference(reference), referenceVoltage(referenceVoltage), dma(dma)
{
    #ifdef Debug
    printf("Setting Up ADS868X object \n");
    printf("cs_pin : %d \n", cs_pin);
    printf("ref voltage : %0.3f \n", referenceVoltage);
    #endif



    PT_INIT(&send_pt);

    // Check for invalid internal reference voltage
    if (reference == References::Internal && referenceVoltage != internalReferenceVoltage)
    {
        // Handle the error (you can choose to return or set a flag)
        // For Arduino, typically using Serial or a return code for error handling
        printf("Invalid Internal Reference Voltage");
        return;
    }

    // Initialize SPI
    //SPI.begin();
    


    // Set the Chip Select pin as output and deselect the ADC initially
    gpio_init(cs_pin);
    gpio_set_dir(cs_pin, GPIO_OUT);
    deselectADC();

    // Set SPI settings
    //SPI.beginTransaction(SPISettings(16000000, MSBFIRST, SPI_MODE0));

    // Set the ADS to the requested range and reference
    uint16_t command = range | reference;

    do
    {
        sendCommand(&send_pt, Commands::WRITE, Registers::RANGE_SEL_REG_7_0, command);
        sleep_ms(10); // Delay to ensure the command is processed
        sendCommand(&send_pt, Commands::READ_HWORD, Registers::RANGE_SEL_REG_7_0, 0x0000);
        sendCommand(&send_pt, Commands::NOP, Registers::NO_OP_REG, 0x0000);
        sleep_ms(10);
    } while (command != response);

    sendCommand(&send_pt, Commands::NOP, Registers::NO_OP_REG, 0x0000);
}





// Read plain ADC value (16-bit)
static struct pt readADC_pt;
int ADS868X::updateADC()
{

    #ifdef Debug
    printf("Updating ADC voltage \n");
    #endif

    // Currently Handling a task, wait until it's done
    if (dma->isBusy || dma->isChannelBusy())
    {return 0;}

    

    dma->isBusy = true;
    sendCommand(&send_pt, Commands::NOP, Registers::NO_OP_REG, 0x0000);

    #ifdef Debug
    printf("Sent ADC voltage request \n");
    #endif
    

    PT_BEGIN(&readADC_pt);

    PT_WAIT_UNTIL(&readADC_pt, !dma_channel_is_busy(dma->dma_rx)); // wait until data is being received
    PT_WAIT_UNTIL(&readADC_pt, dma_channel_is_busy(dma->dma_rx)); // wait until data is finished being received

    #ifdef Debug
    printf("Received ADC voltage response \n");
    #endif

    response = ((dma->rxbuf[1] << 8) | dma->rxbuf[0]);
    calculateADC(response);
    dma->isBusy = false;
    PT_END(&readADC_pt); 
}




// Read ADC value and convert it to voltage
double ADS868X::calculateADC(uint16_t buffer)
{
    #ifdef Debug
    printf("Calculating ADC voltage reading \n");
    #endif
    
    double val = static_cast<double>(buffer);
    double scalefactor = 0.0;

    // Calculate scale factor based on range
    switch (this->range)
    {
    case pm3Vref:
    case p3Vref:
        scalefactor = referenceVoltage * 3 / 65535.0;
        break;
    case pm25Vref:
    case p25Vref:
        scalefactor = referenceVoltage * 2.5 / 65535.0;
        break;
    case pm15Vref:
    case p15Vref:
        scalefactor = referenceVoltage * 1.5 / 65535.0;
        break;
    case pm125Vref:
    case p125Vref:
        scalefactor = referenceVoltage * 1.25 / 65535.0;
        break;
    case pm0625Vref:
        scalefactor = referenceVoltage * 0.625 / 65535.0;
        break;
    default:
        printf("Invalid Range");
        return 0.0;
    }

    // Adjust for bipolar ranges
    switch (range)
    {
    case pm3Vref:
    case pm25Vref:
    case pm15Vref:
    case pm125Vref:
    case pm0625Vref:
        val -= 32768; // Center at 0 for bipolar ranges
        scalefactor *= 2;
        break;
    case p3Vref:
    case p25Vref:
    case p15Vref:
    case p125Vref:
        // Unipolar, no additional scaling needed
        break;
    default:
        printf("Invalid Range");
        return 0.0;
    }

    // Return the scaled value
    voltage[selectedChannel] = val * scalefactor;



    // Increment to next channel, auto channel sequencing
    if (auto_chan_sequencing)
    {
        selectedChannel += 1;
        if (selectedChannel < ChanNum)
        {selectedChannel = 0;}
    }
    

    #ifdef Debug
    printf("ADC pin %d ", selectedChannel+1);
    printf("has voltage of %0.5f ", voltage[selectedChannel]);
    #endif
  

    return voltage[selectedChannel];
}



// Channel selection
// ------------------------------------------------------------------------

//  In manual mode (MAN_Ch_n), the channel is selected for every sample via a register write
void ADS868X::selectChannel(uint8_t channel){
    auto_chan_sequencing = false;
    sendCommand(&send_pt, Commands::WRITE_MSBYTE, Registers::NO_OP_REG, channel);
    sendCommand(&send_pt, Commands::WRITE_MSBYTE, Registers::AUTOSEQUENCING,  0x00000000); // Disable Auto Sequencing
}

// Each bit indicates the enabled status of channels 0-7
void ADS868X::enableAutoSequencing(uint8_t channels){
    auto_chan_sequencing = true;
    sendCommand(&send_pt, Commands::WRITE_MSBYTE, Registers::AUTOSEQUENCING,  channels);
}







// Select the ADC by pulling CS low
void ADS868X::selectADC()
{
    gpio_set_dir(cs_pin, false);
}




// Deselect the ADC by pulling CS high
void ADS868X::deselectADC()
{
    gpio_set_dir(cs_pin, true);
}
