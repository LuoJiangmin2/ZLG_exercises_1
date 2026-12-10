#include<iostream>
#include<string>
#include"zlgcan.h"

int CRC (const unsigned char *data, unsigned int len) ;
int main() {
     DEVICE_HANDLE device_handle = ZCAN_OpenDevice(ZCAN_USBCAN_8E_U, 0, 0);
     if (device_handle == INVALID_DEVICE_HANDLE) {
        std::cout << "Failed to open device." << std::endl;
        return -1;
    }
    //逐通道初始化
    ZCAN_CHANNEL_INIT_CONFIG init_config{};
    
    
    
    
}
