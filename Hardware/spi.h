#ifndef __SPI_H
#define __SPI_H

void MY_SPI_W_SS(uint8_t BitVal);
void MY_SPI_W_SCK(uint8_t BitVal);
void MY_SPI_W_MOSI(uint8_t BitVal);
uint8_t MY_SPI_R_MISO(void);
void MY_SPI_START(void);
void MY_SPI_END(void);
void MYSPI_Init(void);
uint8_t MYSPI_Data_Swap(uint8_t data);
void MY_SPI_W_RST(uint8_t BitVal);

#endif
