

/*
## Cypress Image Sensor Routines for XXXX sensor (cyu3imagesnesor.c)
## ===========================
##
##  Copyright Cypress Semiconductor Corporation, 2013,
##  All Rights Reserved
##  UNPUBLISHED, LICENSED SOFTWARE.
##
##  CONFIDENTIAL AND PROPRIETARY INFORMATION
##  WHICH IS THE PROPERTY OF CYPRESS.
##
##  Use of this file is governed
##  by the license agreement included in the file
##
##     <install>/license/license.txt
##
##  where <install> is the Cypress software
##  installation root directory path.
##
## ===========================
*/


#include <cyu3error.h>
#include <cyu3i2c.h>
#include "cyu3imagesensor.h"
#include <cyu3utils.h>
#include <stdint.h>



/*Uncomment below line to enable UART debug messages during Sensor configuration*/
/*#define SENSOR_DEBUG*/



/* SOL846 Datasheet
 * I2C_ID_SEL0	I2C_ID_SEL1		R/W
 * Low(default)	Low(default)	0x41/0x40
 * Low			High			0x45/0x44
 * High			Low				0x43/0x42
 * High			High			0x47/0x46
 */
/* Misc Macros; Fill the correct I2C addresses below */
extern uint8_t SENSOR_I2C_READ_ADDRESS;
extern uint8_t SENSOR_I2C_WRITE_ADDRESS;

/* Register Addresses */


/* Structure to store the Address/Value pair for each
 * register to be updated. */
typedef struct CySensorReg8
{
    uint16_t regAddr;
    uint8_t regValue;
} CySensorReg8_t;

typedef struct CySensorReg16
{
    uint16_t regAddr;
    uint16_t regValue;
} CySensorReg16_t;

typedef struct CySensorReg32
{
    uint16_t regAddr;
    uint32_t regValue;
} CySensorReg32_t;


/* Globals */


/* Configuration Settings*/


/* Configuration Settings for Sensor Wakeup*/
CySensorReg16_t SENSOR_Wakeup [] =
{
		{0x0a00, 0x0100}, //stream on
};


/* Configuration Settings for Sensor Sleep*/
CySensorReg16_t SENSOR_Sleep [] =
{
		{0x0a00, 0x0000}, //stream of
};


/* Configuration Settings for Sensor Init*/
CySensorReg16_t SENSOR_BaseConfigurationSettings [] =
{
		{ 0x0A00, 0x0000 },
		{ 0x2000, 0x987A },
		{ 0x2002, 0x00FF },
		{ 0x2004, 0x0047 },
		{ 0x2006, 0x3FFF },
		{ 0x2008, 0x3FFF },
		{ 0x200A, 0xC216 },
		{ 0x200C, 0x1292 },
		{ 0x200E, 0xC01A },
		{ 0x2010, 0x403D },
		{ 0x2012, 0x000E },
		{ 0x2014, 0x403E },
		{ 0x2016, 0x0B80 },
		{ 0x2018, 0x403F },
		{ 0x201A, 0x82AE },
		{ 0x201C, 0x1292 },
		{ 0x201E, 0xC00C },
		{ 0x2020, 0x4130 },
		{ 0x2022, 0x43E2 },
		{ 0x2024, 0x0180 },
		{ 0x2026, 0x4130 },
		{ 0x2028, 0x7400 },
		{ 0x202A, 0x5000 },
		{ 0x202C, 0x0253 },
		{ 0x202E, 0x0AD1 },
		{ 0x2030, 0x2360 },
		{ 0x2032, 0x0009 },
		{ 0x2034, 0x5020 },
		{ 0x2036, 0x000B },
		{ 0x2038, 0x0002 },
		{ 0x203A, 0x0044 },
		{ 0x203C, 0x0016 },
		{ 0x203E, 0x1792 },
		{ 0x2040, 0x7002 },
		{ 0x2042, 0x154F },
		{ 0x2044, 0x00D5 },
		{ 0x2046, 0x000B },
		{ 0x2048, 0x0019 },
		{ 0x204A, 0x1698 },
		{ 0x204C, 0x000E },
		{ 0x204E, 0x099A },
		{ 0x2050, 0x0058 },
		{ 0x2052, 0x7000 },
		{ 0x2054, 0x1799 },
		{ 0x2056, 0x0310 },
		{ 0x2058, 0x03C3 },
		{ 0x205A, 0x004C },
		{ 0x205C, 0x064A },
		{ 0x205E, 0x0001 },
		{ 0x2060, 0x0007 },
		{ 0x2062, 0x0BC7 },
		{ 0x2064, 0x0055 },
		{ 0x2066, 0x7000 },
		{ 0x2068, 0x1550 },
		{ 0x206A, 0x158A },
		{ 0x206C, 0x0004 },
		{ 0x206E, 0x1488 },
		{ 0x2070, 0x7010 },
		{ 0x2072, 0x1508 },
		{ 0x2074, 0x0004 },
		{ 0x2076, 0x0016 },
		{ 0x2078, 0x03D5 },
		{ 0x207A, 0x0055 },
		{ 0x207C, 0x08CA },
		{ 0x207E, 0x2019 },
		{ 0x2080, 0x0007 },
		{ 0x2082, 0x7057 },
		{ 0x2084, 0x0FC7 },
		{ 0x2086, 0x5041 },
		{ 0x2088, 0x12C8 },
		{ 0x208A, 0x5060 },
		{ 0x208C, 0x5080 },
		{ 0x208E, 0x2084 },
		{ 0x2090, 0x12C8 },
		{ 0x2092, 0x7800 },
		{ 0x2094, 0x0802 },
		{ 0x2096, 0x040F },
		{ 0x2098, 0x1007 },
		{ 0x209A, 0x0803 },
		{ 0x209C, 0x080B },
		{ 0x209E, 0x3803 },
		{ 0x20A0, 0x0807 },
		{ 0x20A2, 0x0404 },
		{ 0x20A4, 0x0400 },
		{ 0x20A6, 0xFFFF },
		{ 0x20A8, 0xF0B2 },
		{ 0x20AA, 0xFFEF },
		{ 0x20AC, 0x0A84 },
		{ 0x20AE, 0x1292 },
		{ 0x20B0, 0xC02E },
		{ 0x20B2, 0x4130 },
		{ 0x20B4, 0xF0B2 },
		{ 0x20B6, 0xFFBF },
		{ 0x20B8, 0x2004 },
		{ 0x20BA, 0x403F },
		{ 0x20BC, 0x00C3 },
		{ 0x20BE, 0x4FE2 },
		{ 0x20C0, 0x8318 },
		{ 0x20C2, 0x43CF },
		{ 0x20C4, 0x0000 },
		{ 0x20C6, 0x9382 },
		{ 0x20C8, 0xC314 },
		{ 0x20CA, 0x2003 },
		{ 0x20CC, 0x12B0 },
		{ 0x20CE, 0xCAB0 },
		{ 0x20D0, 0x4130 },
		{ 0x20D2, 0x12B0 },
		{ 0x20D4, 0xC90A },
		{ 0x20D6, 0x4130 },
		{ 0x20D8, 0x42D2 },
		{ 0x20DA, 0x8318 },
		{ 0x20DC, 0x00C3 },
		{ 0x20DE, 0x9382 },
		{ 0x20E0, 0xC314 },
		{ 0x20E2, 0x2009 },
		{ 0x20E4, 0x120B },
		{ 0x20E6, 0x120A },
		{ 0x20E8, 0x1209 },
		{ 0x20EA, 0x1208 },
		{ 0x20EC, 0x1207 },
		{ 0x20EE, 0x1206 },
		{ 0x20F0, 0x4030 },
		{ 0x20F2, 0xC15E },
		{ 0x20F4, 0x4130 },
		{ 0x20F6, 0x1292 },
		{ 0x20F8, 0xC008 },
		{ 0x20FA, 0x4130 },
		{ 0x20FC, 0x42D2 },
		{ 0x20FE, 0x82A1 },
		{ 0x2100, 0x00C2 },
		{ 0x2102, 0x1292 },
		{ 0x2104, 0xC040 },
		{ 0x2106, 0x4130 },
		{ 0x2108, 0x1292 },
		{ 0x210A, 0xC006 },
		{ 0x210C, 0x42A2 },
		{ 0x210E, 0x7324 },
		{ 0x2110, 0x9382 },
		{ 0x2112, 0xC314 },
		{ 0x2114, 0x2011 },
		{ 0x2116, 0x425F },
		{ 0x2118, 0x82A1 },
		{ 0x211A, 0xF25F },
		{ 0x211C, 0x00C1 },
		{ 0x211E, 0xF35F },
		{ 0x2120, 0x2406 },
		{ 0x2122, 0x425F },
		{ 0x2124, 0x00C0 },
		{ 0x2126, 0xF37F },
		{ 0x2128, 0x522F },
		{ 0x212A, 0x4F82 },
		{ 0x212C, 0x7324 },
		{ 0x212E, 0x425F },
		{ 0x2130, 0x82D4 },
		{ 0x2132, 0xF35F },
		{ 0x2134, 0x4FC2 },
		{ 0x2136, 0x01B3 },
		{ 0x2138, 0x93C2 },
		{ 0x213A, 0x829F },
		{ 0x213C, 0x2421 },
		{ 0x213E, 0x403E },
		{ 0x2140, 0xFFFE },
		{ 0x2142, 0x40B2 },
		{ 0x2144, 0xEC78 },
		{ 0x2146, 0x831C },
		{ 0x2148, 0x40B2 },
		{ 0x214A, 0xEC78 },
		{ 0x214C, 0x831E },
		{ 0x214E, 0x40B2 },
		{ 0x2150, 0xEC78 },
		{ 0x2152, 0x8320 },
		{ 0x2154, 0xB3D2 },
		{ 0x2156, 0x008C },
		{ 0x2158, 0x2405 },
		{ 0x215A, 0x4E0F },
		{ 0x215C, 0x503F },
		{ 0x215E, 0xFFD8 },
		{ 0x2160, 0x4F82 },
		{ 0x2162, 0x831C },
		{ 0x2164, 0x90F2 },
		{ 0x2166, 0x0003 },
		{ 0x2168, 0x008C },
		{ 0x216A, 0x2401 },
		{ 0x216C, 0x4130 },
		{ 0x216E, 0x421F },
		{ 0x2170, 0x831C },
		{ 0x2172, 0x5E0F },
		{ 0x2174, 0x4F82 },
		{ 0x2176, 0x831E },
		{ 0x2178, 0x5E0F },
		{ 0x217A, 0x4F82 },
		{ 0x217C, 0x8320 },
		{ 0x217E, 0x3FF6 },
		{ 0x2180, 0x432E },
		{ 0x2182, 0x3FDF },
		{ 0x2184, 0x421F },
		{ 0x2186, 0x7100 },
		{ 0x2188, 0x4F0E },
		{ 0x218A, 0x503E },
		{ 0x218C, 0xFFD8 },
		{ 0x218E, 0x4E82 },
		{ 0x2190, 0x7A04 },
		{ 0x2192, 0x421E },
		{ 0x2194, 0x831C },
		{ 0x2196, 0x5F0E },
		{ 0x2198, 0x4E82 },
		{ 0x219A, 0x7A06 },
		{ 0x219C, 0x0B00 },
		{ 0x219E, 0x7304 },
		{ 0x21A0, 0x0050 },
		{ 0x21A2, 0x40B2 },
		{ 0x21A4, 0xD081 },
		{ 0x21A6, 0x0B88 },
		{ 0x21A8, 0x421E },
		{ 0x21AA, 0x831E },
		{ 0x21AC, 0x5F0E },
		{ 0x21AE, 0x4E82 },
		{ 0x21B0, 0x7A0E },
		{ 0x21B2, 0x521F },
		{ 0x21B4, 0x8320 },
		{ 0x21B6, 0x4F82 },
		{ 0x21B8, 0x7A10 },
		{ 0x21BA, 0x0B00 },
		{ 0x21BC, 0x7304 },
		{ 0x21BE, 0x007A },
		{ 0x21C0, 0x40B2 },
		{ 0x21C2, 0x0081 },
		{ 0x21C4, 0x0B88 },
		{ 0x21C6, 0x4392 },
		{ 0x21C8, 0x7A0A },
		{ 0x21CA, 0x0800 },
		{ 0x21CC, 0x7A0C },
		{ 0x21CE, 0x0B00 },
		{ 0x21D0, 0x7304 },
		{ 0x21D2, 0x022B },
		{ 0x21D4, 0x40B2 },
		{ 0x21D6, 0xD081 },
		{ 0x21D8, 0x0B88 },
		{ 0x21DA, 0x0B00 },
		{ 0x21DC, 0x7304 },
		{ 0x21DE, 0x0255 },
		{ 0x21E0, 0x40B2 },
		{ 0x21E2, 0x0081 },
		{ 0x21E4, 0x0B88 },
		{ 0x21E6, 0x4130 },
		{ 0x23FE, 0xC056 },
		{ 0x3232, 0xFC0C },
		{ 0x3236, 0xFC22 },
		{ 0x3238, 0xFCFC },
		{ 0x323A, 0xFD84 },
		{ 0x323C, 0xFD08 },
		{ 0x3246, 0xFCD8 },
		{ 0x3248, 0xFCA8 },
		{ 0x324E, 0xFCB4 },
		{ 0x326A, 0x8302 },
		{ 0x326C, 0x830A },
		{ 0x326E, 0x0000 },
		{ 0x32CA, 0xFC28 },
		{ 0x32CC, 0xC3BC },
		{ 0x32CE, 0xC34C },
		{ 0x32D0, 0xC35A },
		{ 0x32D2, 0xC368 },
		{ 0x32D4, 0xC376 },
		{ 0x32D6, 0xC3C2 },
		{ 0x32D8, 0xC3E6 },
		{ 0x32DA, 0x0003 },
		{ 0x32DC, 0x0003 },
		{ 0x32DE, 0x00C7 },
		{ 0x32E0, 0x0031 },
		{ 0x32E2, 0x0031 },
		{ 0x32E4, 0x0031 },
		{ 0x32E6, 0xFC28 },
		{ 0x32E8, 0xC3BC },
		{ 0x32EA, 0xC384 },
		{ 0x32EC, 0xC392 },
		{ 0x32EE, 0xC3A0 },
		{ 0x32F0, 0xC3AE },
		{ 0x32F2, 0xC3C4 },
		{ 0x32F4, 0xC3E6 },
		{ 0x32F6, 0x0003 },
		{ 0x32F8, 0x0003 },
		{ 0x32FA, 0x00C7 },
		{ 0x32FC, 0x0031 },
		{ 0x32FE, 0x0031 },
		{ 0x3300, 0x0031 },
		{ 0x3302, 0x82CA },
		{ 0x3304, 0xC164 },
		{ 0x3306, 0x82E6 },
		{ 0x3308, 0xC19C },
		{ 0x330A, 0x001F },
		{ 0x330C, 0x001A },
		{ 0x330E, 0x0034 },
		{ 0x3310, 0x0000 },
		{ 0x3312, 0x0000 },
		{ 0x3314, 0xFC94 },
		{ 0x3316, 0xC3D8 },

		{ 0x0A00, 0x0000 },
		{ 0x0E04, 0x0012 },
		{ 0x002E, 0x1111 },
		{ 0x0032, 0x1111 },
		{ 0x0022, 0x0008 },
		{ 0x0026, 0x0040 },
		{ 0x0028, 0x0017 },
		{ 0x002C, 0x09CF },
		{ 0x005C, 0x2101 },
		{ 0x0006, 0x09BC },
		{ 0x0008, 0x10C0 },
		{ 0x000E, 0x0300 },
		{ 0x000C, 0x0022 },
		{ 0x0A22, 0x0000 },
		{ 0x0A24, 0x0000 },
		{ 0x0804, 0x0000 },
		{ 0x0A12, 0x0CC0 },
		{ 0x0A14, 0x0990 },
		{ 0x0074, 0x09B6 },
		{ 0x0076, 0x0000 },
		{ 0x051E, 0x0000 },
		{ 0x0200, 0x0400 },
		{ 0x0A1A, 0x0C00 },
		{ 0x0A0C, 0x0010 },
		{ 0x0A1E, 0x0CCF },
		{ 0x0402, 0x0110 },
		{ 0x0404, 0x00F4 },
		{ 0x0408, 0x0000 },
		{ 0x0410, 0x008D },
		{ 0x0412, 0x011A },
		{ 0x0414, 0x864C },
		{ 0x021C, 0x0001 },
		{ 0x0C00, 0x9950 },
		{ 0x0C06, 0x0021 },
		{ 0x0C10, 0x0040 },
		{ 0x0C12, 0x0040 },
		{ 0x0C14, 0x0040 },
		{ 0x0C16, 0x0040 },
		{ 0x0A02, 0x0100 },
		{ 0x0A04, 0x014A },
		{ 0x0418, 0x0000 },
		{ 0x0128, 0x0021 },
		{ 0x012A, 0xFFFF },
		{ 0x0120, 0x003B },
		{ 0x0122, 0x036B },
		{ 0x012C, 0x001A },
		{ 0x012E, 0xFFFF },
		{ 0x0124, 0x0035 },
		{ 0x0126, 0x036D },
		{ 0x0746, 0x0050 },
		{ 0x0748, 0x01D5 },
		{ 0x074A, 0x022B },
		{ 0x074C, 0x03B0 },
		{ 0x0756, 0x043F },
		{ 0x0758, 0x3F1D },
		{ 0x0B02, 0xE04D },
		{ 0x0B10, 0x6821 },
		{ 0x0B12, 0x0120 },
		{ 0x0B14, 0x0001 },
		{ 0x2008, 0x38FD },
		{ 0x326E, 0x0000 },
		{ 0x0900, 0x0300 },
		{ 0x0902, 0xC319 },
		{ 0x0914, 0xC105 },
		{ 0x0916, 0x0514 },
		{ 0x0918, 0x0405 },
		{ 0x091A, 0x090A },
		{ 0x091C, 0x0E06 },
		{ 0x091E, 0x0900 },
		{ 0x090C, 0x03FE },
		{ 0x090E, 0x001A },
		{ 0x0954, 0x0089 },
		{ 0x0956, 0x0000 },
		{ 0x0958, 0xCA80 },
		{ 0x095A, 0x9240 },
		{ 0x0F08, 0x2F04 },
		{ 0x0F30, 0x001F },
		{ 0x0F36, 0x001F },
		{ 0x0F04, 0x3A00 },
		{ 0x0F32, 0x025A },
		{ 0x0F38, 0x024B },
		{ 0x0F2A, 0x4124 },
		{ 0x006A, 0x0100 },
		{ 0x004C, 0x0100 },

		// Full resolution
		{ 0x002E, 0x1111 },
		{ 0x0032, 0x1111 },
		{ 0x0026, 0x0040 },
		{ 0x002C, 0x09CF },
		{ 0x005C, 0x2101 },
		{ 0x0006, 0x0A7E },
		{ 0x0008, 0x10C0 },
		{ 0x000C, 0x0022 },
		{ 0x0A22, 0x0000 },
		{ 0x0A24, 0x0000 },
		{ 0x0804, 0x0000 },
		{ 0x0A12, 0x0CC0 },
		{ 0x0A14, 0x0990 },
		{ 0x0074, 0x0A78 },
		{ 0x021C, 0x0001 },
		{ 0x0A04, 0x014A },
		{ 0x0418, 0x0000 },
		{ 0x0128, 0x0021 },
		{ 0x012A, 0xFFFF },
		{ 0x0120, 0x003B },
		{ 0x0122, 0x036B },
		{ 0x012C, 0x001A },
		{ 0x012E, 0xFFFF },
		{ 0x0124, 0x0035 },
		{ 0x0126, 0x036D },
		{ 0x0B02, 0xE04D },
		{ 0x0B10, 0x6821 },
		{ 0x0B12, 0x0120 },
		{ 0x0B14, 0x0001 },
		{ 0x2008, 0x38FD },
		{ 0x326E, 0x0000 },
		{ 0x0900, 0x0300 },
		{ 0x0902, 0xC319 },
		{ 0x0914, 0xC105 },
		{ 0x0916, 0x0514 },
		{ 0x0918, 0x0405 },
		{ 0x091A, 0x090A },
		{ 0x091C, 0x0E06 },
		{ 0x091E, 0x0900 },
		{ 0x090C, 0x03FE },
		{ 0x090E, 0x001A },
		{ 0x0954, 0x0089 },
		{ 0x0956, 0x0000 },
		{ 0x0958, 0xCA80 },
		{ 0x095A, 0x9240 },
		{ 0x0F32, 0x025A },
		{ 0x0F38, 0x024B },
		{ 0x0F2A, 0x4124 },
		{ 0x004C, 0x0100 },
};


CyU3PReturnStatus_t I2C_SensorRead(uint16_t regAddr, uint8_t count, uint8_t *buf)
{
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;
    CyU3PI2cPreamble_t preamble;
    uint8_t cnt=0;

    for(cnt=0; cnt<5 ; cnt++)
    {
        preamble.buffer[1] = CY_U3P_GET_MSB (regAddr);
        preamble.buffer[2] = CY_U3P_GET_LSB (regAddr);
        preamble.buffer[3] = SENSOR_I2C_READ_ADDRESS; /* Slave address: Read operation */
        preamble.buffer[0] = SENSOR_I2C_WRITE_ADDRESS; /* Slave address: write operation */
        preamble.length = 4;
        preamble.ctrlMask = 0x0004;

        status = CyU3PI2cReceiveBytes (&preamble, buf, count,0);
        CyU3PThreadSleep(1);
        if (status == CY_U3P_SUCCESS)
        {
            break;
        }
#ifdef SENSOR_DEBUG
        else
            CyU3PDebugPrint(4,"\r\nImageSensorSensorRead Failed addr=0x%x",regAddr);
#endif
    }
    return status;
}
CyU3PReturnStatus_t I2C_SensorWrite(uint16_t regAddr, uint16_t count, uint8_t *buf)
{
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;
    CyU3PI2cPreamble_t preamble;
    uint8_t cnt=0;

    for(cnt=0; cnt<5 ; cnt++)
    {
        preamble.buffer[1] = CY_U3P_GET_MSB (regAddr);
        preamble.buffer[2] = CY_U3P_GET_LSB (regAddr);
        preamble.buffer[0] = SENSOR_I2C_WRITE_ADDRESS; /* Slave address: write operation */
        preamble.length = 3;
        preamble.ctrlMask = 0x0000;

        status = CyU3PI2cTransmitBytes (&preamble, buf, count,0);
        CyU3PThreadSleep(1);
        if (status == CY_U3P_SUCCESS)
        {
            break;
        }
#ifdef SENSOR_DEBUG
        else
            CyU3PDebugPrint(4,"\r\nImageSensorSensorWrite Failed addr=0x%x",regAddr);
#endif
    }
    return status;
}

/*Use the below function to set/clear fields of 16-bit register*/
void SENSOR_WR_FEILD(uint16_t RegAddr, uint16_t Field, CyBool_t FieldValue)
{
    uint8_t WRBuff[2];
    uint8_t RDBuff[2];
    uint16_t CamRegVal_16;

    I2C_SensorRead(RegAddr, 2, RDBuff);
    CamRegVal_16 = RDBuff[1];
    CamRegVal_16 |=RDBuff[0]<<8;

    if (FieldValue == 0)
    	CamRegVal_16 = (CamRegVal_16 & (~(Field)));
    else if (FieldValue == 1)
    	CamRegVal_16 = (CamRegVal_16 | (Field));

    WRBuff[0] = (CamRegVal_16 & 0xFF00)>>8;
    WRBuff[1] = (CamRegVal_16 & 0x00FF);
#ifdef SENSOR_DEBUG
    CyU3PDebugPrint(4,"\r0x%x = 0x%x 0x%x\r\n",RegAddr,WRBuff[0], WRBuff[1]);
#endif

    I2C_SensorRead(RegAddr, 2, WRBuff);
}

/*Use the below function to write to 8-bit register*/
CyU3PReturnStatus_t SENSOR_WriteConfigurationSettings_Reg8 (CySensorReg8_t * configSettings, uint16_t configSettingsSize)
{
    uint16_t regCounter = 0;
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;
    uint8_t rwBuffer[2];
#ifdef SENSOR_DEBUG
    CyU3PDebugPrint (4,"\r\nWriting Configuration Settings:");
#endif

    for (regCounter = 0; ((regCounter < configSettingsSize) && (status == CY_U3P_SUCCESS)); regCounter++)
    {
#ifdef SENSOR_DEBUG
        CyU3PDebugPrint (4,"\r\nRegister = 0x%x: Value = 0x%x",configSettings[regCounter].regAddr, 
                configSettings[regCounter].regValue);
#endif
        
		rwBuffer[0] = ((configSettings[regCounter].regValue)&0xFF);
        
        status = I2C_SensorWrite (configSettings[regCounter].regAddr, 1, &rwBuffer); 
    }

    return status;
}

/*Use the below function to write to 16-bit register*/
CyU3PReturnStatus_t SENSOR_WriteConfigurationSettings_Reg16 (CySensorReg16_t * configSettings, uint16_t configSettingsSize)
{
    uint16_t regCounter = 0;
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;
    uint8_t rwBuffer[2];
#ifdef SENSOR_DEBUG
    CyU3PDebugPrint (4,"\r\nWriting Configuration Settings:");
#endif

    for (regCounter = 0; ((regCounter < configSettingsSize) && (status == CY_U3P_SUCCESS)); regCounter++)
    {
#ifdef SENSOR_DEBUG
        CyU3PDebugPrint (4,"\r\nRegister = 0x%x: Value = 0x%x",configSettings[regCounter].regAddr, 
                configSettings[regCounter].regValue);
#endif
        rwBuffer[0] = (((configSettings[regCounter].regValue)>>8)&0xFF);
		rwBuffer[1] = ((configSettings[regCounter].regValue)&0xFF);
        
        status = I2C_SensorWrite (configSettings[regCounter].regAddr, 2, &rwBuffer); 
    }

    return status;
}

/*Use the below function to write to 32-bit register*/
CyU3PReturnStatus_t SENSOR_WriteConfigurationSettings_Reg32 (CySensorReg32_t * configSettings, uint16_t configSettingsSize)
{
    uint16_t regCounter = 0;
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;
    uint8_t rwBuffer[4];
#ifdef SENSOR_DEBUG
    CyU3PDebugPrint (4,"\r\nWriting Configuration Settings:");
#endif

    for (regCounter = 0; ((regCounter < configSettingsSize) && (status == CY_U3P_SUCCESS)); regCounter++)
    {
#ifdef SENSOR_DEBUG
        CyU3PDebugPrint (4,"\r\nRegister = 0x%x: Value = 0x%x",configSettings[regCounter].regAddr, 
                configSettings[regCounter].regValue);
#endif
        rwBuffer[0] = (((configSettings[regCounter].regValue)>>24)&0xFF);
        rwBuffer[1] = (((configSettings[regCounter].regValue)>>16)&0xFF);
        rwBuffer[2] = (((configSettings[regCounter].regValue)>>8)&0xFF);
		rwBuffer[3] = ((configSettings[regCounter].regValue)&0xFF);
        
        status = I2C_SensorWrite (configSettings[regCounter].regAddr, 4, &rwBuffer); 
    }

    return status;
}

					
/* Configure Sensor for 3264x2448x25*/

CyU3PReturnStatus_t CyCx3_ImageSensor_Set_3264x2448x25()
{
    uint16_t configSize;
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;

    //configSize = (sizeof(SENSOR_3264x2448x25ConfigurationSettings))/(sizeof(CySensorReg16_t));
    //status =  SENSOR_WriteConfigurationSettings_Reg16(SENSOR_3264x2448x25ConfigurationSettings, configSize);
    
    return status;
}



/*Use the below function to initialize Image Sensor*/
CyU3PReturnStatus_t CyCx3_ImageSensor_Init()
{
	uint16_t configSize;

#ifdef SENSOR_DEBUG
    CyU3PDebugPrint(4,"\r\n Sensor Initialization");
#endif

    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;

	configSize = (sizeof(SENSOR_BaseConfigurationSettings))/(sizeof(CySensorReg16_t));
    status = SENSOR_WriteConfigurationSettings_Reg16(SENSOR_BaseConfigurationSettings, configSize);
	
	/*Include any other I2C write required during Sensor Init here*/

    CyU3PDebugPrint (4,"\r\nInit Success?  %d (0x%x)", status, status);
    return status;
}

/*Use the below function to put Image Sensor to Sleep*/
CyU3PReturnStatus_t CyCx3_ImageSensor_Sleep()
{
	CyU3PReturnStatus_t status = CY_U3P_SUCCESS;
    uint16_t configSize;
    configSize = (sizeof(SENSOR_Sleep))/(sizeof(CySensorReg16_t));
    status = SENSOR_WriteConfigurationSettings_Reg16(SENSOR_Sleep, configSize);
    return status;
}

/*Use the below function to wakeup Image Sensor*/
CyU3PReturnStatus_t CyCx3_ImageSensor_Wakeup()
{
	CyU3PReturnStatus_t status = CY_U3P_SUCCESS;
	uint16_t configSize;
	configSize = (sizeof(SENSOR_Wakeup))/(sizeof(CySensorReg16_t));
	status = SENSOR_WriteConfigurationSettings_Reg16(SENSOR_Wakeup, configSize);
	return status;
}


CyU3PReturnStatus_t CyCx3_ImageSensor_Trigger_Autofocus()
{
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;
   return status;
}

CyU3PReturnStatus_t CyCx3_ImageSensor_Set_Format(CyU3PSensorStreamFormat_t format)
{
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;
   return status;
}


