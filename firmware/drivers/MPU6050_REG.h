#ifndef	__MPU6050_REG_H
#define __MPU6050_REG_H
// ========== MPU6050 寄存器地址宏定义 ==========

// ---- 自检与标识 ----
#define MPU6050_WHO_AM_I        0x75    // 应返回 0x68

// ---- 电源管理 ----
#define MPU6050_PWR_MGMT_1      0x6B    // 复位值 0x40（休眠），写 0x00 唤醒
#define MPU6050_PWR_MGMT_2      0x6C    // 各轴待机控制

// ---- 采样率与滤波 ----
#define MPU6050_SMPLRT_DIV      0x19    // 采样率分频器
#define MPU6050_CONFIG          0x1A    // 数字低通滤波器（DLPF）
#define MPU6050_GYRO_CONFIG     0x1B    // 陀螺仪量程 ±250/500/1000/2000
#define MPU6050_ACCEL_CONFIG    0x1C    // 加速度计量程 ±2/4/8/16g

// ---- 加速度计数据（16位，高字节在前） ----
#define MPU6050_ACCEL_XOUT_H    0x3B
#define MPU6050_ACCEL_XOUT_L    0x3C
#define MPU6050_ACCEL_YOUT_H    0x3D
#define MPU6050_ACCEL_YOUT_L    0x3E
#define MPU6050_ACCEL_ZOUT_H    0x3F
#define MPU6050_ACCEL_ZOUT_L    0x40

// ---- 温度数据 ----
#define MPU6050_TEMP_OUT_H      0x41
#define MPU6050_TEMP_OUT_L      0x42

// ---- 陀螺仪数据（16位，高字节在前） ----
#define MPU6050_GYRO_XOUT_H     0x43
#define MPU6050_GYRO_XOUT_L     0x44
#define MPU6050_GYRO_YOUT_H     0x45
#define MPU6050_GYRO_YOUT_L     0x46
#define MPU6050_GYRO_ZOUT_H     0x47
#define MPU6050_GYRO_ZOUT_L     0x48

// ---- 中断配置 ----
#define MPU6050_INT_ENABLE      0x38    // 中断使能
#define MPU6050_INT_STATUS      0x3A    // 中断状态（读后清除）

// ---- 其他有用寄存器 ----
#define MPU6050_USER_CTRL       0x6A    // 用户控制（I2C主模式、FIFO复位等）
#define MPU6050_FIFO_EN         0x23    // FIFO使能
#define MPU6050_FIFO_COUNT_H    0x72    // FIFO计数高字节
#define MPU6050_FIFO_COUNT_L    0x73    // FIFO计数低字节
#define MPU6050_FIFO_R_W        0x74    // FIFO读写
#define MPU6050_SIGNAL_PATH_RESET 0x68  // 信号路径复位

#endif
