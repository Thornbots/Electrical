#pragma once


#include <stdio.h>
#include <stdlib.h>
#include "pico/stdlib.h"
#include "pico/binary_info.h"
#include "hardware/spi.h"
#include "hardware/dma.h"


class ADS8317
{

private:
    SPI_DMA spiInt;
    float voltage = 0;
    float voltRef;


public:
    ADS8317(SPI_DMA spiInt, float voltRef);

    float calculateVoltage(uint16_t buffer);
    

};





ADS8317::ADS8317(SPI_DMA spiInt, float voltRef): voltRef(voltRef), spiInt(spiInt)
{
    
}





// SPI Data type format
// uint16_t
//
// 0111 1111 1111 1111    =   vref
// 0000 0000 0000 0001    =   0 to vref
// 0000 0000 0000 0000    =   0
// 1000 0000 0000 0001    =   0 to -vref
// 1111 1111 1111 1111    =   -vref
float ADS8317::calculateVoltage(uint16_t buffer)
{

    bool negative = false;
    if (buffer >> 15) // first bit is a one, buffer is negative
    {
        negative = true;


        // Remove negative sign from value and perform voltage calculation
        // (buffer << 1) >> 1

        // Full Scale Range - Least Significant Bit equation from datasheet
        voltage = -2*voltRef * (int)((buffer << 1) >> 1)/65536;
        return voltage;
    }


    // Full Scale Range - Least Significant Bit equation from datasheet
    voltage = 2*voltRef*(int)buffer/65536; 
    return voltage;
}



