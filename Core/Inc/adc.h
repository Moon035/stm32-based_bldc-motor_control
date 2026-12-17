
#ifndef INC_ADC_H_
#define INC_ADC_H_
#include"stm32f767xx.h"

void Initialize_ADC(void);
uint16_t Throttle_ADC_Read(void);
float ADC_RawToVoltage(uint16_t raw);
uint32_t ADC_HasFault(void);
uint16_t ADC_BusVoltage_Read(void);
float ADC_RawToBusVoltage(uint16_t raw);

typedef struct
{
	uint16_t u;
	uint16_t v;
	uint16_t w;
}ADC_PhaseRaw;

uint8_t ADC_PhaseCurrents_Read(ADC_PhaseRaw *sample);

#endif /* INC_ADC_H_ */
