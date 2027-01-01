#pragma once

#include <stdint.h>
#include "../spi_dma.hpp"


// Protothreads 
#include <pico_protothreads1_1_2/brl4_protothreads/pt_cornell_rp2040_v1_1_2.h>



#define ChanNum 4 // Number of channels, 4 input channels on our ADC

namespace ads868x
{

    enum struct Registers : uint8_t
    {
        NO_OP_REG = 0x00,           // No operation Register
        AUTOSEQUENCING = 0x01,      // Automatic adc pin channel Sequencing config (accending order)
        DEVICE_ID_REG_23_16 = 0x02, // Device ID
        RST_PWCTRL_REG_7_0 = 0x04,  // Reset and power control
        RST_PWCTRL_REG_15_8 = 0x05,
        SDI_CTL_REG_7_0 = 0x08, // SDI data input control
        SDO_CTL_REG_7_0 = 0x0C, // SDO-x data input control
        SDO_CTL_REG_15_8 = 0x0D,
        DATAOUT_CTL_REG_7_0 = 0x10, // Output data control
        DATAOUT_CTL_REG_15_8 = 0x11,
        RANGE_SEL_REG_7_0 = 0x14, // Input range selection control
        ALARM_REG_7_0 = 0x20,     // ALARM output register
        ALARM_REG_15_8 = 0x21,
        ALARM_H_TH_REG_7_0 = 0x24, // ALARM high threshold and hysteresis register
        ALARM_H_TH_REG_15_8 = 0x25,
        ALARM_H_TH_REG_31_24 = 0x27,
        ALARM_L_TH_REG_7_0 = 0x28, // ALARM low threshold register
        ALARM_L_TH_REG_15_8 = 0x29
    };

    enum struct Commands : uint8_t
    {
        NOP = 0x00,          // Send to read current 16-bit value
        CLEAR_HWORD = 0xC0,  // Any bits marked 1 in data will be set to 0 in register at those positions
        READ_HWORD = 0xC8,   // Read 16 bits from register
        READ = 0x48,         // Read 8 bits from register
        WRITE = 0xD0,        // Write 16 bits to register
        WRITE_MSBYTE = 0xD2, // Write 8 bits to register (MS Byte of data)
        WRITE_LSBYTE = 0xD4, // Write 8 bits to register (LS Byte of data)
        SET_HWORD = 0xD8     // Any bits marked 1 in data will be set to 1 in register at those positions
    };

    enum References
    {
        External = 0x0080,
        Internal = 0x0000,
    };

    enum Ranges
    {
        pm3Vref = 0x0000,    // ±3*Vref
        pm25Vref = 0x0001,   // ±2.5*Vref
        pm15Vref = 0x0002,   // ±2.5*Vref
        pm125Vref = 0x0003,  // ±1.25*Vref
        pm0625Vref = 0x0004, // ±0.625*Vref
        p3Vref = 0x0008,     // 3*Vref
        p25Vref = 0x0009,    // 2.5*Vref
        p15Vref = 0x000A,    // 1.5*Vref
        p125Vref = 0x000B    // 1.25*Vref
    };

    // ADC input channels
    enum Channels
    {
        channel0 = 0x11000000,  
        channel1 = 0x11000100,  
        channel2 = 0x11001000,  
        channel3 = 0x11001100,  
        channel4 = 0x11010000,
        channel5 = 0x11010100,    
        channel6 = 0x11011100,    
        channel7 = 0x11011100,    
    };

    const float internalReferenceVoltage = 4.096; // Internal reference value

    class ADS868X
    {
    public:
        uint16_t response;
        double voltage[ChanNum];

        bool auto_chan_sequencing = false;
        int selectedChannel = 0;



        // Constructor: Initializes with Chip Select pin, Range, Reference, and Reference Voltage
        ADS868X(SPI_DMA *dma, uint8_t cs_pin, Ranges range, References reference, double referenceVoltage);


        // Send a generic command
        struct pt send_pt;
        PT_THREAD (sendCommand(struct pt *pt, Commands command, Registers address, uint16_t data))
        {
            PT_BEGIN(pt);
            
            // Wait until channel is available to send the next command!
            if (dma_channel_is_busy(dma->dma_tx))
            {PT_WAIT_UNTIL(pt, !dma_channel_is_busy(dma->dma_tx));}


            // Prepare the command buffer
            uint8_t buff[4] = {0};
            buff[0] = static_cast<uint8_t>(command);
            buff[1] = static_cast<uint8_t>(address);
            buff[2] = (data >> 8) & 0xFF;
            buff[3] = data & 0xFF;


            
            dma->sendData(&(dma->tx_pt),buff);


            PT_END(pt);    
        }

        
        
        // Read plain ADC value (16-bit)
        static struct pt readADC_pt;
        PT_THREAD (updateADC(struct pt *pt))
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




        // Channel selection
        void selectChannel(uint8_t channel); // Manually selecting channels
        void enableAutoSequencing(uint8_t channels);
        // void enableChannel(uint8_t channel);


        // Read plain value from ADC
        int updateADC();

        // Read ADC value and convert to voltage
        double calculateADC(uint16_t buffer);

    private:
        uint8_t cs_pin;
        References reference;
        Ranges range;
        double referenceVoltage;

        SPI_DMA* dma;
        

        // Select the ADC by pulling CS low
        void selectADC();

        // Deselect the ADC by pulling CS high
        void deselectADC();
    };
}
