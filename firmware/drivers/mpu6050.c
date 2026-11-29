#include "stm32f10x.h"
#include "MPU6050_REG.h"
#include "mpu6050.h"

#define MPU6050_ADDR       0xD0
#define MPU6050_TIMEOUT    100000UL

static uint8_t I2C_WaitEvent(uint32_t event)      //超时防卡死：标准库的I2C等待事件是死循环，加了倒计时可以防止传感器掉线导致整机死机。
{
    uint32_t timeout = MPU6050_TIMEOUT;

    while (I2C_CheckEvent(I2C1, event) != SUCCESS)
    {
        if (--timeout == 0U)
        {
            return 0U;
        }
    }
    return 1U;
	}//将I2C_CheckEvent死等封装为一个超出计时就结束的函数，可以避免死等，程序死机

static void I2C_RecoverBus(void)//I2C总线恢复：当通信超时或出错时，强行发STOP信号释放总线，防止SDA/SCL被拉死。
{
    I2C_GenerateSTOP(I2C1, ENABLE);
    I2C_AcknowledgeConfig(I2C1, ENABLE);
}

void MPU6050_Init(void)//i2c读取mpu的基础配置, 初始化：PB6(SCL)/PB7(SDA) 配为复用开漏(AF_OD)，配置100kHz，唤醒传感器并设置 ±2000dps 和 ±16g 量程。
{
    GPIO_InitTypeDef GPIO_InitStruct;
    I2C_InitTypeDef I2C_InitStruct;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);

    /* PB6 = SCL, PB7 = SDA, alternate-function open-drain */
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_OD;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStruct);

    I2C_InitStruct.I2C_Mode = I2C_Mode_I2C;
    I2C_InitStruct.I2C_DutyCycle = I2C_DutyCycle_2;
    I2C_InitStruct.I2C_OwnAddress1 = 0x00;
    I2C_InitStruct.I2C_Ack = I2C_Ack_Enable;
    I2C_InitStruct.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_InitStruct.I2C_ClockSpeed = 100000;
    I2C_Init(I2C1, &I2C_InitStruct);
    I2C_Cmd(I2C1, ENABLE);

    MPU6050_WriteReg(MPU6050_PWR_MGMT_1, 0x01);   /* wake, X gyro PLL */
    MPU6050_WriteReg(MPU6050_PWR_MGMT_2, 0x00);
    MPU6050_WriteReg(MPU6050_SMPLRT_DIV, 0x09);   /* 100 Hz */
    MPU6050_WriteReg(MPU6050_CONFIG, 0x06);
    MPU6050_WriteReg(MPU6050_GYRO_CONFIG, 0x18);  /* +/-2000 dps */
    MPU6050_WriteReg(MPU6050_ACCEL_CONFIG, 0x18); /* +/-16 g */
}

void MPU6050_WriteReg(uint8_t reg, uint8_t data)//读寄存器：I2C标准“先写后读”时序（Repeat Start切换方向），加了超时保护。
{
    I2C_GenerateSTART(I2C1, ENABLE);
    if (!I2C_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT)) { I2C_RecoverBus(); return; }

    I2C_Send7bitAddress(I2C1, MPU6050_ADDR, I2C_Direction_Transmitter);
    if (!I2C_WaitEvent(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED)) { I2C_RecoverBus(); return; }

    I2C_SendData(I2C1, reg);
    if (!I2C_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED)) { I2C_RecoverBus(); return; }

    I2C_SendData(I2C1, data);
    if (!I2C_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED)) { I2C_RecoverBus(); return; }

    I2C_GenerateSTOP(I2C1, ENABLE);
}

uint8_t MPU6050_ReadReg(uint8_t reg)
{
    uint8_t data = 0U;

    I2C_GenerateSTART(I2C1, ENABLE);
    if (!I2C_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT)) { I2C_RecoverBus(); return 0U; }

    I2C_Send7bitAddress(I2C1, MPU6050_ADDR, I2C_Direction_Transmitter);
    if (!I2C_WaitEvent(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED)) { I2C_RecoverBus(); return 0U; }

    I2C_SendData(I2C1, reg);
    if (!I2C_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED)) { I2C_RecoverBus(); return 0U; }

    I2C_GenerateSTART(I2C1, ENABLE);
    if (!I2C_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT)) { I2C_RecoverBus(); return 0U; }

    I2C_Send7bitAddress(I2C1, MPU6050_ADDR, I2C_Direction_Receiver);
    if (!I2C_WaitEvent(I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED)) { I2C_RecoverBus(); return 0U; }

    I2C_AcknowledgeConfig(I2C1, DISABLE);
    I2C_GenerateSTOP(I2C1, ENABLE);

    {
        uint32_t timeout = MPU6050_TIMEOUT;
        while (I2C_GetFlagStatus(I2C1, I2C_FLAG_RXNE) == RESET)
        {
            if (--timeout == 0U)
            {
                I2C_RecoverBus();
                return 0U;
            }
        }
    }

    data = I2C_ReceiveData(I2C1);
    I2C_AcknowledgeConfig(I2C1, ENABLE);
    return data;
}

int16_t MPU6050_ReadInt16(uint8_t reg)//高位先行所以通过位运算拼成2个字节,高位左移8位 | 低位，并强转为有符号16位(int16_t)，因为传感器有负数。
{
    uint8_t high = MPU6050_ReadReg(reg);
    uint8_t low = MPU6050_ReadReg((uint8_t)(reg + 1U));
    return (int16_t)(((uint16_t)high << 8) | low);
}

void MPU6050_Getdata(MPU6050_Data_t *pData)//利用结构体读取imu的六轴数据,获取六轴数据：连续读取X/Y/Z的加速度和角速度，打包进结构体
{
    pData->accel_x = MPU6050_ReadInt16(MPU6050_ACCEL_XOUT_H);
    pData->accel_y = MPU6050_ReadInt16(MPU6050_ACCEL_YOUT_H);
    pData->accel_z = MPU6050_ReadInt16(MPU6050_ACCEL_ZOUT_H);
    pData->gyro_x = MPU6050_ReadInt16(MPU6050_GYRO_XOUT_H);
    pData->gyro_y = MPU6050_ReadInt16(MPU6050_GYRO_YOUT_H);
    pData->gyro_z = MPU6050_ReadInt16(MPU6050_GYRO_ZOUT_H);
}
