#ifndef __RC522_H
#define __RC522_H


void RC522_WriteReg(uint8_t addr, uint8_t val);
uint8_t RC522_ReadReg(uint8_t addr);
void RC522_SetBitMask(uint8_t reg, uint8_t mask);
void RC522_ClearBitMask(uint8_t reg, uint8_t mask);
void RC522_AntennaOn(void);
void RC522_Reset(void);
void RC522_Init(void);
uint8_t RC522_ToCard(uint8_t command, uint8_t* sendDate, uint8_t sendLen, uint8_t* backData, uint32_t* backLen);
uint8_t RC522_Request(uint8_t reqMode, uint8_t* TagType);
uint8_t RC522_Anticoll(uint8_t* serNum);
void RC522_CalculateCRC(uint8_t *pIndata, uint8_t len, uint8_t *pOutData);
uint8_t RC522_SelectTag(uint8_t *serNum);
uint8_t shibieka(void);

#endif
