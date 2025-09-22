#if defined(__PLATFORM_NT9853X__) && defined(_SUPPORT_NFC_)

#ifndef __NFC_FM17622_H__
#define __NFC_FM17622_H__

#include <string>

#define DEV_NAME "/dev/i2c-1"   
#define NPD_GROUPNUM 0          
#define NPD_BITNUM 23           
#define READER_I2C_ADDRESS 0x28 

#define TX1_TX2_CW_DISABLE 0
#define TX1_TX2_CW_ENABLE 3
#define RXGAIN_A 5    
#define GSNON_A 15    
#define GSP_A 63      
#define COLLLEVEL_A 4 
#define MINLEVEL_A 8  
#define CMD_SOFT_RESET 0x0F
#define CMD_IDLE 0x00
#define JBIT_FLUSHFIFO 0x80 /*Clears FIFO buffer if set to 1 */
#define CMD_TRANSCEIVE 0x0C
#define JBIT_TX1RFEN 0x01 /*Switches the driver for Tx1 pin on. */
#define JBIT_TX2RFEN 0x02 /*Switches the driver for Tx2 pin on. */

#define JREG_COMMAND 0x01    // Contains Command bits, PowerDown bit and bit to switch receiver off.
#define JREG_TXAUTO 0x15     // Contains bits to automatically switch on/off the Rf and to do the collission avoidance and the initial rf-on.
#define JREG_GSN 0x27        // Contains the conductance and the modulation settings for the N-MOS transistor during active modulation (no load modulation setting!).
#define JREG_CWGSP 0x28      // Contains the conductance for the P-Mos transistor.
#define JREG_CONTROL 0x0C    // Contains information about last received bits, Initiator mode bit, bit to copy NFCID to FIFO and to Start and stopthe Timer unit.
#define JREG_RFCFG 0x26      // Contains sensitivity of Rf Level detector, the receiver gain factor and the RfLevelAmp.
#define JREG_RXTRESHOLD 0x18 // Contains MinLevel and CollLevel for detection.
#define JREG_RXMODE 0x13     // Contains Transmit Framing, Speed, CRC enable, bit for multiple receive and to filter errors.
#define JREG_TXMODE 0x12     // Contains Transmit Framing, Speed, CRC enable, bit for inverse mode and TXMix bit.
#define JREG_FIFOLEVEL 0x0A  // Contains the actual level of the FIFO.
#define JREG_FIFODATA 0x09   // Gives access to FIFO. Writing to register increments theFIFO level (register 0x0A), reading decrements it.
#define JREG_BITFRAMING 0x0D // Contains information of last bits to send, to align received bits in FIFO and activate sending in Transceive*/
#define JREG_TXCONTROL 0x14  // Contains bits to activate and configure Tx1 and Tx2 and bit to activate 100% modulation.

namespace nfc_fm17622
{
    bool Init();
    bool DeInit();
    unsigned int ReadData();
};

#endif
#endif
