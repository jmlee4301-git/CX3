#pragma once

#define SOL_VERSION						L"cx3_v2.1.1"

#define PU_BRIGHTNESS					(0x0200)
#define PU_CONTRAST						(0x0300)
#define PU_GAIN							(0x0400)
#define PU_POWER_LINE_FREQUENCY			(0x0500)
#define PU_HUE							(0x0600)
#define PU_SATURATION					(0x0700)
#define PU_SHARPNESS					(0x0800)
#define PU_GAMMA						(0x0900)
#define PU_WHITE_BALANCE_TEMPERATURE	(0x0A00)
#define PU_WHITE_BALANCE_COMPONENT		(0x0C00)
#define PU_DIGITAL_MULTIPLIER			(0x0E00)

#ifdef  __DSHOW_INCLUDED__
#define SOL_RETURN				VideoProcAmpProperty::VideoProcAmp_Brightness
#define SOL_I2C_SADDR			VideoProcAmpProperty::VideoProcAmp_Contrast
#define SOL_I2C_BYTES			VideoProcAmpProperty::VideoProcAmp_Hue
#define SOL_I2C_RW				VideoProcAmpProperty::VideoProcAmp_Saturation
#define SOL_I2C_ID_CHECK		VideoProcAmpProperty::VideoProcAmp_Sharpness
#define SOL_I2C_TEMP			VideoProcAmpProperty::VideoProcAmp_PU_GAIN
#else
#define SOL_RETURN				PU_BRIGHTNESS
#define SOL_I2C_SADDR			PU_CONTRAST
#define SOL_I2C_BYTES			PU_SHARPNESS
#define SOL_I2C_RW				PU_SATURATION
#define SOL_I2C_ID_CHECK		PU_HUE

uint8_t sol_i2c_saddrs[] = {
	0x40,	// 843
	0x42,	// 846
	0x44,	// not expected
	0x46,	// 846
	0xC0,	// 843
};
#endif //  __DSHOW_INCLUDED__

typedef enum CMDList
{
	CMD_READ_HUMI_TEMP = 0x30,
	CMD_READ_EXPOSURE,
	CMD_WRITE_EXPOSURE,
	CMD_READ_LED,
	CMD_WRITE_LED,
	CMD_INIT_LED,
	CMD_FAN1_UP = 0x40,
	CMD_FAN1_DOWN,
	CMD_FAN2_UP,
	CMD_FAN2_DOWN,
	CMD_FAN3_UP,
	CMD_FAN3_DOWN,
	CMD_FAN4_UP,
	CMD_FAN4_DOWN,
	CMD_TEC1_ON = 0x50,
	CMD_TEC1_OFF,
	CMD_TEC2_ON,
	CMD_TEC2_OFF,
	CMD_TEC3_ON,
	CMD_TEC3_OFF,
	CMD_TEC4_ON,
	CMD_TEC4_OFF,
	CMD_READ_A2D1 = 0x60,
	CMD_READ_A2D2,
	CMD_WRITE_A2D1,
	CMD_WRITE_A2D2
}STM_CMD_TypeDef;

#define SOL_TRUE				(0)
#define SOL_FALSE				(1)
#define SOL_dELISA_DEVIE		1
