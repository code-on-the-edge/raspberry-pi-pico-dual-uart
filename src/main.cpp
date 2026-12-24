#include "pico/stdlib.h"    // Standard Raspberry Pi Pico SDK functions
#include "hardware/uart.h"  // UART hardware configuration and communication
#include "hardware/irq.h"   // Hardware interrupt configuration and management
#include <stdio.h>          // Standard input/output functions (printf)


//==============================================================================
// UART Configuration
//==============================================================================

// Define the two hardware UART peripherals
#define UART0_ID uart0
#define UART1_ID uart1

// Configure both UART peripherals for 115200 baud, 8N1
#define BAUD_RATE 115200           // Communication speed in bits per second
#define DATA_BITS 8                // Number of data bits per frame
#define STOP_BITS 1                // Number of stop bits per frame
#define PARITY    UART_PARITY_NONE // Disable parity checking

// UART0 GPIO pin assignments
#define UART0_TX_PIN 0             // GPIO 0 - Transmit
#define UART0_RX_PIN 1             // GPIO 1 - Receive

// UART1 GPIO pin assignments
#define UART1_TX_PIN 4             // GPIO 4 - Transmit
#define UART1_RX_PIN 5             // GPIO 5 - Receive


//==============================================================================
// Global Variables
//==============================================================================

// Counters to track the total number of bytes received by each UART.
// The volatile keyword ensures the compiler performs the memory accesses
// because these variables are modified by interrupt service routines.
static volatile uint32_t chars_rxed0 = 0;
static volatile uint32_t chars_rxed1 = 0;

// Store the most recently received byte for each UART.
// These variables are also used to transmit data from the main loop.
// Initialize both variables to 0x01.
static volatile uint8_t uart0_data = 0x01;
static volatile uint8_t uart1_data = 0x01;


//==============================================================================
// UART0 Receive Interrupt Service Routine (ISR)
//==============================================================================

// This function is called when UART0 generates a receive interrupt.
void on_uart0_rx() {

    // Continue reading until the UART0 receive FIFO is empty.
    // Multiple bytes may be available during a single interrupt.
    while (uart_is_readable(UART0_ID)) {

        // Read one byte from the UART0 receive FIFO
        uart0_data = uart_getc(UART0_ID);

        // Display the received byte in hexadecimal format
        printf("UART0 RX Interrupt: Received char: 0x%x\n", uart0_data);

        // Increment the total number of bytes received by UART0
        chars_rxed0++;
    }
}


//==============================================================================
// UART1 Receive Interrupt Service Routine (ISR)
//==============================================================================

// This function is called when UART1 generates a receive interrupt.
void on_uart1_rx() {

    // Continue reading until the UART1 receive FIFO is empty.
    // Multiple bytes may be available during a single interrupt.
    while (uart_is_readable(UART1_ID)) {

        // Read one byte from the UART1 receive FIFO
        uart1_data = uart_getc(UART1_ID);

        // Display the received byte in hexadecimal format
        printf("UART1 RX Interrupt: Received char: 0x%x\n", uart1_data);

        // Increment the total number of bytes received by UART1
        chars_rxed1++;
    }
}


//==============================================================================
// UART0 Initialization
//==============================================================================

void init_uart0() {

    // Initialize the UART0 hardware peripheral and configure its baud rate
    uart_init(UART0_ID, BAUD_RATE);

    // Configure the GPIO multiplexer to assign UART functionality
    // to the selected transmit and receive pins.
    gpio_set_function(UART0_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(UART0_RX_PIN, GPIO_FUNC_UART);

    // Disable hardware flow control.
    // First false  - Disable Clear To Send (CTS)
    // Second false - Disable Request To Send (RTS)
    uart_set_hw_flow(UART0_ID, false, false);

    // Configure the UART frame format (8N1)
    uart_set_format(
        UART0_ID,   // UART peripheral
        DATA_BITS,  // 8 data bits
        STOP_BITS,  // 1 stop bit
        PARITY      // No parity
    );

    // Enable the transmit and receive First-In, First-Out (FIFO) buffers.
    // This allows multiple bytes to be buffered in hardware before
    // the CPU needs to service them.
    uart_set_fifo_enabled(UART0_ID, true);

    // Register the interrupt service routine for the UART0 interrupt.
    // The exclusive handler assigns a single handler to this IRQ.
    irq_set_exclusive_handler(UART0_IRQ, on_uart0_rx);

    // Enable the UART0 interrupt in the CPU's interrupt controller
    irq_set_enabled(UART0_IRQ, true);

    // Configure the UART peripheral's interrupt sources.
    // true  - Enable receive (RX) interrupts
    // false - Disable transmit (TX) interrupts
    uart_set_irq_enables(UART0_ID, true, false);
}


//==============================================================================
// UART1 Initialization
//==============================================================================

void init_uart1() {

    // Initialize the UART1 hardware peripheral and configure its baud rate
    uart_init(UART1_ID, BAUD_RATE);

    // Configure the GPIO multiplexer to assign UART functionality
    // to the selected transmit and receive pins.
    gpio_set_function(UART1_TX_PIN, GPIO_FUNC_UART);
    gpio_set_function(UART1_RX_PIN, GPIO_FUNC_UART);

    // Disable hardware flow control.
    // First false  - Disable Clear To Send (CTS)
    // Second false - Disable Request To Send (RTS)
    uart_set_hw_flow(UART1_ID, false, false);

    // Configure the UART frame format (8N1)
    uart_set_format(
        UART1_ID,   // UART peripheral
        DATA_BITS,  // 8 data bits
        STOP_BITS,  // 1 stop bit
        PARITY      // No parity
    );

    // Enable the transmit and receive hardware FIFO buffers
    uart_set_fifo_enabled(UART1_ID, true);

    // Register the interrupt service routine for the UART1 interrupt
    irq_set_exclusive_handler(UART1_IRQ, on_uart1_rx);

    // Enable the UART1 interrupt in the CPU's interrupt controller
    irq_set_enabled(UART1_IRQ, true);

    // Configure the UART peripheral's interrupt sources.
    // true  - Enable receive (RX) interrupts
    // false - Disable transmit (TX) interrupts
    uart_set_irq_enables(UART1_ID, true, false);
}


//==============================================================================
// Main Function
//==============================================================================

int main() {

    // Initialize all enabled standard I/O interfaces.
    // USB serial output is configured through CMakeLists.txt.
    stdio_init_all();

    // Initialize both hardware UART peripherals and their interrupts
    init_uart0();
    init_uart1();

    // Allow time for the USB serial connection to be established
    sleep_ms(2000);

    // Display the program startup message
    printf("Dual UART Interrupt Test\n");

    // Main application loop
    while (true) {

        // Display the data intended for transmission from each UART
        printf("Transmitting data: UART0: 0x%x | UART1: 0x%x\n",
               uart0_data, uart1_data);

        // Transmit one raw byte from each UART peripheral.
        // uart_putc_raw() sends the byte without newline translation.
        //
        // UART0 TX (GPIO 0) --> UART1 RX (GPIO 5)
        // UART1 TX (GPIO 4) --> UART0 RX (GPIO 1)
        uart_putc_raw(UART0_ID, uart0_data);
        uart_putc_raw(UART1_ID, uart1_data);

        // Allow time for both UART peripherals to transmit and receive data.
        // The receive interrupt handlers execute independently of this delay.
        sleep_ms(10);

        // Display the latest byte received by UART0 and its receive count
        printf(
            "UART0 RX: 0x%x | Count: %lu\n",
            uart0_data,
            (unsigned long)chars_rxed0
        );

        // Display the latest byte received by UART1 and its receive count
        printf(
            "UART1 RX: 0x%x | Count: %lu\n",
            uart1_data,
            (unsigned long)chars_rxed1
        );

        // Increment both data values for the next transmission.
        // Since these are unsigned 8-bit integers, they automatically
        // wrap around from 0xFF to 0x00.
        uart0_data++;
        uart1_data++;

        printf("UART0 TX incremented to: 0x%x | UART1 TX incremented to: 0x%x\n",
               uart0_data, uart1_data);

        // Separate each transmission cycle in the serial terminal
        printf("-------------------------\n");
        
        // Wait one second before starting the next transmission cycle.
        // UART receive interrupts remain enabled during this delay.
        sleep_ms(1000);
    }
}