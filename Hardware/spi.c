#include "stm32f10x.h"                  // Device header

//write ss
void MY_SPI_W_SS(uint8_t BitVal)
{
	 GPIO_WriteBit(GPIOA,GPIO_Pin_4,(BitAction)BitVal);
}


//write sck
void MY_SPI_W_SCK(uint8_t BitVal)
{
		GPIO_WriteBit(GPIOA,GPIO_Pin_5,(BitAction)BitVal);
}

//write MOSI
void MY_SPI_W_MOSI(uint8_t BitVal)
{
		GPIO_WriteBit(GPIOA,GPIO_Pin_7,(BitAction)BitVal);
}

//read MISO
uint8_t MY_SPI_R_MISO(void)
{
	return GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6);
}

//start SPI
void MY_SPI_START(void)
{
	 MY_SPI_W_SS(0);
}

//END SPI
void MY_SPI_END(void)
{
	 MY_SPI_W_SS(1);
}

// 写 RST 引脚
void MY_SPI_W_RST(uint8_t BitVal)
{
    GPIO_WriteBit(GPIOA, GPIO_Pin_1, (BitAction)BitVal);
}

//initialization
void MYSPI_Init(void)
{
		//开启时钟
	  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
		
	  //初始化GPIO
	  GPIO_InitTypeDef GPIO_InitStruct;
	  GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
		GPIO_InitStruct.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_7;
	  GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
	  GPIO_Init(GPIOA,&GPIO_InitStruct);
		
	  GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
		GPIO_InitStruct.GPIO_Pin = GPIO_Pin_6;
	  GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
		GPIO_Init(GPIOA,&GPIO_InitStruct);
	
	  MY_SPI_W_SCK(0);
    MY_SPI_W_SS(1);
	
	  // 拉高 RST 引脚，确保 RC522 正常工作
  MY_SPI_W_RST(1);
}

 uint8_t MYSPI_Data_Swap(uint8_t data)
{
    uint8_t i = 0;
    uint8_t Data_Receive = 0x00;

    for(i = 0; i < 8; i++)
    {
        MY_SPI_W_MOSI((data & (0x80 >> i)));  // ?? 修复
        MY_SPI_W_SCK(1);
        if(MY_SPI_R_MISO() == 1)
        {
            Data_Receive |= (0x80 >> i);
        }
        MY_SPI_W_SCK(0);
    }

    return Data_Receive;
}
