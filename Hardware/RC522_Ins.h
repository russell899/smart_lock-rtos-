#ifndef __RC522_INS_H
#define __RC522_INS_H


// MFRC522 command set
#define PCD_IDLE              0x00    //取消当前命令
#define PCD_AUTHENT           0x0E    //验证密钥
#define PCD_RECEIVE           0x08		//接收数据
#define PCD_TRANSMIT          0x04		//发送数据
#define PCD_TRANSCEIVE        0x0C		//发送并接收数据
#define PCD_RESETPHASE        0x0F		//复位
#define PCD_CALCCRC           0x03		//CRC计算

// MIFARE command set
#define PICC_REQIDL           0x26			//寻找天线内未进入休眠状态
#define PICC_ANTICOLL         0x93			//寻天线区内所有卡
#define PICC_SElECTTAG        0x93			//防冲撞

//和MF522通讯时返回的代码
#define MI_OK                 0					
#define MI_NOTAGERR           1
#define MI_ERR                2
#define MAX_LEN               16

// RC522 register map
#define CommandReg        0x01
#define CommIEnReg        0x02
#define CommIrqReg        0x04
#define ErrorReg          0x06
#define Status2Reg        0x08
#define FIFODataReg       0x09
#define FIFOLevelReg      0x0A
#define ControlReg        0x0C
#define BitFramingReg     0x0D
#define ModeReg           0x11
#define TxControlReg      0x14
#define TModeReg          0x2A
#define TPrescalerReg     0x2B
#define TReloadRegL       0x2D
#define TReloadRegH       0x2C
#define TxASKReg          0x15
#define DivIrqReg         0x05
#define CRCResultRegM     0x21
#define CRCResultRegL     0x22

#endif
