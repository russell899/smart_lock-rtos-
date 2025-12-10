#include "stm32f10x.h"                  // Device header
#include "RC522_Ins.h"
#include "spi.h"
#include "Delay.h"
#include "OLED.h"

uint8_t Card_Num[5] = {0x51,0xF9,0xD8,0xA3,0xD3};
//uint8_t Card_Num[5] = {0xD3,0xA3,0xD8,0xF9,0x51};
#define MAX_LEN 16

//low-level spi write
void RC522_WriteReg(uint8_t addr, uint8_t val)
{
		MY_SPI_START();
	  //最后一位是0，表示写操作，与0111 1111的原因是防止地址溢出，地址最大为0x7F
		MYSPI_Data_Swap((addr << 1) & 0x7E);
	  //由于rc522的机制，在传送完地址过后，马上传送值
	  MYSPI_Data_Swap(val);
	  MY_SPI_END();
}

//low-Level SPI read
uint8_t RC522_ReadReg(uint8_t addr)
{
		MY_SPI_START();
	  MYSPI_Data_Swap((addr << 1) | 0x80); // 1 | 1 = 1
	  uint8_t val = MYSPI_Data_Swap(0x00); //trigger spi clock
	  MY_SPI_END();
		return val;
}

// Set register bit mask
void RC522_SetBitMask(uint8_t reg, uint8_t mask)
{
    uint8_t tmp = RC522_ReadReg(reg);
    RC522_WriteReg(reg, tmp | mask);
}


//Clear register bit mask
void RC522_ClearBitMask(uint8_t reg, uint8_t mask)
{
		uint8_t tmp = RC522_ReadReg(reg);
		RC522_WriteReg(reg,tmp & (~mask));
}

//Turn on antenna, it can start detecting RFID tags 
void RC522_AntennaOn(void)
{
		uint8_t temp = RC522_ReadReg(TxControlReg);
	  //检查bit0和bit1是否为1，如果这两个位都为0，就代表天线关了
		if(!(temp & 0x03))
		 RC522_SetBitMask(TxControlReg, 0x03);
}

//software rest
void RC522_Reset(void)
{
	 RC522_WriteReg(CommandReg,PCD_RESETPHASE);
	 Delay_ms(50);
}

//Initialization sequene
void RC522_Init(void)
{
		MY_SPI_END();
	  RC522_Reset();
	
	  RC522_WriteReg(TModeReg,0x8D);
	  RC522_WriteReg(TPrescalerReg,0x3E);
	  RC522_WriteReg(TReloadRegL,30);
	  RC522_WriteReg(TReloadRegH,0);

	  RC522_WriteReg(TxASKReg,0x40);
	  RC522_WriteReg(ModeReg,0x3D);
	
	 RC522_AntennaOn();
}

// Send command to card，执行与RFID卡的通信命令
//参数： rc522内部接收命令，发送给卡片的数据缓冲区指针，发送数据长度，接收卡片返回缓冲区指针，接收数据长度
uint8_t RC522_ToCard(uint8_t command, uint8_t* sendData, uint8_t sendLen, uint8_t* backData, uint32_t* backLen)
{
    uint8_t status = MI_ERR;
    uint8_t irqEn = 0x00; //中断使能寄存器
    uint8_t waitIRq = 0x00; //中断标志位
    uint8_t lastBits;
    uint8_t n;
    uint32_t i;

    if(command == PCD_AUTHENT) //验证密钥
    {
        irqEn = 0x12;
        waitIRq = 0x10;
    }
    else if(command == PCD_TRANSCEIVE) //发送数据
    {
        irqEn = 0x77;
        waitIRq = 0x30;
    }

    RC522_WriteReg(CommIEnReg, irqEn | 0x80); //写中断使能寄存器
    RC522_ClearBitMask(CommIrqReg, 0x80);			//清除中断请求寄存器标志位
    RC522_SetBitMask(FIFOLevelReg, 0x80);  // 清空FIFO缓冲区
    RC522_WriteReg(CommandReg, PCD_IDLE); // 重置模块状态

    for(i = 0; i < sendLen; i++)
    {
        RC522_WriteReg(FIFODataReg, sendData[i]);
    }

    RC522_WriteReg(CommandReg, command);

		//告诉RC522我已经把数据写入fifo，可以通过天线发送了
    if(command == PCD_TRANSCEIVE)
        RC522_SetBitMask(BitFramingReg, 0x80);

    i = 2000;
		
		//等待命令完成或超时
    do
    {
        n = RC522_ReadReg(CommIrqReg);
        i--;
    } while((i != 0) && !(n & 0x01) && !(n & waitIRq));

    RC522_ClearBitMask(BitFramingReg, 0x80);

		//检查错误寄存器
    if(i != 0)
    {
        if(!(RC522_ReadReg(ErrorReg) & 0x1B))
        {
            status = MI_OK;

            if((n & irqEn & 0x01) != 0)
                status = MI_NOTAGERR;

						
						//如果需要接收数据，就读取FIFO内容
            if(command == PCD_TRANSCEIVE)
            {
                n = RC522_ReadReg(FIFOLevelReg);
                lastBits = RC522_ReadReg(ControlReg) & 0x07;
							  //如果lastBits为8位，就会被设为0，如果不足就会！=0
                *backLen = (lastBits) ? (n - 1) * 8 + lastBits : n * 8;

                for(i = 0; i < n; i++)
                    backData[i] = RC522_ReadReg(FIFODataReg);
            }
        }
        else
            status = MI_ERR;
    }

    return status;
}


//检测卡片是否存在
uint8_t RC522_Request(uint8_t reqMode, uint8_t* TagType)
{
    uint8_t status;
    uint32_t backBits;

    RC522_WriteReg(BitFramingReg, 0x07); // 7 bits last byte

    TagType[0] = reqMode;

    status = RC522_ToCard(PCD_TRANSCEIVE, TagType, 1, TagType, &backBits);

		//0x10表示16bit，要想通讯成功，必须返回2字节，0x10代表10进制的16
    if((status != MI_OK) || (backBits < 0x10))
        status = MI_ERR;

    return status;
}

	

// get UID,读卡号
uint8_t RC522_Anticoll(uint8_t* serNum)
{
    uint8_t status;
    uint8_t i, serNumCheck = 0;
    uint32_t unLen;
    uint8_t buffer[2] = {PICC_ANTICOLL, 0x20}; //0x93,设定卡为第一级，0x20，4字节，命令卡片返回返回完整uid，5字节

    RC522_WriteReg(BitFramingReg, 0x00); // 清除位对齐设置，发送和接收都从上一次完整的字节开始处理
    status = RC522_ToCard(PCD_TRANSCEIVE, buffer, 2, serNum, &unLen);

    if (status == MI_OK && unLen == 40) {
        for (i = 0; i < 4; i++) {
            serNumCheck ^= serNum[i];
        }
        if (serNumCheck != serNum[4]) {
            status = MI_ERR; // 校验错误
        }
    } else {
        status = MI_ERR;
    }

    return status;
}

/*
 * 函数名：CalulateCRC
 * 描述  ：用RC522计算CRC16
 * 输入  ：pIndata，计算CRC16的数组
 *         ucLen，计算CRC16的数组字节长度
 *         pOutData，存放计算结果存放的首地址
 * 返回  : 无
 * 调用  ：内部调用
 */
void RC522_CalculateCRC(uint8_t *pIndata, uint8_t len, uint8_t *pOutData)
{
    uint8_t i, n;

    RC522_ClearBitMask(DivIrqReg, 0x04);              // 清除 CRC 计算完成标志
    RC522_SetBitMask(FIFOLevelReg, 0x80);             // 清除 FIFO 指针
    for (i = 0; i < len; i++)
    {
        RC522_WriteReg(FIFODataReg, *(pIndata + i));  // 写入数据到 FIFO
    }
    RC522_WriteReg(CommandReg, PCD_CALCCRC);          // 启动 CRC 计算

    // 等待 CRC 计算完成
    i = 0xFF;
    do {
        n = RC522_ReadReg(DivIrqReg);
        i--;
    } while ((i != 0) && !(n & 0x04));                // 等待 CRC 计算完成位置位

    // 读取 CRC 结果
    pOutData[0] = RC522_ReadReg(CRCResultRegL);
    pOutData[1] = RC522_ReadReg(CRCResultRegM);
}

//select card,激活特定的卡，使其进入通讯状态，完成后续认证比如认证，读写块，修改密码
uint8_t RC522_SelectTag(uint8_t *serNum) {
    uint8_t status;
    uint8_t i;
    uint32_t recvBits;
    uint8_t buffer[9]; //buffer[0] + buffer[1] + 5字节uid + 2字节crc
    uint8_t sak;

    buffer[0] = 0x93;           // 0x93，表示使用级联级别1选卡（适用于常见的4字节UID）
    buffer[1] = 0x70;            // NVB：表示接下来的 5 个字节（UID + 校验）

    // 复制 4 字节 UID
    for (i = 0; i < 5; i++) {
        buffer[i + 2] = serNum[i];
    }

    // 计算 CRC
    RC522_CalculateCRC(buffer, 7, &buffer[7]);  // 输入7个字节，输出CRC2字节到 buffer[7], buffer[8]

    // 向 RC522 发命令并获取响应
    status = RC522_ToCard(PCD_TRANSCEIVE, buffer, 9, buffer, &recvBits);

    if ((status == MI_OK) && (recvBits == 0x18)) { // 正确响应应为 24 bits，即 3 字节
        sak = buffer[0]; // SAK（Select Acknowledge），用于确认卡类型
        return sak;      // 返回卡的类型编码（例如 0x08 表示 Mifare S50）
    } else {
        return 0;        // 失败
    }
}


//返回1是说明识别成功，返回0是识别失败
uint8_t shibieka(void)
{
    uint8_t status;
    uint8_t str[5] = {0}; // UID缓存，初始化为0
    //uint8_t tryCount = 10; // 最多尝试10次
    //OLED_ShowString(1, 1, "Wait Card...");

    while(1)
    {
        status = RC522_Request(PICC_REQIDL, str);  // 寻卡
        if (status == MI_OK)
        {
            status = RC522_Anticoll(str);          // 防冲突，获取UID
            if (status == MI_OK)
            {
                status = RC522_SelectTag(str);     // 选定卡
                if (status != MI_OK)
                {
                    // 判断是否为指定卡
                    if (str[0] == Card_Num[0] &&
                        str[1] == Card_Num[1] &&
                        str[2] == Card_Num[2] &&
                        str[3] == Card_Num[3] &&
                        str[4] == Card_Num[4])
                    {
                        //OLED_ShowString(2, 1, "Card OK     ");
                        Delay_ms(500);
                        return 1; // 识别成功
                    }
                    else
                    {
                        //OLED_ShowString(2, 1, "Wrong Card  ");
                        Delay_ms(500);
                        return 0; // 识别失败，UID不匹配
                    }
                }
            }
        }

    }

}
