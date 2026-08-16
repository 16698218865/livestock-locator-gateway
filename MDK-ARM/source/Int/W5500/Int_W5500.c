#include "Int_W5500.h"
#include "gpio.h"
#include "wizchip_conf.h"
#include "socket.h"
#include <stdio.h>

#define SOCKET_NUMBER 0
#define LOCAL_PORT 8888

uint8_t GATEWAY[4] = {192,168,39,1};
uint8_t SUB[4] = {255,255,255,0};
uint8_t MAC[6] = {110,120,130,140,150,160};
uint8_t IP[4] = {192,168,39,120};
uint8_t SERVER_IP[4] = {192,168,39,20};
uint16_t SERVER_PORT = 888;
/**
 * 以太网芯片 - 复位
 */
void __Int_W5500_Reset(void) {
    HAL_GPIO_WritePin(W5500_RST_GPIO_Port, W5500_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(3);
    HAL_GPIO_WritePin(W5500_RST_GPIO_Port, W5500_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(3);
}

/**
 * 以太网芯片 - 初始化 
 */
void Int_W5500_Init(void) {

    // RST - 复位
    __Int_W5500_Reset();
    // 回调函数
    wizchip_register_callback();
    // 基本的网络配置
    // 网关:192.168.39.1
    setGAR(GATEWAY);
    // 子网掩码
    setSUBR(SUB);
    // MAC地址
    setSHAR(MAC);
    // IP地址
    setSIPR(IP);
    HAL_Delay(3);
}

/**
 * 以太网芯片 - 发送数据
 */
void Int_W5500_SendData(uint8_t *data, uint16_t data_length) {

    while (1) {
        // 获取Socket的状态（可用的情况下再获取）
        uint8_t status = getSn_SR(SOCKET_NUMBER);
        if ( status == SOCK_CLOSED ) {
            // 1. 创建客户端
            int8_t sn = socket(SOCKET_NUMBER, Sn_MR_TCP, LOCAL_PORT, 0);
            if ( sn == SOCKET_NUMBER ) {
                printf("Socket Create Success !!! \n");
            } else {
                HAL_Delay(1);
            }
        } else if (status == SOCK_INIT) {
            // 2. 连接服务器
            int8_t status = connect(SOCKET_NUMBER, SERVER_IP, SERVER_PORT);
            if ( status == SOCK_OK ) {
                printf("Socket Connect Server !!! \n");
            } else {
                HAL_Delay(1);
            }
        } else if (status == SOCK_ESTABLISHED) {
            // 3. 连接服务器成功
            printf("Socket Connect Server Success !!! \n");
            break;
        }

    }

     // 3. 发送数据
     send(SOCKET_NUMBER, data, data_length);
     printf("Socket Send Data Success !!! \n");
     // 4. 关闭客户端
     close(SOCKET_NUMBER);
     printf("Close Socket!!! \n");
}
