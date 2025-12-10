#ifndef __AS608_H
#define __AS608_H

uint8_t as608_detection_data(uint32_t timeout_ms, uint8_t expected_cmd, void *data);
uint8_t	PS_GetImage(void);
uint8_t	PS_GenChar(uint8_t BufferID);
uint8_t	PS_Match(void);
uint8_t	PS_RegModel(void);
uint8_t	PS_StoreChar(uint8_t BufferID,uint16_t PageID);
uint8_t	PS_DeletChar(uint16_t PageID,uint16_t N);
uint8_t	PS_Empty(void);
uint8_t AS608_Init(void);
uint8_t	PS_HighSpeedSearch(uint8_t BufferID,uint16_t StartPage,uint16_t PageNum,uint16_t *ID);
uint8_t	PS_Search(uint8_t BufferID,uint16_t StartPage,uint16_t PageNum,uint16_t *ID);
uint8_t	PS_ValidTempleteNum(uint16_t* NUM);
void AS608_add_fingerprint(void);
uint8_t CheckFingerPrint(void);
uint8_t as608_delete_fingerprint(void);
uint16_t as608_find_fingerprints_num(void);

#endif
