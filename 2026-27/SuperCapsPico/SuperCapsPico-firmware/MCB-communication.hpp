#include <stdio.h>
#include "pico/stdlib.h"
#include <stdint.h>  // For uint16_t
#include "hardware/uart.h"




#define UART_ID uart0
#define BAUD_RATE 115200





class MCB_SPI
{
private:

int txPin = 0;
int rxPin = 1;

    
public:
    MCB_SPI();
    MCB_SPI(int txPin, int rxPin);
    ~MCB_SPI();

    void reportSensorReading(int channelID, float voltage); // channels 0 - 7 across both ADCs

};




MCB_SPI::MCB_SPI() 
{
}


MCB_SPI::MCB_SPI(int txPin, int rxPin) : txPin(txPin), rxPin(rxPin)
{
     // Set up our UART with the required speed.
    uart_init(UART_ID, BAUD_RATE);

    // Set the TX and RX pins by using the function select on the GPIO
    // Set datasheet for more information on function select
    gpio_set_function(txPin, GPIO_FUNC_UART);
    gpio_set_function(rxPin, GPIO_FUNC_UART);

}


MCB_SPI::~MCB_SPI()
{
}






void MCB_SPI::reportSensorReading(int channelID, float voltage) // channels 0 - 7 across both ADCs
{

    

}





// UART SEND DATA EXAMPLE
/*

   // Use some the various UART functions to send out data
    // In a default system, printf will also output via the default UART

    // Send out a character without any conversions
    uart_putc_raw(UART_ID, 'A');

    // Send out a character but do CR/LF conversions
    uart_putc(UART_ID, 'B');

    // Send out a string, with CR/LF conversions
    uart_puts(UART_ID, " Hello, UART!\n");

*/