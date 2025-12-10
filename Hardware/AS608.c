#include "stm32f10x.h"                  // Device header
#include <stdio.h>
#include "Delay.h"
#include "usart2.h"
#include "Serial.h"
#include <string.h>

//定义两个buffer,AS608包头与地址
#define 	CharBuffer1		0x01
#define 	CharBuffer2		0X02
uint16_t AS608_HEAD = 0XEF01;
uint32_t AS608_ADDR = 0XFFFFFFFF;
//定义data数组
uint8_t as608_receive_data[64] = {0};

//发送包头,每次只能发8位，先发送高位
static void as608_send_head(void)
{
		USART2_SendData(AS608_HEAD>>8);//发送0xEF,高八位
	  USART2_SendData(AS608_HEAD);
}


//发送芯片地址
static void as608_send_address(void)
{
		USART2_SendData(AS608_ADDR>>24);
	  USART2_SendData(AS608_ADDR>>16);
		USART2_SendData(AS608_ADDR>>8);
		USART2_SendData(AS608_ADDR);
}

//发送包标识
static void as608_send_logo(uint8_t logo)
{
		USART2_SendData(logo);
}


//发送包长度
static void as608_send_length(uint16_t length)
{
		USART2_SendData(length>>8);
		USART2_SendData(length);
}

//发送指令码
static void as608_send_cmd(uint8_t cmd)
{
		USART2_SendData(cmd);
}

//发送检验和
static void as608_send_checksum(uint16_t checksum)
{
		USART2_SendData(checksum>>8);
		USART2_SendData(checksum);
}

//发送BufferID
static void as608_send_BufferID(uint8_t BufferID)
{
		USART2_SendData(BufferID);
}

//发送StartPage
static void as608_send_StartPage(uint16_t StartPage)
{
		USART2_SendData(StartPage>>8);
		USART2_SendData(StartPage);
}

//发送PageNum
static void as608_send_PageNum(uint16_t PageNum)
{
		USART2_SendData(PageNum>>8);
		USART2_SendData(PageNum);
}

//发送PageID
static void as608_send_PageID(uint16_t PageID)
{
		USART2_SendData(PageID>>8);
		USART2_SendData(PageID);
}


static void as608_send_N(uint16_t N)
{
		USART2_SendData(N>>8);
		USART2_SendData(N);
}



/**
 * @brief  接收 AS608 数据包并返回确认码（比如 0x00 表示成功）
 * @param  timeout_ms: 接收超时时间（毫秒）
 * @param  data: 可选参数，返回的附加数据（如匹配ID），可为NULL
 * @retval 确认码，如 0x00成功，0x01错误等
 */
uint8_t as608_detection_data(uint32_t timeout_ms, uint8_t expected_cmd, void *data)
{
    uint8_t recv;
    uint16_t i = 0;
    uint32_t timeout = 0;

    memset(as608_receive_data, 0, sizeof(as608_receive_data));

    // Step 1: 接收至少前12字节（包头+地址+包标识+包长度），并且为每一个字节的接收设定超时时间,乘以10是因为要把毫秒转为微秒
    while (i < 12 && timeout < timeout_ms * 10)
    {
        if (USART_GetFlagStatus(USART2, USART_FLAG_RXNE) != RESET)
        {
            recv = USART_ReceiveData(USART2);
            as608_receive_data[i++] = recv;
            timeout = 0;
        }
        else
        {
					  //防止在用串口读数据时过度浪费cpu资源
            Delay_us(100);
					 //每100us执行一次，前面的if判断是ns级几乎可以忽略不计
            timeout++;
        }
    }
		//如果没有接收满12个字节就返回错误码
    if (i < 12) return 0xFF;

    // Step 2: 验证包头是否正确
    if (!(as608_receive_data[0] == 0xEF && as608_receive_data[1] == 0x01))
        return 0xFF;

    // Step 3: 解析包长度，第七和第八个字节是包长度，第7位是高位，第8位是低位
    uint16_t pkg_len = ((uint16_t)as608_receive_data[7] << 8) | as608_receive_data[8];
		//pkg_len算出的是内容部分和校验和，不包含前面9个位
    if (pkg_len + 9 > sizeof(as608_receive_data))
        return 0xFF; // 防止溢出

    uint16_t total_len = pkg_len + 9;

    // Step 4: 接收剩余数据
    while (i < total_len && timeout < timeout_ms * 10)
    {
        if (USART_GetFlagStatus(USART2, USART_FLAG_RXNE) != RESET)
        {
            recv = USART_ReceiveData(USART2);
            as608_receive_data[i++] = recv;
            timeout = 0;
        }
        else
        {
            Delay_us(100);
            timeout++;
        }
    }
    if (i < total_len) return 0xFF;

    // Step 5: 校验和验证（可选）
    uint16_t checksum_calc = 0;
		//包长度与内容
    for (int idx = 6; idx < total_len - 2; idx++)
    {
        checksum_calc += as608_receive_data[idx];
    }
    uint16_t checksum_recv = (as608_receive_data[total_len - 2] << 8) | as608_receive_data[total_len - 1];
    if (checksum_calc != checksum_recv)
        return 0xFF;

    uint8_t confirm_code = as608_receive_data[9]; // 确认码

    // Step 6: 根据确认码和期望命令解析数据
    if (confirm_code == 0x00 && data != NULL)
    {
        switch (expected_cmd)
        {
            case 0x1D: // 读取模板个数返回数据
            {
                uint16_t *num_ptr = (uint16_t *)data;
                *num_ptr = ((uint16_t)as608_receive_data[10] << 8) | as608_receive_data[11];
                break;
            }

            case 0x04: // 搜索指纹返回PageID
            {
                uint16_t *id_ptr = (uint16_t *)data;
                *id_ptr = ((uint16_t)as608_receive_data[10] << 8) | as608_receive_data[11];
                break;
            }

            // 其他命令扩展解析...

            default:
                break;
        }
    }

    return confirm_code; // 0x00表示成功，其他表示错误码
}





//读取图像
uint8_t	PS_GetImage(void)
{
		uint8_t result;
	  
	  //清空缓存
	  USART_ClearRxBuffer(USART2);
	  as608_send_head();
		as608_send_address();
		as608_send_logo(0x01); //发送包标识
    as608_send_length(0x03);
		as608_send_cmd(0x01);
	  as608_send_checksum(0x05);
		
	  //开启串口接收
	
		//验证是否与固定格式匹配
	  result = as608_detection_data(300,0x01,NULL);
		if(result == 0xFF)
		result = 0x01;
		
		return result;
}



//生成特征
uint8_t	PS_GenChar(uint8_t BufferID)
{
		uint8_t result;
		uint16_t checksum;
	  
	  //清空缓存
	  USART_ClearRxBuffer(USART2);
	  as608_send_head();
		as608_send_address();
		as608_send_logo(0x01); //发送包标识
    as608_send_length(0x04);
		as608_send_cmd(0x02);
	  as608_send_BufferID(BufferID);
	  checksum = 0x01 + 0x04 + 0x02 + BufferID;
	  as608_send_checksum(checksum);
		
	  //开启串口接收
	
	  result = as608_detection_data(300,0x02,NULL);
		if(result == 0xFF)
		result = 0x01;
		
		return result;
}

//比对特征
uint8_t	PS_Match(void)
{
		uint8_t result;

	  
	  //清空缓存
	  USART_ClearRxBuffer(USART2);
	  as608_send_head();
		as608_send_address();
		as608_send_logo(0x01); //发送包标识
    as608_send_length(0x03);
		as608_send_cmd(0x03);
	  as608_send_checksum(0x07);
		
	  //开启串口接收
	
	  result = as608_detection_data(300,0x03,NULL);
		if(result == 0xFF)
		result = 0x01;
		
		return result;
}


//生成模板
uint8_t	PS_RegModel(void)
{
		uint8_t result;

	  
	  //清空缓存
	  USART_ClearRxBuffer(USART2);
	  as608_send_head();
		as608_send_address();
		as608_send_logo(0x01); //发送包标识
    as608_send_length(0x03);
		as608_send_cmd(0x05);
	  as608_send_checksum(0x09);
		
	  //开启串口接收
	
	  result = as608_detection_data(300,0x05,NULL);
		if(result == 0xFF)
		result = 0x01;
		
		return result;
}

//储存模板
uint8_t	PS_StoreChar(uint8_t BufferID,uint16_t PageID)
{
		uint8_t result;
		uint16_t checksum;

	  
	  //清空缓存
	  USART_ClearRxBuffer(USART2);
	  as608_send_head();
		as608_send_address();
		as608_send_logo(0x01); //发送包标识
    as608_send_length(0x06);
		as608_send_cmd(0x06);
		as608_send_BufferID(BufferID);
	  as608_send_PageID(PageID);
		checksum = 0x01 + 0x06 + 0x06 + BufferID + PageID;
	  as608_send_checksum(checksum);
		
	  //开启串口接收
	
	  result = as608_detection_data(300,0x06,0);
		if(result == 0xFF)
		result = 0x01;
		
		return result;
}


//删除模板
uint8_t	PS_DeletChar(uint16_t PageID,uint16_t N)
{
		uint8_t result;
		uint16_t checksum;

	  
	  //清空缓存
	  USART_ClearRxBuffer(USART2);
	  as608_send_head();
		as608_send_address();
		as608_send_logo(0x01); //发送包标识
    as608_send_length(0x07);
		as608_send_cmd(0x0c);
		as608_send_PageID(PageID);
	  as608_send_N(N);
	  checksum = 0x01+0x0C + 0x07 + 
           ((PageID >> 8) & 0xFF) + (PageID & 0xFF) + 
           ((N >> 8) & 0xFF) + (N & 0xFF);

	  as608_send_checksum(checksum);
		
	  //开启串口接收
	
	  result = as608_detection_data(300,0x0c,NULL);
		if(result == 0xFF)
		result = 0x01;
		
		return result;
}


//清空指纹库
uint8_t	PS_Empty(void)
{
		uint8_t result;

	  
	  //清空缓存
	  USART_ClearRxBuffer(USART2);
	  as608_send_head();
		as608_send_address();
		as608_send_logo(0x01); //发送包标识
    as608_send_length(0x03);
		as608_send_cmd(0x0d);
	  as608_send_checksum(0x11);
		
	  //开启串口接收
	
	  result = as608_detection_data(300,0x0d,NULL);
		if(result == 0xFF)
		result = 0x01;
		
		return result;
}


//高速搜索指纹
uint8_t	PS_HighSpeedSearch(uint8_t BufferID,uint16_t StartPage,uint16_t PageNum,uint16_t *ID)
{
		uint8_t result;
		uint16_t checksum;
	  
	  //清空缓存
	  USART_ClearRxBuffer(USART2);
	  as608_send_head();
		as608_send_address();
		as608_send_logo(0x01); //发送包标识
    as608_send_length(0x08);
		as608_send_cmd(0x1b);
	  as608_send_BufferID(BufferID);
	  as608_send_StartPage(StartPage);
		as608_send_PageNum(PageNum);
		checksum = 0x01+0x08+0x1b+BufferID+StartPage+PageNum;
	  as608_send_checksum(checksum);
		
	  //开启串口接收
	
	  result = as608_detection_data(300,0x1b,ID);
		if(result == 0xFF)
		result = 0x01;
		
		return result;
}

//搜索指纹
uint8_t	PS_Search(uint8_t BufferID,uint16_t StartPage,uint16_t PageNum,uint16_t *ID)
{
		uint8_t result;
		uint16_t checksum;
	  
	  //清空缓存
	  USART_ClearRxBuffer(USART2);
	  as608_send_head();
		as608_send_address();
		as608_send_logo(0x01); //发送包标识
    as608_send_length(0x08);
		as608_send_cmd(0x04);
	  as608_send_BufferID(BufferID);
	  as608_send_StartPage(StartPage);
		as608_send_PageNum(PageNum);
		checksum = 0x01+0x08+0x04+BufferID+StartPage+PageNum;
	  as608_send_checksum(checksum);
		
	  //开启串口接收
	
	  result = as608_detection_data(300,0x04,ID);
		if(result == 0xFF)
		result = 0x01;
		
		return result;
}


//有效模版个数
uint8_t	PS_ValidTempleteNum(uint16_t* NUM)
{
		uint8_t result;

	  
	  //清空缓存
	  USART_ClearRxBuffer(USART2);
	  as608_send_head();
		as608_send_address();
		as608_send_logo(0x01); //发送包标识
    as608_send_length(0x03);
		as608_send_cmd(0x1d);
	  as608_send_checksum(0x21);
		
	  //开启串口接收
	
	  result = as608_detection_data(300,0x1d,NUM);
		if(result == 0xFF)
		result = 0x01;
		
		return result;
}



 uint8_t AS608_Init(void)
{
    uint16_t template_num = 0;
    uint8_t res;

    // 延时等待模块启动（可选）
    Delay_ms(100);

    // 尝试读取指纹模板数量，测试通信
    res = PS_ValidTempleteNum(&template_num);
    if(res == 0x00)
    {
        printf(" AS608 初始化成功！当前指纹数量: %d\r\n", template_num);
        return 0; // 成功
    }
    else
    {
        printf("? AS608 初始化失败，请检查连接\r\n");
        return res; // 失败
    }
}


//录入指纹
void AS608_add_fingerprint(void)
{
	 uint8_t res;
	 printf("系统启动...\r\n");

    // 初始化指纹模块
    if (AS608_Init() != 0x00)
    {
        printf("指纹模块初始化失败！\r\n");
			  //如果初始化失败，就卡在那里
        while(1);
    }

    printf("指纹模块就绪\r\n");

    // ---------- Step 1: 添加指纹 ----------
    printf("开始录入指纹...\r\n");
    
    while (1)
    {
				//获取第一次指纹图像，生成特征图
        printf("请放置手指进行第一次采集...\r\n");
        while (PS_GetImage() != 0x00); //等待指纹录入完成
        res = PS_GenChar(1);   // 生成 CharBuffer1
        if (res != 0x00) { printf("第一次特征生成失败\r\n"); continue; }

        printf("请移开手指\r\n");
        Delay_ms(1500);

				//获取第二次指纹图像，生成特征图
        printf("请再次放置手指进行第二次采集...\r\n");
        while (PS_GetImage() != 0x00);
        res = PS_GenChar(2);   // 生成 CharBuffer2
        if (res != 0x00) { printf("第二次特征生成失败\r\n"); continue; }
				
				//比对两枚指纹特征
				res = PS_Match();
        if (res != 0x00)
        {
            printf("两次指纹不匹配，请重试\r\n");
            continue;
        }

        // 合并特征并存储
        res = PS_RegModel();
        if (res != 0x00) { printf("合并特征失败\r\n"); continue; }

        res = PS_StoreChar(2, 0); // 存储到第 0 号 ID
        if (res == 0x00)
        {
            printf("指纹录入成功！ID = 0\r\n");
            break;
        }
        else
        {
            printf("存储失败，错误码: 0x%02X\r\n", res);
        }
    }
	}

	
//验证指纹
uint8_t CheckFingerPrint(void)
{
				 uint8_t res;
        uint16_t match_id = 0;
        printf("\r\n请放置手指进行验证...\r\n");
   
        // 获取图像
        while (PS_GetImage() != 0x00);

        // 生成功能特征
        res = PS_GenChar(1);
        if (res != 0x00)
        {
            printf("特征生成失败，错误码: 0x%02X\r\n", res);
						return 0;
            //continue;
        }

        // 搜索比对
        res = PS_Search(1, 0, 10, &match_id); // 在0~9号模板中查找
        if (res == 0x00)
        {
            printf("验证成功！匹配ID: %d\r\n", match_id);
						return 1;
            //SG90_SetAngle(90);    // 控制舵机转动
            //Delay_ms(1000);
            //SG90_SetAngle(0);     // 恢复原位
        }
        else if (res == 0x09)
        {
            printf("验证失败，未找到匹配指纹\r\n");
					  return 0;
        }
        else
        {
            printf("指纹搜索失败，错误码: 0x%02X\r\n", res);
					  return 0;
        }
       // Delay_ms(1500);
}
//删除一个指纹
uint8_t as608_delete_fingerprint(void)
{
	  printf("执行删除指纹操作\r\n");
		uint8_t result;
		uint16_t match_id = 0;
	  if(PS_Search(1,0,10,&match_id) != 0x00)
		{
			printf("没有找到指纹\r\n");
			return 1;
		}
		
		result = PS_DeletChar(match_id,1);
		if(result)
		printf("删除指纹失败\r\n");
		else
		printf("删除指纹成功\r\n");
		return result;
	}

//查找指纹个数
uint16_t as608_find_fingerprints_num(void)
{
    uint8_t result;
    uint16_t num ;

    result = PS_ValidTempleteNum(&num);

    if (result == 0x00)
    {
        printf("查询指纹个数成功 NUM: %d\r\n", num);
        return num;
    }
    else
    {
        printf("查询指纹个数失败，错误码: 0x%02X\r\n", result);
        return 0xFFFF;  // 作为查询失败的标志
    }
}
