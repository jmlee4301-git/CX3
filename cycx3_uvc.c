

/*
 ## Cypress CX3 Firmware Example Source 
 ## ===========================
 ##
 ##  Copyright Cypress Semiconductor Corporation, 2013-2014,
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

/* This application example implemnets a USB UVC 1.1 compliant video camera on the CX3. 
 */

#include "cyu3system.h"
#include "cyu3os.h"
#include "cyu3dma.h"
#include "cyu3error.h"
#include "cyu3usb.h"
#include "cyu3i2c.h"
#include "cyu3uart.h"
#include "cyu3gpio.h"
#include "cyu3utils.h"
#include "cyu3pib.h"
#include "cyu3socket.h"
#include "sock_regs.h"
#include "cycx3_uvc.h"
#include "cyu3mipicsi.h"
#include "cyu3imagesensor.h"

#include "sol_define.h"

static CyU3PThread uvcAppThread;               /* Application thread used for streaming from the MIPI interface to USB */
static CyU3PEvent  glCx3Event;                 /* Application Event Group */

uint8_t sol_return = 0;
uint8_t sol_i2c_saddr = 0;
uint8_t sol_i2c_bytes = 0;
uint8_t sol_i2c_cmd = 0;

uint8_t sol_i2c_buf_index = 0;
uint8_t sol_i2c_buffer[0x100];

#define cmdDataSize 10
uint8_t cmd;
uint8_t cmdData[cmdDataSize] = {0,};
uint16_t data;
uint8_t buffer[5];
uint8_t Length = 0;
uint8_t Index = 0;
uint16_t Humidity = 0, Temperature = 0;
uint16_t exp_h = 0, exp_l = 0;
uint8_t sensor_data1 = 0, sensor_data2 = 0;
uint8_t bright = 0;

uint8_t isWatchDogFlag = CyFalse;

#if SOL_dELISA_DEVIE
/* 240207 dELISA Board Target*/
uint8_t SENSOR_I2C_READ_ADDRESS = 0x47;
uint8_t SENSOR_I2C_WRITE_ADDRESS = 0x46;
#else
uint8_t SENSOR_I2C_READ_ADDRESS = 0x43;
uint8_t SENSOR_I2C_WRITE_ADDRESS = 0x42;
#endif

uint8_t StmI2cAddress = (0x20 << 1);
uint8_t TLC_ADDRESS = (0x4E << 1);
uint16_t EXPOSURE_ADDRESS = 0x0074;

uint8_t Si7021Buf[4];
uint8_t	Si7021Flag = 0;
uint8_t count = 0;

static volatile uint8_t phy = 10;

void ReadA2D1(uint8_t addr, uint8_t reg_h, uint8_t reg_l)
{
	CyU3PReturnStatus_t status;
	CyU3PI2cPreamble_t preamble;

	uint8_t rxBuf = 0;

	preamble.buffer[0] = (uint8_t)addr;
	preamble.buffer[1] = reg_h;
	preamble.buffer[2] = reg_l;
	preamble.buffer[3] = (uint8_t)addr | 0x01;

	preamble.length = 4;
	preamble.ctrlMask = 0x0004;

	status = CyU3PI2cReceiveBytes(&preamble, &rxBuf, 1, 10);
	if(status != CY_U3P_SUCCESS){
		CyU3PDebugPrint(4,"\r\n status = %x",status);
	}
	sensor_data1 = rxBuf;
}

void ReadA2D2(uint8_t addr, uint8_t reg_h, uint8_t reg_l)
{
	CyU3PReturnStatus_t status;
	CyU3PI2cPreamble_t preamble;

	uint8_t rxBuf[2] = {0,0};

	preamble.buffer[0] = (uint8_t)addr;
	preamble.buffer[1] = reg_h;
	preamble.buffer[2] = reg_l;
	preamble.buffer[3] = (uint8_t)addr | 0x01;

	preamble.length = 4;
	preamble.ctrlMask = 0x0004;

	status = CyU3PI2cReceiveBytes(&preamble, rxBuf, 2, 10);
	if(status != CY_U3P_SUCCESS){
		CyU3PDebugPrint(4,"\r\n status = %x",status);
	}
	sensor_data1 = rxBuf[0];
	sensor_data2 = rxBuf[1];
}

void WriteA2D1(uint8_t addr, uint8_t reg_h, uint8_t reg_l, uint8_t data)
{
	CyU3PReturnStatus_t status;
	CyU3PI2cPreamble_t preamble;

	uint8_t txBuf = 0;

	preamble.buffer[0] = (uint8_t)addr;
	preamble.buffer[1] = reg_h;
	preamble.buffer[2] = reg_l;

	preamble.length = 3;
	preamble.ctrlMask = 0x0000;

	txBuf = data;

	status = CyU3PI2cTransmitBytes(&preamble, &txBuf, 1, 10);
	if(status != CY_U3P_SUCCESS){
		CyU3PDebugPrint(4,"\r\n status = %x",status);
	}
}

void WriteA2D2(uint8_t addr, uint8_t reg_h, uint8_t reg_l, uint8_t data_h, uint8_t data_l)
{
	CyU3PReturnStatus_t status;
	CyU3PI2cPreamble_t preamble;

	uint8_t txBuf[2] = {0,0};

	preamble.buffer[0] = (uint8_t)addr;
	preamble.buffer[1] = reg_h;
	preamble.buffer[2] = reg_l;

	preamble.length = 3;
	preamble.ctrlMask = 0x0000;

	txBuf[0] = data_h;
	txBuf[1] = data_l;

	status = CyU3PI2cTransmitBytes(&preamble, txBuf, 2, 10);
	if(status != CY_U3P_SUCCESS){
		CyU3PDebugPrint(4,"\r\n status = %x",status);
	}
}

void setCommandStm(uint8_t cmd)
{
	uint8_t txBuf[1];

	CyU3PReturnStatus_t status;
	CyU3PI2cPreamble_t preamble;

	preamble.buffer[0] = StmI2cAddress;
	preamble.length = 1;
	preamble.ctrlMask = 0x0000;

	txBuf[0] = cmd;

	status = CyU3PI2cTransmitBytes(&preamble, txBuf, 1, 10);
	if(status != CY_U3P_SUCCESS){
		CyU3PDebugPrint(4,"\r\n status = %x",status);
		CyU3PDebugPrint(4,"\r\n CY_U3P_ERROR_NOT_CONFIGURED = %x",CY_U3P_ERROR_NOT_CONFIGURED);
		CyU3PDebugPrint(4,"\r\n CY_U3P_ERROR_TIMEOUT = %x",CY_U3P_ERROR_TIMEOUT);
		CyU3PDebugPrint(4,"\r\n CY_U3P_ERROR_FAILURE = %x",CY_U3P_ERROR_FAILURE);
	}
}

void getTempDataFromStm(uint16_t *Humi, uint16_t *Temp)
{
	uint8_t txBuf[1];
	uint8_t rxBuf[4];
	CyU3PReturnStatus_t status;
	CyU3PI2cPreamble_t preamble;

	preamble.buffer[0] = StmI2cAddress;
	preamble.length = 1;
	preamble.ctrlMask = 0x0000;

	txBuf[0] = 0x30;

	status = CyU3PI2cTransmitBytes(&preamble, txBuf, 1, 10);
	if(status != CY_U3P_SUCCESS){
		CyU3PDebugPrint(4,"\r\n status = %x",status);
		CyU3PDebugPrint(4,"\r\n CY_U3P_ERROR_NOT_CONFIGURED = %x",CY_U3P_ERROR_NOT_CONFIGURED);
		CyU3PDebugPrint(4,"\r\n CY_U3P_ERROR_TIMEOUT = %x",CY_U3P_ERROR_TIMEOUT);
		CyU3PDebugPrint(4,"\r\n CY_U3P_ERROR_FAILURE = %x",CY_U3P_ERROR_FAILURE);
	}

	//CyU3PThreadSleep (3);

	preamble.buffer[0] = StmI2cAddress | 0x1;

	status = CyU3PI2cReceiveBytes(&preamble, rxBuf, 4, 10);
	if(status != CY_U3P_SUCCESS){
		CyU3PDebugPrint(4,"\r\n status = %x",status);
		CyU3PDebugPrint(4,"\r\n CY_U3P_ERROR_NOT_CONFIGURED = %x",CY_U3P_ERROR_NOT_CONFIGURED);
		CyU3PDebugPrint(4,"\r\n CY_U3P_ERROR_TIMEOUT = %x",CY_U3P_ERROR_TIMEOUT);
		CyU3PDebugPrint(4,"\r\n CY_U3P_ERROR_FAILURE = %x",CY_U3P_ERROR_FAILURE);
	}
	else{
		CyU3PDebugPrint(4,"\r\n status = %x",status);
	}

	*Humi = ((rxBuf[1] << 8) + rxBuf[0]);
	*Temp = ((rxBuf[3] << 8) + rxBuf[2]);

	CyU3PDebugPrint(4,"\r\n Humi = %d, Temp = %d",((rxBuf[1] << 8) + rxBuf[0]), ((rxBuf[3] << 8) + rxBuf[2]));
}

void getLedBrightness(uint8_t addr, uint8_t reg, uint8_t *brightness)
{
	CyU3PReturnStatus_t status;
	CyU3PI2cPreamble_t preamble;
	uint8_t buf = 0;

	preamble.buffer[0] = addr;
	preamble.buffer[1] = reg;
	preamble.buffer[2] = addr | 0x01;
	preamble.length = 3;
	preamble.ctrlMask = 0x0002;

	status = CyU3PI2cReceiveBytes (&preamble, &buf, 1, 10);

	*brightness = buf;

	//CyU3PDebugPrint(4,"\r\nled data = %x",buf);
	if (status != CY_U3P_SUCCESS){
		CyU3PDebugPrint(4,"\r\n read brightness status = 0x%x",status);
	}
}

void setLedBrightness(uint8_t addr, uint8_t reg, uint8_t brightness)
{
	CyU3PReturnStatus_t status;
	CyU3PI2cPreamble_t preamble;
	uint8_t buf = 0;

	preamble.buffer[0] = addr;
	preamble.buffer[1] = reg;
	preamble.length = 2;
	preamble.ctrlMask = 0x0000;

	buf = brightness;

	status = CyU3PI2cTransmitBytes (&preamble, &buf, 1, 10);
	if (status != CY_U3P_SUCCESS){
		CyU3PDebugPrint(4,"\r\n brightness status = 0x%x",status);
	}
}

void getSensorExposure(uint8_t *exposure_h, uint8_t *exposure_l)
{
	CyU3PReturnStatus_t status;
	CyU3PI2cPreamble_t preamble;
	uint8_t buf[2] = {0,};

	preamble.buffer[0] = SENSOR_I2C_WRITE_ADDRESS; /* Slave address: write operation */
	preamble.buffer[1] = CY_U3P_GET_MSB (EXPOSURE_ADDRESS);
	preamble.buffer[2] = CY_U3P_GET_LSB (EXPOSURE_ADDRESS);
	preamble.buffer[3] = SENSOR_I2C_READ_ADDRESS; /* Slave address: Read operation */
	preamble.length = 4;
	preamble.ctrlMask = 0x0004;

	status = CyU3PI2cReceiveBytes (&preamble, buf, 2, 10);

	*exposure_h = buf[0];
	*exposure_l = buf[1];

	//CyU3PDebugPrint(4,"\r\nexposure_h = %x, exposure_l = %x",buf[0],buf[1]);
	if (status != CY_U3P_SUCCESS){
			CyU3PDebugPrint(4,"\r\n status = 0x%x",status);
	}
}

void setSensorExposure(uint8_t exposure_h, uint8_t exposure_l)
{
	CyU3PReturnStatus_t status;
	CyU3PI2cPreamble_t preamble;
	uint8_t buf[2] = {0,};

	preamble.buffer[0] = SENSOR_I2C_WRITE_ADDRESS;
	preamble.buffer[1] = CY_U3P_GET_MSB(EXPOSURE_ADDRESS); //0x0074
	preamble.buffer[2] = CY_U3P_GET_LSB(EXPOSURE_ADDRESS); //0x0075
	preamble.length = 3;
	preamble.ctrlMask = 0x0000;

	buf[0] = exposure_h;
	buf[1] = exposure_l;

	status = CyU3PI2cTransmitBytes (&preamble, buf, 2, 10);
	if (status != CY_U3P_SUCCESS){
			CyU3PDebugPrint(4,"\r\n status = 0x%x",status);
	}
}

void I2cRead()
{
	CyU3PReturnStatus_t status;
	CyU3PI2cPreamble_t preamble;
	preamble.ctrlMask = 0x0000;
	preamble.length = 1;
	preamble.buffer[0] = sol_i2c_saddr;

	status = CyU3PI2cReceiveBytes (&preamble,
			sol_i2c_buffer, sol_i2c_bytes, 0);

	//if (status != CY_U3P_SUCCESS) sol_return = SOL_FALSE;
	//else sol_return = SOL_TRUE;
	if (status != CY_U3P_SUCCESS){
			CyU3PDebugPrint(4,"\r\n status = 0x%x",status);
	}
}

void I2cWrite()
{
	CyU3PReturnStatus_t status;
	CyU3PI2cPreamble_t preamble;
	preamble.ctrlMask = 0x0000;
	preamble.length = 1;
	preamble.buffer[0] = sol_i2c_saddr;

	status = CyU3PI2cTransmitBytes (&preamble,
			sol_i2c_buffer, sol_i2c_bytes, 0);

	//if (status != CY_U3P_SUCCESS) sol_return = SOL_FALSE;
	//else sol_return = SOL_TRUE;
	if (status != CY_U3P_SUCCESS){
		CyU3PDebugPrint(4,"\r\n status = 0x%x",status);
	}
}

uint8_t I2cIdCheck(void)
{
	return 0x42;
	sol_i2c_bytes = 2;
	for(int i=0; i<sizeof(sol_i2c_saddrs); i++) {
		CyU3PDebugPrint(4,"\n\rChecking 0x%x", sol_i2c_saddrs[i]);
		sol_i2c_saddr = sol_i2c_saddrs[i];
		I2cRead();
		if (sol_return == SOL_TRUE) {
			CyU3PDebugPrint(4," found");
			SENSOR_I2C_WRITE_ADDRESS = sol_i2c_saddrs[i];
			SENSOR_I2C_READ_ADDRESS = sol_i2c_saddrs[i]+1;
			return sol_i2c_saddrs[i];
		}
		else {
			CyU3PDebugPrint(4," couldn't find");
		}
	}
	return 0;
}

void HandleOneBit(uint8_t bRequest)
{
	CyU3PReturnStatus_t status;
	uint16_t data;

	switch(bRequest)
	{
	case CX3_USB_UVC_GET_INFO_REQ:
		data = 0x03;
		break;
	case CX3_USB_UVC_GET_MIN_REQ:
		data = 0;
		break;
	case CX3_USB_UVC_GET_MAX_REQ:
		data = 1;
		break;
	case CX3_USB_UVC_GET_RES_REQ:
		data = 1;
		break;
	case CX3_USB_UVC_GET_DEF_REQ:
		data = 0;
		break;
	}

	status = CyU3PUsbSendEP0Data(2,&data);
	if (status != CY_U3P_SUCCESS)
		CyU3PDebugPrint (4, "\n\rHandleOneBit Error = %d", status);
}

void HandleOneByte(uint8_t bRequest)
{
	CyU3PReturnStatus_t status;
	uint16_t data;

	switch(bRequest)
	{
	case CX3_USB_UVC_GET_INFO_REQ:
		data = 0x03;
		break;
	case CX3_USB_UVC_GET_MIN_REQ:
		data = 0x00;
		break;
	case CX3_USB_UVC_GET_MAX_REQ:
		data = 0xFF;
		break;
	case CX3_USB_UVC_GET_RES_REQ:
		data = 0x01;
		break;
	case CX3_USB_UVC_GET_DEF_REQ:
		data = 0x00;
		break;
	}

	status = CyU3PUsbSendEP0Data(2,&data);
	if (status != CY_U3P_SUCCESS)
		CyU3PDebugPrint (4, "\n\rHandleOneByte Error = %d", status);
}

void LEDInit(uint8_t addr)
{
	CyU3PReturnStatus_t status;
	CyU3PI2cPreamble_t preamble;
	preamble.ctrlMask = 0x0000;
	preamble.length = 1;
	preamble.buffer[0] = 0x9C;

	sol_i2c_buffer[0] = 0x00;
	sol_i2c_buffer[1] = 0x01;
	CyU3PI2cTransmitBytes (&preamble, sol_i2c_buffer, 2, 0);

	sol_i2c_buffer[0] = 0x0C;
	sol_i2c_buffer[1] = 0xAA;
	CyU3PI2cTransmitBytes (&preamble, sol_i2c_buffer, 2, 0);

	sol_i2c_buffer[0] = 0x0D;
	sol_i2c_buffer[1] = 0xAA;
	CyU3PI2cTransmitBytes (&preamble, sol_i2c_buffer, 2, 0);
}

#define POWER_TIME (2000)
#define POWER_OFF (1 << 6)
void PowerOff()
{
	CyU3PGpioSimpleConfig_t gpioConfig;
	gpioConfig.outValue = CyFalse;
	gpioConfig.driveLowEn = CyTrue;
	gpioConfig.driveHighEn = CyTrue;
	gpioConfig.inputEn = CyFalse;
	gpioConfig.intrMode = CY_U3P_GPIO_NO_INTR;
	CyU3PDeviceGpioOverride (18, CyTrue);
	CyU3PGpioSetSimpleConfig (18, &gpioConfig);
}
static CyU3PTimer powerTimer;
static void PowerTimer (uint32_t arg)
{
    CyU3PEventSet(&glCx3Event, POWER_OFF,
            CYU3P_EVENT_OR);
}

#define CY_FX_GPIOAPP_GPIO_HIGH_EVENT    (1 << 0)   /* GPIO high event */
#define CY_FX_GPIOAPP_GPIO_LOW_EVENT     (1 << 1)   /* GPIO low event */
void CyFxGpioIntrCb (
        uint8_t gpioId /* Indicates the pin that triggered the interrupt */
        )
{
    CyBool_t gpioValue = CyFalse;
    CyU3PReturnStatus_t apiRetStatus = CY_U3P_SUCCESS;

    /* Get the status of the pin */
    apiRetStatus = CyU3PGpioGetValue (gpioId, &gpioValue);
    if (apiRetStatus == CY_U3P_SUCCESS)
    {
        /* Check status of the pin */
        if (gpioValue == CyTrue)
        {
            /* Set GPIO high event */
            CyU3PEventSet(&glCx3Event, CY_FX_GPIOAPP_GPIO_HIGH_EVENT,
                    CYU3P_EVENT_OR);
        }
        else
        {
            /* Set GPIO low Event */
            CyU3PEventSet(&glCx3Event, CY_FX_GPIOAPP_GPIO_LOW_EVENT,
                    CYU3P_EVENT_OR);
        }
    }
}
void SolGpioInit(void)
{
    CyU3PReturnStatus_t apiRetStatus = CY_U3P_SUCCESS;
    CyU3PGpioClock_t gpioClock;
    /* Init the GPIO module */
    gpioClock.fastClkDiv = 2;
    gpioClock.slowClkDiv = 0;
    gpioClock.simpleDiv = CY_U3P_GPIO_SIMPLE_DIV_BY_2;
    gpioClock.clkSrc = CY_U3P_SYS_CLK;
    gpioClock.halfDiv = 0;

    apiRetStatus = CyU3PGpioInit(&gpioClock, CyFxGpioIntrCb);
    if (apiRetStatus != 0)
    {
        /* Error Handling */
        CyU3PDebugPrint (4, "CyU3PGpioInit failed, error code = %d\n", apiRetStatus);
    }

	CyU3PGpioSimpleConfig_t gpioConfig;
	gpioConfig.outValue = CyTrue;
	gpioConfig.driveLowEn = CyTrue;
	gpioConfig.driveHighEn = CyTrue;
	gpioConfig.inputEn = CyFalse;
	gpioConfig.intrMode = CY_U3P_GPIO_NO_INTR;
	CyU3PDeviceGpioOverride (18, CyTrue);
	CyU3PGpioSetSimpleConfig (18, &gpioConfig);

	gpioConfig.outValue = CyFalse;
	gpioConfig.driveLowEn = CyFalse;
	gpioConfig.driveHighEn = CyFalse;
	gpioConfig.inputEn = CyTrue;
	gpioConfig.intrMode = CY_U3P_GPIO_INTR_BOTH_EDGE;
	CyU3PDeviceGpioOverride (17, CyTrue);
	CyU3PGpioSetSimpleConfig (17, &gpioConfig);

	LEDInit(0x9C);
    CyU3PTimerCreate (&powerTimer, PowerTimer, 0x00, POWER_TIME, 0, CYU3P_NO_ACTIVATE);
}

#ifdef FX3_STREAMING
#include "cycx3gpifwaveform.h" /*Get the header file from CY Tech Support and add it to the project*/


#define CY_U3P_CSI_GPIF_BUS_WIDTH_POS       (0x01)
#define CY_U3P_CSI_GPIF_DATA_COUNT_POS      (0x27)

#define CY_U3P_CSI_GPIF_8BIT_PARAM          (0x00000003)
#define CY_U3P_CSI_GPIF_16BIT_PARAM         (0x00000067)
#define CY_U3P_CSI_GPIF_24BIT_PARAM         (0x00000009)
#define CY_U3P_CSI_GPIF_32BIT_PARAM         (0x0000006C)

typedef enum CyU3PGpifBusWidth_t
{
    CY_U3P_GPIF_BUS_8 = 0,           /**< Use an 8-Bit data bus */
    CY_U3P_GPIF_BUS_16,              /**< Use a 16-Bit data bus */
    CY_U3P_GPIF_BUS_24,               /**< Use a 24-Bit data bus */
    CY_U3P_GPIF_BUS_32               /**< Use a 32-Bit data bus */

} CyU3PGpifBusWidth_t;

CyU3PFX3GpifLoad (CyU3PGpifBusWidth_t busWidth, uint32_t bufferSize )
{

    /* Update the GPIF Waveform based on GPIF width requested. */
    switch (busWidth)
    {
        case CY_U3P_GPIF_BUS_8:
        	CyFxGpifRegValue[CY_U3P_CSI_GPIF_BUS_WIDTH_POS] = CY_U3P_CSI_GPIF_8BIT_PARAM;
        	CyFxGpifRegValue[CY_U3P_CSI_GPIF_DATA_COUNT_POS] = bufferSize-1;
           break;
        case CY_U3P_GPIF_BUS_16:
        	CyFxGpifRegValue[CY_U3P_CSI_GPIF_BUS_WIDTH_POS] = CY_U3P_CSI_GPIF_16BIT_PARAM;
           if( (bufferSize & 0x1) != 0)
               return CY_U3P_ERROR_BAD_ARGUMENT;
           CyFxGpifRegValue[CY_U3P_CSI_GPIF_DATA_COUNT_POS] = (bufferSize / 2) - 1;
           break;
        case CY_U3P_GPIF_BUS_24:
        	CyFxGpifRegValue[CY_U3P_CSI_GPIF_BUS_WIDTH_POS] = CY_U3P_CSI_GPIF_24BIT_PARAM;

           if( (bufferSize % 3) != 0)
               return CY_U3P_ERROR_BAD_ARGUMENT;
           CyFxGpifRegValue[CY_U3P_CSI_GPIF_DATA_COUNT_POS] = (bufferSize / 3) - 1;
           break;

        case CY_U3P_GPIF_BUS_32:
        	CyFxGpifRegValue[CY_U3P_CSI_GPIF_BUS_WIDTH_POS] = CY_U3P_CSI_GPIF_32BIT_PARAM;

           if( (bufferSize % 4) != 0)
               return CY_U3P_ERROR_BAD_ARGUMENT;
           CyFxGpifRegValue[CY_U3P_CSI_GPIF_DATA_COUNT_POS] = (bufferSize / 4) - 1;
           break;
       default:
           return CY_U3P_ERROR_BAD_ARGUMENT;
    }

    return CyU3PGpifLoad(&CyFxGpifConfig);
}
#endif




static volatile uint32_t glDMATxCount = 0;      /* Counter used to count the Dma Transfers */
static volatile uint32_t glDmaDone = 0;
static volatile uint8_t  glActiveSocket = 0;
static CyBool_t glHitFV = CyFalse;             /* Flag used for state of FV signal. */
static CyBool_t glMipiActive = CyFalse;        /* Flag set to true whin Mipi interface is active. Used for Suspend/Resume. */
static CyBool_t glIsClearFeature = CyFalse;    /* Flag to signal when AppStop is called from the ClearFeature request. Needed
                                                  to clear endpoint data toggles. */
static volatile CyBool_t glLpmDisable = CyTrue;/* Flag used to Enable/Disable low USB 3.0 LPM */

/* UVC Header */
static uint8_t glUVCHeader[CX3_UVC_HEADER_LENGTH] =
{
    0x0C,                           /* Header Length */
    0x8C,                           /* Bit field header field */
    0x00,0x00,0x00,0x00,            /* Presentation time stamp field */
    0x00,0x00,0x00,0x00,0x00,0x00   /* Source clock reference field */
};

/* Video Probe Commit Control */
static uint8_t glCommitCtrl[CX3_UVC_MAX_PROBE_SETTING_ALIGNED];
static uint8_t glCurrentFrameIndex = 1;

static CyU3PDmaMultiChannel glChHandleUVCStream;       /* DMA Channel Handle for UVC Stream  */
static CyBool_t glIsApplnActive = CyFalse;             /* Whether the Mipi->USB application is active or not. */
static CyBool_t glIsConfigured = CyFalse;              /* Whether Application is in configured state or not */
static CyBool_t glIsStreamingStarted = CyFalse;        /* Whether streaming has started - Used for MAC OS support*/


uint8_t dma_reset_flag = 0;

#ifdef RESET_TIMER_ENABLE

/* Maximum frame transfer time in milli-seconds. */
#define TIMER_PERIOD    (300)

/* Timer used to track frame transfer time. */
static CyU3PTimer UvcTimer;

static void
CyCx3UvcAppProgressTimer (
        uint32_t arg)
{
    /* This frame has taken too long to complete. Notify the thread to abort the frame and restart streaming. */
    dma_reset_flag = 1;
    CyU3PEventSet(&glCx3Event, CX3_DMA_RESET_EVENT,CYU3P_EVENT_OR);
}

#endif

#ifdef STILL_CAPTURE_ENABLE

static CyU3PEvent glStillImageEvent;    /*Still image event group. */

static uint8_t  glStillCommitCtrl[CX3_UVC_MAX_PROBE_SETTING_ALIGNED];	/*Still Commit Control Array*/
static uint8_t  glStillReq = 0;											/*Still Trigger Control Array*/
static uint8_t  glStillFrameIndex = 1;									/*Frame Index for Still Capture*/
static CyBool_t glStillFlag = CyFalse;									/*Still Image Event Flag*/

/* Still Probe Control Setting */
uint8_t glStillProbeCtrl[CX3_UVC_MAX_STILL_PROBE_SETTING] =
{
    0x01,                            /* Use 1st Video format index */
    0x01,                            /* Use 1st Video frame index */
    0x00,							 /* Compression quality */
    0x00, 0xC6, 0x99, 0x00,          /* Max video frame size in bytes (Highest resolution frame size) */
    0x00, 0x90, 0x00, 0x00           /* No. of bytes device can rx in single payload = 16KB */
};
#endif

#ifdef PRINT_FRAME_INFO
int32_t TxCount = 0;
int32_t RxCount = 0;
int32_t TxCountflag = 0;
int32_t RxCountflag = 0;
int32_t Printflag = 0;
int32_t FrameCount = 0;
int32_t PartialBufSize = 0;
uint32_t time0 = 0, time1 = 0;
uint16_t fpsflag = 0;
uint16_t gettimeflag = 0;
#endif



/* Application critical error handler */
void
CyCx3UvcAppErrorHandler (
        CyU3PReturnStatus_t status        /* API return status */
        )
{
    /* Application failed with the error code status */

    /* Add custom debug or recovery actions here */

    /* Loop indefinitely */
    for (;;)
    {
        /* Thread sleep : 100 ms */
        CyU3PThreadSleep (100);
    }
}


/* UVC header addition function */
static void
CyCx3UvcAppAddHeader (
        uint8_t *buffer_p,      /* Buffer pointer */
        uint8_t frameInd        /* EOF or normal frame indication */
        )
{
    /* Copy header to buffer */
    CyU3PMemCopy (buffer_p, (uint8_t *)glUVCHeader, CX3_UVC_HEADER_LENGTH);

    /* Check if last packet of the frame. */
    if (frameInd == CX3_UVC_HEADER_EOF)
    {
        /* Modify UVC header to toggle Frame ID */
        glUVCHeader[1] ^= CX3_UVC_HEADER_FRAME_ID;

        /* Indicate End of Frame in the buffer */
        buffer_p[1] |=  CX3_UVC_HEADER_EOF;
    }
}


/* This function starts the video streaming application. It is called
 * when there is a SET_INTERFACE event for alternate interface 1
 * (in case of UVC over Isochronous Endpoint usage) or when a
 * COMMIT_CONTROL(SET_CUR) request is received (when using BULK only UVC).
 */
CyU3PReturnStatus_t
CyCx3UvcAppStart (
        void)
{
#ifdef CX3_DEBUG_ENABLED
    uint8_t SMState = 0;
#endif
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;

    glIsApplnActive = CyTrue;
    glDmaDone       = 0;
    glDMATxCount    = 0;
    glHitFV         = CyFalse;
    glLpmDisable    = CyTrue;

#ifdef RESET_TIMER_ENABLE
    CyU3PTimerStop (&UvcTimer);
#endif

    /* Place the EP in NAK mode before cleaning up the pipe. */
    CyU3PUsbSetEpNak (CX3_EP_BULK_VIDEO, CyTrue);
    CyU3PBusyWait (100);

    /* Reset USB EP and DMA */
    CyU3PUsbFlushEp(CX3_EP_BULK_VIDEO);
    status = CyU3PDmaMultiChannelReset (&glChHandleUVCStream);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4,"\n\rAplnStrt:ChannelReset Err = 0x%x", status);
        return status;
    }

    status = CyU3PDmaMultiChannelSetXfer (&glChHandleUVCStream, 0, 0);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAplnStrt:SetXfer Err = 0x%x", status);
        return status;
    }
    CyU3PUsbSetEpNak (CX3_EP_BULK_VIDEO, CyFalse);
    CyU3PBusyWait (200);



    glActiveSocket = 0;
    CyU3PGpifSMSwitch(CX3_INVALID_GPIF_STATE, CX3_START_SCK0,
            CX3_INVALID_GPIF_STATE, ALPHA_CX3_START_SCK0, CX3_GPIF_SWITCH_TIMEOUT);

    CyU3PThreadSleep (10);

#ifdef CX3_DEBUG_ENABLED
    CyU3PGpifGetSMState(&SMState);
    CyU3PDebugPrint (4, "\n\rAplnStrt:SMState = 0x%x",SMState);
#endif

    /* Wake Mipi interface and Image Sensor */
#ifndef FX3_STREAMING
    CyU3PMipicsiWakeup();
#endif
    CyCx3_ImageSensor_Wakeup();
    glMipiActive = CyTrue;

    CyCx3_ImageSensor_Trigger_Autofocus();
    return CY_U3P_SUCCESS;
}

/* This function stops the video streaming. It is called from the USB event
 * handler, when there is a reset / disconnect or SET_INTERFACE for alternate
 * interface 0 in case of ischronous implementation or when a Clear Feature (Halt)
 * request is recieved (in case of bulk only implementation).
 */
void
CyCx3UvcAppStop (
        void)
{
#ifdef CX3_DEBUG_ENABLED
    uint8_t SMState = 0;
#endif

    /* Stop the image sensor and CX3 mipi interface */
#ifndef FX3_STREAMING
    CyU3PMipicsiSleep();
#endif
    CyCx3_ImageSensor_Sleep();

    glMipiActive = CyFalse;

#ifdef RESET_TIMER_ENABLE
    CyU3PTimerStop (&UvcTimer);
#endif

#ifdef CX3_DEBUG_ENABLED
    CyU3PGpifGetSMState(&SMState);
    CyU3PDebugPrint (4, "\n\rAplnStop:SMState = 0x%x",SMState);
#endif

    /* Pause the GPIF interface*/
	CyU3PGpifDisable(CyFalse);
	
    /* Update the flag so that the application thread is notified of this. */
    glIsApplnActive = CyFalse;

    CyU3PUsbSetEpNak (CX3_EP_BULK_VIDEO, CyTrue);
    CyU3PBusyWait (100);

    /* Abort and destroy the video streaming channel */
    /* Reset the channel: Set to DSCR chain starting point in PORD/CONS SCKT; set DSCR_SIZE field in DSCR memory*/
    CyU3PDmaMultiChannelReset(&glChHandleUVCStream);
    CyU3PThreadSleep(25);

    /* Flush the endpoint memory */
    CyU3PUsbFlushEp(CX3_EP_BULK_VIDEO);
    CyU3PUsbSetEpNak (CX3_EP_BULK_VIDEO, CyFalse);
    CyU3PBusyWait (200);

    /* Clear the stall condition and sequence numbers if ClearFeature. */
    if (glIsClearFeature)
    {
        CyU3PUsbStall (CX3_EP_BULK_VIDEO, CyFalse, CyTrue);
        glIsClearFeature = CyFalse;
    }
    glDMATxCount = 0;
    glDmaDone = 0;

    /* Enable USB 3.0 LPM */
    CyU3PUsbLPMEnable ();
}

/* GpifCB callback function is invoked when FV triggers GPIF interrupt */
void
CyCx3UvcAppGpifCB (
        CyU3PGpifEventType event,
        uint8_t currentState
        )
{
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;
    /* Handle interrupt from the State Machine */
    if (event == CYU3P_GPIF_EVT_SM_INTERRUPT)
    {
        switch (currentState)
        {
            case CX3_PARTIAL_BUFFER_IN_SCK0:
                {
                    /* Wrapup Socket 0*/
                    status = CyU3PDmaMultiChannelSetWrapUp (&glChHandleUVCStream, 0);
                    if (status != CY_U3P_SUCCESS)
                    {
                        CyU3PDebugPrint (4, "\n\rGpifCB:WrapUp SCK0 Err = 0x%x", status);
                    }
                }
                break;

            case CX3_PARTIAL_BUFFER_IN_SCK1:
                {
                    /* Wrapup Socket 1 */
                    status = CyU3PDmaMultiChannelSetWrapUp (&glChHandleUVCStream, 1);
                    if (status != CY_U3P_SUCCESS)
                    {
                        CyU3PDebugPrint (4, "\n\rGpifCB:WrapUp SCK1 Err = 0x%x", status);
                    }
                }
                break;

            default:
                break;
        }
    }
}


/* DMA callback function to handle the produce and consume events. */
    void
CyCx3UvcAppDmaCallback (
        CyU3PDmaMultiChannel   *chHandle,
        CyU3PDmaCbType_t  type,
        CyU3PDmaCBInput_t *input
        )
{
    CyU3PDmaBuffer_t dmaBuffer;
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;

    if (type == CY_U3P_DMA_CB_PROD_EVENT)
    {
        /* This is a produce event notification to the CPU. This notification is
         * received upon reception of every buffer. The buffer will not be sent
         * out unless it is explicitly committed. The call shall fail if there
         * is a bus reset / usb disconnect or if there is any application error. */

        /* Disable USB 3.0 LPM while Buffer is being transmitted out*/
        if ((CyU3PUsbGetSpeed () == CY_U3P_SUPER_SPEED) && (glLpmDisable))
        {
            CyU3PUsbLPMDisable ();
            CyU3PUsbSetLinkPowerState (CyU3PUsbLPM_U0);
            CyU3PBusyWait (200);
            glLpmDisable = CyFalse;

#ifdef RESET_TIMER_ENABLE
            CyU3PTimerStart (&UvcTimer);
#endif

#ifdef PRINT_FRAME_INFO
            if (gettimeflag == 0)
            {
            time0 = CyU3PGetTime();
            //framecount = FrameCount;
            gettimeflag = 1;
            }
#endif
        }

        status = CyU3PDmaMultiChannelGetBuffer(chHandle, &dmaBuffer, CYU3P_NO_WAIT);
        while (status == CY_U3P_SUCCESS)
        {
            /* Add Headers*/
            if(dmaBuffer.count < CX3_UVC_DATA_BUF_SIZE)
            {
#ifdef UVC_APPLICATION
                CyCx3UvcAppAddHeader ((dmaBuffer.buffer - CX3_UVC_PROD_HEADER), CX3_UVC_HEADER_EOF);
#endif
                glHitFV = CyTrue;
                
#ifdef PRINT_FRAME_INFO
                FrameCount++;
                PartialBufSize = dmaBuffer.count;
                RxCountflag = RxCount;
                TxCountflag = TxCount;
                Printflag = 1;

                if ((FrameCount % 30) == 0)
                {
                	time1 = CyU3PGetTime();
                	fpsflag = 1;
                	gettimeflag = 0;
                }

#endif
            }
            else
            {
#ifdef UVC_APPLICATION            
                CyCx3UvcAppAddHeader ((dmaBuffer.buffer - CX3_UVC_PROD_HEADER), CX3_UVC_HEADER_FRAME);
#endif                
            }
            
            /* Commit Buffer to USB*/
#ifdef UVC_APPLICATION            
            status = CyU3PDmaMultiChannelCommitBuffer (chHandle, (dmaBuffer.count + 12), 0);
#else
			status = CyU3PDmaMultiChannelCommitBuffer (chHandle, (dmaBuffer.count), 0);
#endif            
            if (status != CY_U3P_SUCCESS)
            {
                   CyU3PEventSet(&glCx3Event, CX3_DMA_RESET_EVENT,CYU3P_EVENT_OR);
                   break;
            }
            else
            {
#ifdef PRINT_FRAME_INFO
            	TxCount++;
#endif
                glDMATxCount++;
                glDmaDone++;
            }

            glActiveSocket ^= 1; /* Toggle the Active Socket */
            status = CyU3PDmaMultiChannelGetBuffer(chHandle, &dmaBuffer, CYU3P_NO_WAIT);
        }
    }
    else if(type == CY_U3P_DMA_CB_CONS_EVENT)
    {
#ifdef PRINT_FRAME_INFO
    	RxCount++;
#endif
        glDmaDone--;
        glIsStreamingStarted = CyTrue;

        /* Check if Frame is completely transferred */
        if ((glHitFV == CyTrue) && (glDmaDone == 0))
        {
        
#ifdef PRINT_FRAME_INFO
            TxCount = 0;
            RxCount = 0;
#endif
            glHitFV = CyFalse;
            glDMATxCount=0;

#ifdef RESET_TIMER_ENABLE
            CyU3PTimerStop (&UvcTimer);
#endif

            if (glActiveSocket)
                CyU3PGpifSMSwitch(CX3_INVALID_GPIF_STATE, CX3_START_SCK1,
                        CX3_INVALID_GPIF_STATE, ALPHA_CX3_START_SCK1, CX3_GPIF_SWITCH_TIMEOUT);
            else
                CyU3PGpifSMSwitch(CX3_INVALID_GPIF_STATE, CX3_START_SCK0,
                        CX3_INVALID_GPIF_STATE, ALPHA_CX3_START_SCK0, CX3_GPIF_SWITCH_TIMEOUT);

            CyU3PUsbLPMEnable ();
            glLpmDisable = CyTrue;

#ifdef RESET_TIMER_ENABLE
            CyU3PTimerModify (&UvcTimer, TIMER_PERIOD, 0);
#endif
#ifdef STILL_CAPTURE_ENABLE
			if(glStillFlag==CyTrue) //still image
			{
				CyU3PEventSet(&glStillImageEvent, CX3_STILL_IMAGE_EVENT, CYU3P_EVENT_OR);
			}
#endif
        }
    }
}


/* This is the Callback function to handle the USB Events */
static void
CyCx3UvcAppUSBEventCB (
        CyU3PUsbEventType_t evtype,     /* Event type */
        uint16_t            evdata      /* Event data */
        )
{
    uint8_t interface = 0, altSetting = 0;

    switch (evtype)
    {
        case CY_U3P_USB_EVENT_SUSPEND:
            /* Suspend the device with Wake On Bus Activity set */
            glIsStreamingStarted = CyFalse;
            CyU3PEventSet (&glCx3Event, CX3_USB_SUSP_EVENT_FLAG, CYU3P_EVENT_OR);
            break;

        case CY_U3P_USB_EVENT_SETINTF:
            /* Start the video streamer application if the
             * interface requested was 1. If not, stop the
             * streamer. */
            interface = CY_U3P_GET_MSB(evdata);
            altSetting = CY_U3P_GET_LSB(evdata);
            
            /* Make sure that the endpoint toggles/sequence numbers are cleared. */
            glIsClearFeature = CyTrue;
            
#if CX3_DEBUG_ENABLED
            CyU3PDebugPrint(4,"\n\rUsbCB: IF = %d, ALT = %d", interface, altSetting);
#endif
            glIsStreamingStarted = CyFalse;
            if ((altSetting == CX3_UVC_STREAM_INTERFACE) && (interface == 1))
            {
                /* Stop the application before re-starting. */
                if (glIsApplnActive)
                {
#if CX3_DEBUG_ENABLED
                    CyU3PDebugPrint (4, "\n\rUsbCB:Call AppStop");
#endif
                    CyCx3UvcAppStop ();
                }
                CyCx3UvcAppStart ();
                break;
            }

        /* Intentional Fall-through all cases */
        case CY_U3P_USB_EVENT_SETCONF:
        case CY_U3P_USB_EVENT_RESET:
        case CY_U3P_USB_EVENT_DISCONNECT:
        case CY_U3P_USB_EVENT_CONNECT:
            glIsStreamingStarted = CyFalse;
            if (evtype == CY_U3P_USB_EVENT_SETCONF)
                glIsConfigured = CyTrue;
            else
                glIsConfigured = CyFalse;

            /* Stop the video streamer application and enable LPM. */
            CyU3PUsbLPMEnable ();
            if (glIsApplnActive)
            {
#if CX3_DEBUG_ENABLED
                CyU3PDebugPrint (4, "\n\rUsbCB:Call AppStop");
#endif
                CyCx3UvcAppStop ();
            }
            break;

        default:
            break;
    }
}

/* Callback for LPM requests. Always return true to allow host to transition device
 * into required LPM state U1/U2/U3. When data trasmission is active LPM management
 * is explicitly desabled to prevent data transmission errors.
 */
static CyBool_t
CyCx3UvcAppLPMRqtCB (
        CyU3PUsbLinkPowerMode link_mode         /*USB 3.0 linkmode requested by Host */
        )
{
    return CyTrue;
}

#ifdef STILL_CAPTURE_ENABLE

/*	Set the still image resolutions through this function. This function lists all the
 *  supported resolutions in SuperSpeed and HighSpeed. The frame index of resolutions
 *  supported in Still Capture can be different from the frame index of resolutions supported
 *  in Video streaming.
 */
static void
CyCx3UvcAppImageSensorSetStillResolution(
        uint8_t resolution_index
        )
{
	CyU3PReturnStatus_t status = CY_U3P_SUCCESS;
	switch (CyU3PUsbGetSpeed ())
	{
		case CY_U3P_SUPER_SPEED:
			switch (resolution_index)
			{
			
			}
			break;
	
		case CY_U3P_HIGH_SPEED:
			switch (resolution_index)
			{
			
			}
			break;
	}
}

#endif

/*	Set the video resolution through this function. This function lists all the
 *  supported resolutions in SuperSpeed and HighSpeed. The frame index of resolutions
 *  supported in Still Capture can be different from the frame index of resolutions supported
 *  in Video streaming.
 */
static void
CyCx3UvcAppImageSensorSetVideoResolution(
        uint8_t resolution_index
        )
{
	CyU3PReturnStatus_t status = CY_U3P_SUCCESS;
	switch (CyU3PUsbGetSpeed ())
	{
		case CY_U3P_SUPER_SPEED:
			switch (resolution_index)
			{
			
					
				case 0x01:
					/* Write 3264x2448x25Settings */
#ifndef FX3_STREAMING
					CyU3PMipicsiSetPhyTimeDelay(1, phy);
					status = CyU3PMipicsiSetIntfParams (&SOL846_RAW10_3264x2448x25, CyFalse);
					//status = CyU3PMipicsiSetIntfParams (&SOL846_RAW8_3264x2448x25, CyFalse);
					if (status != CY_U3P_SUCCESS)
					{
						CyU3PDebugPrint (4, "\n\rUSBStpCB:SetIntfParams SS1 Err = 0x%x", status);
					}
#endif
					CyCx3_ImageSensor_Set_3264x2448x25 ();
					break;				
				
			}
			break;

		case CY_U3P_HIGH_SPEED:
			switch (resolution_index)
			{
			
					
			}
			break;
	}
}

static void
CyCx3UvcAppHandleSetCurReq (
        uint16_t wValue
        )
{
    CyU3PReturnStatus_t status;
    uint16_t readCount = 0;

    /* Get the UVC probe/commit control data from EP0 */
    status = CyU3PUsbGetEP0Data(CX3_UVC_MAX_PROBE_SETTING_ALIGNED, glCommitCtrl, &readCount);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rUSB Setup CB:SET_CUR:GetEP0Data Err = 0x%x", status);
        return;
    }

    /* Check the read count. Expecting a count of CX3_UVC_MAX_PROBE_SETTING bytes. */
    if (readCount > (uint16_t)CX3_UVC_MAX_PROBE_SETTING)
    {
        CyU3PDebugPrint (4, "\n\rUSB Setup CB:Invalid SET_CUR Rqt Len");
        return;
    }

    /* Set Probe Control */
    if (wValue == CX3_UVC_VS_PROBE_CONTROL)
    {
        glCurrentFrameIndex = glCommitCtrl[3];
    }
    else
    {
        /* Set Commit Control and Start Streaming*/
        if (wValue == CX3_UVC_VS_COMMIT_CONTROL)
        {
        	CyCx3UvcAppImageSensorSetVideoResolution (glCommitCtrl[3]);
			
            if (glIsApplnActive)
            {
#ifdef CX3_DEBUG_ENABLED
                CyU3PDebugPrint (4, "\n\rUSB Setup CB:Call AppSTOP1");
#endif
                CyCx3UvcAppStop();
            }

            CyCx3UvcAppStart();
        }
    }
}

/*Returns the pointer to the Probe Control structure for the corresponding frame index.*/
uint8_t * 
CyCx3UvcAppGetProbeControlData (
        CyU3PUSBSpeed_t usbConType,
        uint8_t         frameIndex
        )
{
    if (usbConType == CY_U3P_SUPER_SPEED)
    { 
       if (frameIndex == 1)
        {
        	/* 3264 x 2448 @25.0 fps */
            return ((uint8_t *) gl3264x2448x25ProbeCtrl);
        }          
    }
    else if (usbConType == CY_U3P_HIGH_SPEED)
    { 
    }
    else
    {
       
    }

    return NULL;
}

/* Callback to handle the USB Setup Requests and UVC Class events */
static CyBool_t
CyCx3UvcAppUSBSetupCB (
        uint32_t setupdat0,     /* SETUP Data 0 */
        uint32_t setupdat1      /* SETUP Data 1 */
        )
{
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;
    uint8_t   bRequest, bType,bRType, bTarget;
    uint16_t  wValue, wIndex;
    uint8_t   ep0Buf[2];
    uint8_t   temp = 0;
    CyBool_t  isHandled = CyFalse;
    uint8_t   *ctrl_src = 0;
    uint8_t	  state = 0;

    uint8_t rxData;
    uint8_t txData;
    uint16_t readCount = 0;

    uint8_t i = 0;
#ifdef STILL_CAPTURE_ENABLE
    uint32_t  eventFlag;
    uint16_t  readCount = 0;
#endif

#if CX3_DEBUG_ENABLED
    uint16_t wLength;
#endif

    /* Decode the fields from the setup request. */
    bRType   = (setupdat0 & CY_U3P_USB_REQUEST_TYPE_MASK);
    bType    = (bRType & CY_U3P_USB_TYPE_MASK);
    bTarget  = (bRType & CY_U3P_USB_TARGET_MASK);
    bRequest = ((setupdat0 & CY_U3P_USB_REQUEST_MASK) >> CY_U3P_USB_REQUEST_POS);
    wValue   = ((setupdat0 & CY_U3P_USB_VALUE_MASK)   >> CY_U3P_USB_VALUE_POS);
    wIndex   = ((setupdat1 & CY_U3P_USB_INDEX_MASK)   >> CY_U3P_USB_INDEX_POS);

#if CX3_DEBUG_ENABLED
    wLength  = ((setupdat1 & CY_U3P_USB_LENGTH_MASK)  >> CY_U3P_USB_LENGTH_POS);
    CyU3PDebugPrint(4, "\n\rbRType = 0x%x, bRequest = 0x%x, wValue = 0x%x, wIndex = 0x%x, wLength= 0x%x",
            bRType, bRequest, wValue, wIndex, wLength);
#endif

    /* ClearFeature(Endpoint_Halt) received on the Streaming Endpoint. Stop Streaming */
    if((bTarget == CY_U3P_USB_TARGET_ENDPT) && (bRequest == CY_U3P_USB_SC_CLEAR_FEATURE)
            && (wIndex == CX3_EP_BULK_VIDEO) && (wValue == CY_U3P_USBX_FS_EP_HALT))
    {
        if ((glIsApplnActive) && (glIsStreamingStarted))
        {
            glIsClearFeature = CyTrue;
            CyCx3UvcAppStop();
        }

        return CyFalse;
    }

    if(bRType == CY_U3P_USB_GS_DEVICE)
    {
        /* Make sure that we bring the link back to U0, so that the ERDY can be sent. */
        if (CyU3PUsbGetSpeed () == CY_U3P_SUPER_SPEED)
            CyU3PUsbSetLinkPowerState (CyU3PUsbLPM_U0);
    }
    if((bRType == 0x1) && (bRequest == 0x3) && (wIndex == 0x100)){
    	//setLedBrightness(0);
    }

    if ((bTarget == CY_U3P_USB_TARGET_INTF) && ((bRequest == CY_U3P_USB_SC_SET_FEATURE)
                || (bRequest == CY_U3P_USB_SC_CLEAR_FEATURE)) && (wValue == 0))
    {
#if CX3_DEBUG_ENABLED
        CyU3PDebugPrint (4, "\n\rStpCB:In SET_FTR %d::%d", glIsApplnActive, glIsConfigured);
#endif
        if (glIsConfigured)
        {
            CyU3PUsbAckSetup ();
        }
        else
        {
            CyU3PUsbStall (0, CyTrue, CyFalse);
        }

        return CyTrue;
    }

    if ((bRequest == CY_U3P_USB_SC_GET_STATUS) && (bTarget == CY_U3P_USB_TARGET_INTF))
    {
        /* We support only interface 0. */
        if (wIndex == 0)
        {
            ep0Buf[0] = 0;
            ep0Buf[1] = 0;
            CyU3PUsbSendEP0Data (0x02, ep0Buf);
        }
        else
            CyU3PUsbStall (0, CyTrue, CyFalse);
        return CyTrue;
    }
    
    /* Check for UVC Class Requests */
    if (bType == CY_U3P_USB_CLASS_RQT)
    {
        /* Requests to the Video Streaming Interface (IF 1) */
        if ((CY_U3P_GET_LSB (wIndex)) == CX3_UVC_STREAM_INTERFACE)
        {
    		if((wValue == CX3_UVC_VS_PROBE_CONTROL) || (wValue == CX3_UVC_VS_COMMIT_CONTROL))
    		{
				switch (bRequest)
				{
					case CX3_USB_UVC_GET_INFO_REQ:
                        {
                            ep0Buf[0] = 3;
                            CyU3PUsbSendEP0Data (1, (uint8_t *)ep0Buf);
                            isHandled = CyTrue;
                        }
						break;

					case CX3_USB_UVC_GET_LEN_REQ:
                        {
                            ep0Buf[0] = CX3_UVC_MAX_PROBE_SETTING;
                            CyU3PUsbSendEP0Data (1, (uint8_t *)ep0Buf);
                            isHandled = CyTrue;
                        }
						break;

					case CX3_USB_UVC_GET_CUR_REQ:
					case CX3_USB_UVC_GET_MIN_REQ:
					case CX3_USB_UVC_GET_MAX_REQ:
					case CX3_USB_UVC_GET_DEF_REQ:
                        {
                            /* Host requests for probe data of 34 bytes (UVC 1.1) or 26 Bytes (UVC1.0). Send it over EP0. */   
                            ctrl_src = CyCx3UvcAppGetProbeControlData (CyU3PUsbGetSpeed (), glCurrentFrameIndex);                                            
                            if (ctrl_src != 0)
                            {
                                CyU3PMemCopy (glProbeCtrl, (uint8_t *)ctrl_src, CX3_UVC_MAX_PROBE_SETTING);
                                
                                status = CyU3PUsbSendEP0Data(CX3_UVC_MAX_PROBE_SETTING, glProbeCtrl);
                                if (status != CY_U3P_SUCCESS)
                                {
                                    CyU3PDebugPrint (4, "\n\rUSB Setup CB:GET_CUR:SendEP0Data Err = 0x%x", status);
                                }
                            }
                            else
                            {
                                CyU3PUsbStall (0, CyTrue, CyFalse);
                            }
                            
                            isHandled = CyTrue;
                        }
                        break;

					case CX3_USB_UVC_SET_CUR_REQ:
                        {
                            CyCx3UvcAppHandleSetCurReq (wValue);
                            isHandled = CyTrue;
                        }
						break;

					default:
						isHandled = CyFalse;
						break;
				}
    		}
#ifdef STILL_CAPTURE_ENABLE
    		else if((wValue == CX3_UVC_VS_STILL_PROBE_CONTROL) || (wValue == CX3_UVC_VS_STILL_COMMIT_CONTROL))	
			{
				switch (bRequest)
				{
					case CX3_USB_UVC_GET_CUR_REQ:
					case CX3_USB_UVC_GET_MIN_REQ:
					case CX3_USB_UVC_GET_MAX_REQ:
                        {
                            CyU3PDebugPrint(4,"\n\rGet cur Still probe index = %d", glStillFrameIndex);
                            glStillProbeCtrl[1] = glStillFrameIndex;
                            
                            status = CyU3PUsbSendEP0Data(CX3_UVC_MAX_STILL_PROBE_SETTING, (uint8_t*)glStillProbeCtrl);
                            if(status != CY_U3P_SUCCESS)
                                CyU3PDebugPrint(4,"\rStill CyU3PUsbSendEP0Data Failed 0x%x\r\n",status);
                        }
						break;

					case CX3_USB_UVC_SET_CUR_REQ:
                        {
                            /* Get the UVC probe/commit control data from EP0 */
                            status = CyU3PUsbGetEP0Data(16, glStillCommitCtrl, &readCount);
                            if(status != CY_U3P_SUCCESS)
                                CyU3PDebugPrint(4,"\rStill CyU3PUsbGetEP0Data Failed 0x%x\r\n",status);
                            
                            glStillFrameIndex = glStillCommitCtrl[1];
                            CyU3PDebugPrint(4,"\n\rSet cur Still probe index = %d", glStillFrameIndex);
                        }
                        break;
                }
                return CyTrue;
            }
            else if (wValue == CX3_UVC_VS_STILL_IMAGE_TRIGGER_CONTROL)
    		{
				status = CyU3PUsbGetEP0Data(16, &glStillReq, &readCount);
				if(status != CY_U3P_SUCCESS)
					CyU3PDebugPrint(4,"\rStill CyU3PUsbGetEP0Data Failed 0x%x\r\n",status);

				glStillFlag = CyTrue;
				CyU3PEventGet (&glStillImageEvent,CX3_STILL_IMAGE_EVENT, CYU3P_EVENT_OR_CLEAR, &eventFlag, 500);
				CyCx3UvcAppStop();

				CyU3PDebugPrint(4,"\n\rStill trig Still probe index = %d", glStillFrameIndex);
				CyCx3UvcAppImageSensorSetStillResolution (glStillFrameIndex);

                glUVCHeader[1] ^= CX3_UVC_HEADER_STI;
				CyCx3UvcAppStart ();
				CyU3PDebugPrint(4,"\n\rStill Frame start");

				CyU3PEventGet (&glStillImageEvent, CX3_STILL_IMAGE_EVENT, CYU3P_EVENT_OR_CLEAR, &eventFlag, 500);

				CyU3PDebugPrint(4,"\n\rStill Frame end");
				CyCx3UvcAppStop ();
				glUVCHeader[1] ^= CX3_UVC_HEADER_STI;
				glStillFlag = CyFalse;

				CyCx3UvcAppImageSensorSetVideoResolution (glCurrentFrameIndex);
				CyCx3UvcAppStart ();
				return CyTrue;
    		}
#endif
        }

        /* Request addressed to the Video Control Interface */
        else if (CY_U3P_GET_LSB(wIndex) == CX3_UVC_CONTROL_INTERFACE)
        {
            /* Respond to VC_REQUEST_ERROR_CODE_CONTROL and stall every other request as this example does
               not support any of the Video Control features */
            if ((wValue == CX3_UVC_VC_REQUEST_ERROR_CODE_CONTROL) && (wIndex == 0x00))
            {
                temp = CX3_UVC_ERROR_INVALID_CONTROL;
                status = CyU3PUsbSendEP0Data(0x01, &temp);
                if (status != CY_U3P_SUCCESS)
                {
                    CyU3PDebugPrint (4, "\n\rUSBStpCB:VCI SendEP0Data = %d", status);
                }

                isHandled = CyTrue;

                isWatchDogFlag = CyFalse;
            }
            if ((wIndex == 0x0200) && (wValue == SOL_I2C_RW)){
				switch (bRequest)
				{
				case CX3_USB_UVC_GET_INFO_REQ:
				case CX3_USB_UVC_GET_MIN_REQ:
				case CX3_USB_UVC_GET_MAX_REQ:
				case CX3_USB_UVC_GET_RES_REQ:
				case CX3_USB_UVC_GET_DEF_REQ:
					HandleOneByte(bRequest);
					break;
				case CX3_USB_UVC_GET_CUR_REQ:
					switch(cmd){
					case CMD_READ_HUMI_TEMP:
						if(count == 0){
							CyU3PUsbSendEP0Data(2,&Humidity);
							count++;
						}
						else{
							CyU3PUsbSendEP0Data(2,&Temperature);
							count = 0;
						}
						break;
					case CMD_READ_EXPOSURE:
						if(count == 0){
							CyU3PUsbSendEP0Data(2, &exp_h);
							count++;
						}
						else{
							CyU3PUsbSendEP0Data(2, &exp_l);
							count = 0;
						}
						break;
					case CMD_READ_LED:
						CyU3PUsbSendEP0Data(2, &bright);
						break;
					case CMD_READ_A2D1:
						CyU3PUsbSendEP0Data(1, &sensor_data1);
						break;
					case CMD_READ_A2D2:
						if(count == 0){
							CyU3PUsbSendEP0Data(1, &sensor_data1);
							count++;
						}
						else{
							CyU3PUsbSendEP0Data(1, &sensor_data2);
							count = 0;
						}
						break;
					default:
						cmd = 0x00;
					}
					break;
				case CX3_USB_UVC_SET_CUR_REQ:
					status = CyU3PUsbGetEP0Data(2,&rxData,&readCount);
					if (status != CY_U3P_SUCCESS){
						CyU3PDebugPrint (4, "\n\rGetEP0Data Error = %d", status);
					}
					sol_i2c_buffer[sol_i2c_buf_index] = rxData;
					sol_i2c_bytes = sol_i2c_buffer[0];

					if(sol_i2c_buf_index == sol_i2c_bytes){
						CyU3PDebugPrint (4, "\n\rbuf[0]=0x%x, buf[1]=0x%x, buf[2]=0x%x, buf[3] = 0x%x, buf[4] = 0x%x, buf[5] = 0x%x, buf[6] = 0x%x",
													sol_i2c_buffer[0],sol_i2c_buffer[1],sol_i2c_buffer[2],sol_i2c_buffer[3],sol_i2c_buffer[4],sol_i2c_buffer[5],sol_i2c_buffer[6]);

						cmd = sol_i2c_buffer[1];
						cmdData[0] = sol_i2c_buffer[2];
						cmdData[1] = sol_i2c_buffer[3];
						cmdData[2] = sol_i2c_buffer[4];
						cmdData[3] = sol_i2c_buffer[5];
						cmdData[4] = sol_i2c_buffer[6];
						switch(cmd){
							case CMD_READ_HUMI_TEMP:
								getTempDataFromStm(&Humidity, &Temperature);
								break;
							case CMD_READ_EXPOSURE:
								getSensorExposure(&exp_h, &exp_l);
								break;
							case CMD_WRITE_EXPOSURE:
								setSensorExposure(cmdData[0], cmdData[1]);
								break;
							case CMD_READ_LED:
								getLedBrightness(cmdData[0], cmdData[1], &bright);
								break;
							case CMD_WRITE_LED:
								setLedBrightness(cmdData[0], cmdData[1], cmdData[2]);
								break;
							case CMD_INIT_LED:
								LEDInit(cmdData[0]);
								break;
							case CMD_TEC1_ON:
								setCommandStm(CMD_TEC1_ON);
								break;
							case CMD_TEC1_OFF:
								setCommandStm(CMD_TEC1_OFF);
								break;
							case CMD_READ_A2D1:
								ReadA2D1(cmdData[0], cmdData[1], cmdData[2]);
								break;
							case CMD_READ_A2D2:
								ReadA2D2(cmdData[0], cmdData[1], cmdData[2]);
								break;
							case CMD_WRITE_A2D1:
								WriteA2D1(cmdData[0], cmdData[1], cmdData[2], cmdData[3]);
								break;
							case CMD_WRITE_A2D2:
								WriteA2D2(cmdData[0], cmdData[1], cmdData[2], cmdData[3], cmdData[4]);
								break;
						}
						sol_i2c_buf_index = 0;
						cmdData[0] = 0; cmdData[1] = 0; cmdData[2] = 0; cmdData[3] = 0; cmdData[4] = 0;
					}
					else{
						sol_i2c_buf_index++;
					}
					break;
				}
			}
        }
    }
#ifndef UVC_APPLICATION
    /*This code is application only when chosen to enumerate as Vendor Class; Usually used for RAW Video streaming*/
	/*To test VENDOR CLASS enumeration of OV5640 Example follow test trocedure: Load the code-> Open Control Center
	 * and set maximum 'Packets per Xfer' and 'Xfers to Queue' -> Send Vendor command to Set Resolution 1080p30 (Vendor Req Code = 0x78)
	 * -> Send Vendor Command for enabling streaming (Vendor Req Code = 0x76) -> Open CPP Streamer application->
	 * choose BULK IN Endpoint and Start transfers-> Check the debug prints (enable ifdef code for PRINT_FRAME_INFO) for frame size received and FPS
	 */
    if ((bType == CY_U3P_USB_VENDOR_RQT) && (bTarget == CY_U3P_USB_TARGET_DEVICE))
    {
        /* isHandled needs to be set to True, so that the driver does not stall EP0. */
        isHandled = CyTrue;
        /*For Vendor Class applications, add sensor commands*/
        switch (bRequest)
        {
        case 0x76:
        		CyU3PDebugPrint(4,"enable Streaming\n\r");
        		CyU3PUsbAckSetup ();

        		/*Uncomment below code to test for OV5640*/
        		/*CyCx3UvcApplnStart();*/
            break;
        case 0x77:
        		CyU3PDebugPrint(4,"disable Streaming\n\r");
        		CyU3PUsbAckSetup ();
        		/*Uncomment below code to test for OV5640*/
        		/*CyCx3UvcApplnStop();*/
       		break;
        case 0x78:
        		CyU3PDebugPrint(4,"Set Sensor Resolution 1080p30\n\r");
        		CyU3PUsbAckSetup ();
        		/*Uncomment below code to test for OV5640*/
        		/*
                status = CyU3PMipicsiSetIntfParams (&cfgUvc1080p30NoMclk, CyFalse);
                if (status != CY_U3P_SUCCESS)
                {
                    CyU3PDebugPrint (4, "\n\rUSBStpCB:SetIntfParams SS1 Err = 0x%x", status);
                }

                CyCx3_ImageSensor_Set_1080p ();
				*/
        	break;
        }

    }
#endif 

    return isHandled;
}


/* This function initialines the USB Module, creates event group,
   sets the enumeration descriptors, configures the Endpoints and
   configures the DMA module for the UVC Application */
void
CyCx3UvcAppInit (
        void)
{
    CyU3PEpConfig_t endPointConfig;
    CyU3PDmaMultiChannelConfig_t dmaCfg;
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;
    
#ifdef FX3_STREAMING
    CyU3PGpioSimpleConfig_t gpioConfig;
#endif

#ifdef CX3_DEBUG_ENABLED
#ifndef FX3_STREAMING
    CyU3PMipicsiCfg_t readCfg;
    CyU3PMipicsiErrorCounts_t errCnts;
#endif
#endif

    /* Initialize the I2C interface for Mipi Block Usage and Camera. */
    status = CyU3PMipicsiInitializeI2c (CY_U3P_MIPICSI_I2C_400KHZ);
    if(status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:I2CInit Err = 0x%x.",status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* Initialize GPIO module. */
    //status = CyU3PMipicsiInitializeGPIO ();
    SolGpioInit();
    if( status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:GPIOInit Err = 0x%x",status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* Initialize the PIB block */
    status = CyU3PMipicsiInitializePIB ();
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:PIBInit Err = 0x%x",status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* Start the USB functionality */
    status = CyU3PUsbStart();
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:UsbStart Err = 0x%x",status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* The fast enumeration is the easiest way to setup a USB connection,
     * where all enumeration phase is handled by the library. Only the
     * class / vendor requests need to be handled by the application. */
    CyU3PUsbRegisterSetupCallback(CyCx3UvcAppUSBSetupCB, CyTrue);

    /* Setup the callback to handle the USB events */
    CyU3PUsbRegisterEventCallback(CyCx3UvcAppUSBEventCB);

    /* Register a callback to handle LPM requests from the USB 3.0 host. */
    CyU3PUsbRegisterLPMRequestCallback (CyCx3UvcAppLPMRqtCB);

    /* Set the USB Enumeration descriptors */

    /* Super speed device descriptor. */
    status = CyU3PUsbSetDesc(CY_U3P_USB_SET_SS_DEVICE_DESCR, 0, (uint8_t *)CyCx3USB30DeviceDscr);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:Set_SS_Device_Dscr Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* High speed device descriptor. */
    status = CyU3PUsbSetDesc(CY_U3P_USB_SET_HS_DEVICE_DESCR, 0, (uint8_t *)CyCx3USB20DeviceDscr);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:Set_HS_Device_Dscr Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* BOS descriptor */
    status = CyU3PUsbSetDesc(CY_U3P_USB_SET_SS_BOS_DESCR, 0, (uint8_t *)CyCx3USBBOSDscr);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:Set_BOS_Dscr Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* Device qualifier descriptor */
    status = CyU3PUsbSetDesc(CY_U3P_USB_SET_DEVQUAL_DESCR, 0, (uint8_t *)CyCx3USBDeviceQualDscr);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:Set_DEVQUAL_Dscr Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* Super speed configuration descriptor */
    status = CyU3PUsbSetDesc(CY_U3P_USB_SET_SS_CONFIG_DESCR, 0, (uint8_t *)CyCx3USBSSConfigDscr);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:Set_SS_CFG_Dscr Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* High speed configuration descriptor */
    status = CyU3PUsbSetDesc(CY_U3P_USB_SET_HS_CONFIG_DESCR, 0, (uint8_t *)CyCx3USBHSConfigDscr);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:Set_HS_CFG_Dscr Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* Full speed configuration descriptor */
    status = CyU3PUsbSetDesc(CY_U3P_USB_SET_FS_CONFIG_DESCR, 0, (uint8_t *)CyCx3USBFSConfigDscr);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:Set_FS_CFG_Dscr Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* String descriptor 0 */
    status = CyU3PUsbSetDesc(CY_U3P_USB_SET_STRING_DESCR, 0, (uint8_t *)CyCx3USBStringLangIDDscr);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:Set_STRNG_Dscr0 Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* String descriptor 1 */
    status = CyU3PUsbSetDesc(CY_U3P_USB_SET_STRING_DESCR, 1, (uint8_t *)CyCx3USBManufactureDscr);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:Set_STRNG_Dscr1 Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* String descriptor 2 */
    status = CyU3PUsbSetDesc(CY_U3P_USB_SET_STRING_DESCR, 2, (uint8_t *)CyCx3USBProductDscr);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:Set_STRNG_Dscr2 Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }
    /* String descriptor 3 */
    status = CyU3PUsbSetDesc(CY_U3P_USB_SET_STRING_DESCR, 3, (uint8_t *)CyCx3USBConfigSSDscr);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:Set_STRNG_Dscr3 Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* String descriptor 4 */
    status = CyU3PUsbSetDesc(CY_U3P_USB_SET_STRING_DESCR, 4, (uint8_t *)CyCx3USBConfigHSDscr);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:Set_STRNG_Dscr4 Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* String descriptor 5 */
    status = CyU3PUsbSetDesc(CY_U3P_USB_SET_STRING_DESCR, 5, (uint8_t *)CyCx3USBConfigFSDscr);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:Set_STRNG_Dscr5 Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

#ifndef FX3_STREAMING
    /* We enable device operation off VBat and use the VBatt signal for USB connection detection. This is the standard
     * setting for all CX3 designs, as the VBus and VBatt signals are connected to a single pad.
     */
    CyU3PUsbVBattEnable (CyTrue);
    CyU3PUsbControlVBusDetect (CyFalse, CyTrue);
#endif

    /* Connect the USB pins and enable super speed operation */
    status = CyU3PConnectState(CyTrue, CyTrue);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:ConnectState Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

    /* Since the status interrupt endpoint is not used in this application,
     * just enable the EP in the beginning. */
    /* Control status interrupt endpoint configuration */
    endPointConfig.enable   = 1;
    endPointConfig.epType   = CY_U3P_USB_EP_INTR;
    endPointConfig.pcktSize = CX3_EP_INTR_PACKET_SIZE;
    endPointConfig.isoPkts  = 1;
    endPointConfig.burstLen = CX3_EP_INTR_BURST_LEN;

    status = CyU3PSetEpConfig(CX3_EP_CONTROL_STATUS, &endPointConfig);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:CyU3PSetEpConfig CtrlEp Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

    CyU3PUsbFlushEp(CX3_EP_CONTROL_STATUS);

    /* Setup the Bulk endpoint used for Video Streaming */
    endPointConfig.enable  = CyTrue;
    endPointConfig.epType  = CY_U3P_USB_EP_BULK;
    endPointConfig.isoPkts = 0;
    endPointConfig.streams = 0;

    /*RENO: Macros added for Packet Size */
    switch(CyU3PUsbGetSpeed())
    {
        case CY_U3P_FULL_SPEED:
            endPointConfig.pcktSize = CX3_EP_BULK_FULL_SPEED_PKT_SIZE;
            endPointConfig.burstLen = CX3_EP_BULK_FULL_SPEED_BURST_LEN;
            break;
        
        case CY_U3P_HIGH_SPEED:
            endPointConfig.pcktSize = CX3_EP_BULK_HIGH_SPEED_PKT_SIZE;
            endPointConfig.burstLen = CX3_EP_BULK_HIGH_SPEED_BURST_LEN;
            break;

        case CY_U3P_SUPER_SPEED:
        default:
            endPointConfig.pcktSize = CX3_EP_BULK_VIDEO_PKT_SIZE;
            endPointConfig.burstLen = CX3_EP_BULK_SUPER_SPEED_BURST_LEN;
    }

    status = CyU3PSetEpConfig(CX3_EP_BULK_VIDEO, &endPointConfig);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:CyU3PSetEpConfig BulkEp Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

    CyU3PUsbEPSetBurstMode (CX3_EP_BULK_VIDEO, CyTrue);

    /* Flush the endpoint memory */
    CyU3PUsbFlushEp(CX3_EP_BULK_VIDEO);


    /* Create a DMA Manual OUT channel for streaming data */
    /* Video streaming Channel is not active till a stream request is received */
    dmaCfg.size                 = CX3_UVC_STREAM_BUF_SIZE;
    dmaCfg.count                = CX3_UVC_STREAM_BUF_COUNT;
    dmaCfg.validSckCount        = CX3_UVC_SOCKET_COUNT;

    dmaCfg.prodSckId[0]         = CX3_PRODUCER_PPORT_SOCKET_0;
    dmaCfg.prodSckId[1]         = CX3_PRODUCER_PPORT_SOCKET_1;

    dmaCfg.consSckId[0]         = CX3_EP_VIDEO_CONS_SOCKET;
    dmaCfg.dmaMode              = CY_U3P_DMA_MODE_BYTE;
    dmaCfg.notification         = CY_U3P_DMA_CB_PROD_EVENT | CY_U3P_DMA_CB_CONS_EVENT;
    dmaCfg.cb                   = CyCx3UvcAppDmaCallback;
    dmaCfg.prodHeader           = CX3_UVC_PROD_HEADER;
    dmaCfg.prodFooter           = CX3_UVC_PROD_FOOTER;
    dmaCfg.consHeader           = 0;
    dmaCfg.prodAvailCount       = 0;

    status = CyU3PDmaMultiChannelCreate (&glChHandleUVCStream,
            CY_U3P_DMA_TYPE_MANUAL_MANY_TO_ONE , &dmaCfg);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:DmaMultiChannelCreate Err = 0x%x", status);
    }

    CyU3PThreadSleep(100);

    /* Reset the channel: Set to DSCR chain starting point in PORD/CONS SCKT; set
       DSCR_SIZE field in DSCR memory */
    status = CyU3PDmaMultiChannelReset(&glChHandleUVCStream);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4,"\n\rAppInit:MultiChannelReset Err = 0x%x", status);
    }

    /* Configure the Fixed Function GPIF on the CX3 to use a 16 bit bus, and
     * a DMA Buffer of size CX3_UVC_DATA_BUF_SIZE
     */
#ifndef FX3_STREAMING
    status = CyU3PMipicsiGpifLoad(GPIF_BUS_WIDTH, CX3_UVC_DATA_BUF_SIZE);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:MipicsiGpifLoad Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }
#else
    status = CyU3PFX3GpifLoad(GPIF_BUS_WIDTH, CX3_UVC_DATA_BUF_SIZE);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:MipicsiGpifLoad Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

#endif
    CyU3PThreadSleep(50);
    CyU3PGpifRegisterCallback(CyCx3UvcAppGpifCB);
    CyU3PThreadSleep(50);

    /* Start the state machine. */
    status = CyU3PGpifSMStart (CX3_START_SCK0, ALPHA_CX3_START_SCK0);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:GpifSMStart Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }

#ifdef CX3_DEBUG_ENABLED
    CyU3PDebugPrint (4, "\n\rAppInit:GpifSMStart passed");
#endif

    /* Pause the GPIF state machine */
    CyU3PThreadSleep(50);
    CyU3PGpifDisable(CyFalse);
    
#ifndef FX3_STREAMING
    /* Initialize the MIPI block */
    status =  CyU3PMipicsiInit();
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:MipicsiInit Err = 0x%x", status);
        CyCx3UvcAppErrorHandler(status);
    }
#endif
    
#ifdef CX3_DEBUG_ENABLED
#ifndef FX3_STREAMING
    status = CyU3PMipicsiQueryIntfParams (&readCfg);
    if (status != CY_U3P_SUCCESS)
    {
        CyU3PDebugPrint (4, "\n\rAppInit:MipicsiQueryIntfParams Err = 0x%x",status);
        CyCx3UvcAppErrorHandler(status);
    }

    status = CyU3PMipicsiGetErrors (CyFalse, &errCnts);
#endif
#endif

    /* Setup Image Sensor */
    
#ifndef FX3_STREAMING
#if SOL_dELISA_DEVIE
    CyU3PMipicsiSetSensorControl (CY_U3P_CSI_IO_XRES, CyTrue);
    CyU3PMipicsiSetSensorControl (CY_U3P_CSI_IO_XSHUTDOWN, CyTrue);
#else
    CyU3PMipicsiSetSensorControl (CY_U3P_CSI_IO_XRES, CyFalse);
    CyU3PMipicsiSetSensorControl (CY_U3P_CSI_IO_XSHUTDOWN, CyFalse);
#endif

#else
    /* Configure and Set Image Sensor Reset GPIO*/
    status = CyU3PDeviceGpioOverride (22, CyTrue);
    if (status != 0)
    {

        CyU3PDebugPrint (4, "CyU3PDeviceGpioOverride failed, error code = %d\n",
        		status);

    }

    /* Configure GPIO 22 as output; Used as Reset for Sensor */
    gpioConfig.outValue = CyTrue;
    gpioConfig.inputEn = CyFalse;
    gpioConfig.driveLowEn = CyTrue;
    gpioConfig.driveHighEn = CyTrue;
    gpioConfig.intrMode = CY_U3P_GPIO_NO_INTR;
    status = CyU3PGpioSetSimpleConfig(22, &gpioConfig);
    if (status != CY_U3P_SUCCESS)
    {

        CyU3PDebugPrint (4, "CyU3PGpioSetSimpleConfig failed, error code = %d\n",
        		status);

    }


#endif
    CyCx3_ImageSensor_Init();
    CyCx3_ImageSensor_Sleep();

#ifdef RESET_TIMER_ENABLE
    CyU3PTimerCreate (&UvcTimer, CyCx3UvcAppProgressTimer, 0x00, TIMER_PERIOD, 0, CYU3P_NO_ACTIVATE);
#endif
}

/* This function initializes the debug module for the UVC application */
void
CyCx3UvcAppDebugInit (
        void)
{
    CyU3PUartConfig_t uartConfig;
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;

    /* Errors in starting up the UART and enabling it for debug are not fatal errors.
     * Also, we cannot use DebugPrint until the debug module has been successfully initialized.
     */

    /* Initialize the UART for printing debug messages */
    status = CyU3PUartInit();
    if (status != CY_U3P_SUCCESS)
    {
        return;
    }

    /* Set UART Configuration */
    uartConfig.baudRate = CY_U3P_UART_BAUDRATE_115200;
    uartConfig.stopBit  = CY_U3P_UART_ONE_STOP_BIT;
    uartConfig.parity   = CY_U3P_UART_NO_PARITY;
    uartConfig.txEnable = CyTrue;
    uartConfig.rxEnable = CyFalse;
    uartConfig.flowCtrl = CyFalse;
    uartConfig.isDma    = CyTrue;

    /* Set the UART configuration */
    status = CyU3PUartSetConfig (&uartConfig, NULL);
    if (status != CY_U3P_SUCCESS)
    {
        return;
    }

    /* Set the UART transfer */
    status = CyU3PUartTxSetBlockXfer (0xFFFFFFFF);
    if (status != CY_U3P_SUCCESS)
    {
        return;
    }

    /* Initialize the debug application */
    status = CyU3PDebugInit (CY_U3P_LPP_SOCKET_UART_CONS, 8);
    if (status != CY_U3P_SUCCESS)
    {
        return;
    }

    CyU3PDebugPreamble (CyFalse);
}

/* Entry function for the UVC application thread. */
void
CyCx3UvcAppThread_Entry (
        uint32_t input)
{
    uint16_t wakeReason;
    uint32_t eventFlag;
    CyU3PReturnStatus_t status;
#ifdef PRINT_FRAME_INFO
    uint32_t fps;
    CyU3PMipicsiErrorCounts_t errCnts;
#endif

    /* Initialize the Debug Module */
    CyCx3UvcAppDebugInit();

    /* Initialize the UVC Application */
    CyCx3UvcAppInit();
    setLedBrightness(0x9C, 0x03, 0xa);
    //CyU3PSysWatchDogConfigure(CyTrue, 3000);
    for (;;)
    {
        eventFlag = 0;
        
#ifdef PRINT_FRAME_INFO
		if (Printflag == 1)
		{
			/*For video streaming application of higher FPS refrain from using this debug print or try to reduce the print information*/
			Printflag = 0;

			if (fpsflag == 1)
			{
				CyU3PDebugPrint(4,"\n\rProd = %d Cons = %d  Prtl_Sz = %d Frm_Cnt = %d Frm_Sz = %d B", TxCountflag, RxCountflag, PartialBufSize, FrameCount, ((TxCountflag*CX3_UVC_DATA_BUF_SIZE)+PartialBufSize));
				fps = 30000/(time1 -time0); //FPS calculate using time difference for 30 frames
				CyU3PDebugPrint(4,"\n\rTimeDiff = %d ms FPS = %d", (time1 -time0), fps);
				fpsflag = 0;


			}
			/* Uncomment the code below to check for MIPI errors per frame*/
			/*
#ifndef FX3_STREAMING
			CyU3PMipicsiGetErrors( CyTrue, &errCnts);

			CyU3PDebugPrint(4,"\n\r%d %d %d %d %d %d %d %d %d",errCnts.crcErrCnt,errCnts.ctlErrCnt, errCnts.eidErrCnt, errCnts.frmErrCnt, errCnts.mdlErrCnt, errCnts.recSyncErrCnt, errCnts.recrErrCnt, errCnts.unrSyncErrCnt, errCnts.unrcErrCnt );
#endif
			*/
		}
#endif

        status = CyU3PEventGet (&glCx3Event,
                CX3_USB_SUSP_EVENT_FLAG |
                CX3_DMA_RESET_EVENT |
                CY_FX_GPIOAPP_GPIO_HIGH_EVENT |
                CY_FX_GPIOAPP_GPIO_LOW_EVENT |
                POWER_OFF,
                CYU3P_EVENT_OR_CLEAR, &eventFlag, CYU3P_NO_WAIT);
        if (status == CY_U3P_SUCCESS)
        {
            if (eventFlag & POWER_OFF) {
				PowerOff();
				//setLedBrightness(0);
            }
			if (eventFlag & CY_FX_GPIOAPP_GPIO_HIGH_EVENT) {
			    CyU3PTimerStart (&powerTimer);
			    CyU3PDebugPrint (4, "\n\rGPIO 17 is set to high");
			}
			else if(eventFlag & CY_FX_GPIOAPP_GPIO_LOW_EVENT) {
			    CyU3PTimerStop (&powerTimer);
			    CyU3PTimerModify (&powerTimer, POWER_TIME, 0);
			    CyU3PDebugPrint (4, "\n\rGPIO 17 is set to low");
			}
            if (eventFlag & CX3_DMA_RESET_EVENT)
            {
            	if (dma_reset_flag == 0)
            	{
					CyU3PDebugPrint(4,"\n\rCB failure");
				}
				else if (dma_reset_flag == 1)
				{
					CyU3PDebugPrint(4,"\n\rVideo timer");
				}
					
#ifdef PRINT_FRAME_INFO
				TxCount = 0;
				RxCount = 0;
#endif
				dma_reset_flag = 0;
                /* Frame timed out. Abort and start streaming again. */
                if (glIsApplnActive)
                {
                    CyCx3UvcAppStop();
                }
                
                CyCx3UvcAppStart();

#ifdef RESET_TIMER_ENABLE
                CyU3PTimerStop (&UvcTimer);
                CyU3PTimerModify (&UvcTimer, TIMER_PERIOD, 0);
#endif
            }
            
            /* Handle Suspend Event*/
            if (eventFlag & CX3_USB_SUSP_EVENT_FLAG)
            {
                /* Place CX3 in Low Power Suspend mode, with USB bus activity as the wakeup source. */
                CyU3PMipicsiSleep();
                CyCx3_ImageSensor_Sleep();
            }
        }
        else
        {
            continue;
        }

        if(isWatchDogFlag == CyTrue){
        	CyU3PSysWatchDogClear();
        	CyU3PSysWatchDogConfigure(CyTrue,3000);
        }
    }
}




/* Application define function which creates the threads. */
void
CyFxApplicationDefine (
        void)
{
    void *ptr = NULL;
    uint32_t apiRetStatus = CY_U3P_SUCCESS;

    /* Allocate the memory for the thread and create the thread */
    ptr = CyU3PMemAlloc (UVC_APP_THREAD_STACK);
    if (ptr == NULL)
        goto StartupError;

    apiRetStatus = CyU3PThreadCreate (&uvcAppThread,    /* UVC Thread structure */
            "30:UVC_app_thread",                        /* Thread Id and name */
            CyCx3UvcAppThread_Entry,                    /* UVC Application Thread Entry function */
            0,                                          /* No input parameter to thread */
            ptr,                                        /* Pointer to the allocated thread stack */
            UVC_APP_THREAD_STACK,                       /* UVC Application Thread stack size */
            UVC_APP_THREAD_PRIORITY,                    /* UVC Application Thread priority */
            UVC_APP_THREAD_PRIORITY,                    /* Pre-emption threshold */
            CYU3P_NO_TIME_SLICE,                        /* No time slice for the application thread */
            CYU3P_AUTO_START                            /* Start the Thread immediately */
            );

    /* Check the return code */
    if (apiRetStatus != CY_U3P_SUCCESS)
        goto StartupError;

    /* Create GPIO application event group */    
    if (CyU3PEventCreate(&glCx3Event) != CY_U3P_SUCCESS)
        goto StartupError;
#ifdef STILL_CAPTURE_ENABLE
	/* Create GPIO application event group for still image related events */
	if (CyU3PEventCreate(&glStillImageEvent) != CY_U3P_SUCCESS)
		goto StartupError;
#endif



    return;

StartupError:
    {
        /* Failed to create threads and objects required for the application. This is a fatal error and we cannot
         * continue.
         */

        /* Add custom recovery or debug actions here */

        while(1);
    }
}



/*
 * Main function
 */
int
main (
        void)
{
    CyU3PIoMatrixConfig_t io_cfg;
    CyU3PReturnStatus_t status = CY_U3P_SUCCESS;

    /* Initialize the device */
    CyU3PSysClockConfig_t clockConfig;
    clockConfig.setSysClk400  = CyFalse;
    clockConfig.cpuClkDiv     = 2;
    clockConfig.dmaClkDiv     = 2;
    clockConfig.mmioClkDiv    = 2;
    clockConfig.useStandbyClk = CyFalse;
    clockConfig.clkSrc         = CY_U3P_SYS_CLK;
    status = CyU3PDeviceInit (&clockConfig);
    if (status != CY_U3P_SUCCESS)
    {
        goto handle_fatal_error;
    }

    /* Initialize the caches. Enable instruction cache and keep data cache disabled.
     * The data cache is useful only when there is a large amount of CPU based memory
     * accesses. When used in simple cases, it can decrease performance due to large
     * number of cache flushes and cleans and also it adds to the complexity of the
     * code. */
    status = CyU3PDeviceCacheControl (CyTrue, CyFalse, CyFalse);
    if (status != CY_U3P_SUCCESS)
    {
        goto handle_fatal_error;
    }

    /* Configure the IO matrix for the device.*/
    io_cfg.isDQ32Bit = CyFalse;
    io_cfg.useUart   = CyTrue;
    io_cfg.useI2C    = CyTrue;
    io_cfg.useI2S    = CyFalse;
    io_cfg.useSpi    = CyFalse;
#ifndef FX3_STREAMING
    io_cfg.lppMode   = CY_U3P_IO_MATRIX_LPP_DEFAULT;
#else
    io_cfg.lppMode   = CY_U3P_IO_MATRIX_LPP_UART_ONLY;
#endif

    /* No GPIOs are enabled. */
    io_cfg.gpioSimpleEn[0]  = 0;
    io_cfg.gpioSimpleEn[1]  = 0;
    io_cfg.gpioComplexEn[0] = 0;
    io_cfg.gpioComplexEn[1] = 0;
    status = CyU3PDeviceConfigureIOMatrix (&io_cfg);
    if (status != CY_U3P_SUCCESS)
    {
        goto handle_fatal_error;
    }

    /* This is a non returnable call for initializing the RTOS kernel */
    CyU3PKernelEntry ();

    /* Dummy return to make the compiler happy */
    return 0;

handle_fatal_error:
    /* Cannot recover from this error. */
    while (1);
}

/* [ ] */

