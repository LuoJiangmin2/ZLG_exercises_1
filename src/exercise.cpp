// USBCAN-8E-U：CAN0 接收 -> 应用层 CRC 校验 -> CAN4 转发。
#include <iostream>  // 提供 std::cerr，输出错误信息。
#include <string>    // 提供字符串和 to_string，用于拼接通道属性路径。
#include <conio.h>   // Windows 键盘接口，用于按 Esc 退出。
#include "zlgcan.h"  // 本项目 SDK 的类型、常量与函数声明。

int CRC(const unsigned char* data, unsigned int len); // 仅声明：检查 len 字节（包含协议校验字段），非零表示通过；实现另行提供。

CHANNEL_HANDLE initChannel(DEVICE_HANDLE dev, unsigned int index) // 配置并启动指定通道，返回通道句柄。
{ // 辅助函数开始。
    std::string path = std::to_string(index) + "/baud_rate"; // 生成 "0/baud_rate" 或 "4/baud_rate"。
    if (ZCAN_SetValue(dev, path.c_str(), "500000") != STATUS_OK) // 初始化前设置 500 kbit/s；两侧必须分别匹配实际总线。
        return INVALID_CHANNEL_HANDLE; // 设置失败，向 main 返回无效句柄。
    ZCAN_CHANNEL_INIT_CONFIG cfg{}; // 所有成员清零，包括验收码、保留字段和模式。
    cfg.can_type = TYPE_CAN; // USBCAN-8E-U 使用经典 CAN。
    cfg.can.acc_mask = 0xFFFFFFFF; // 验收屏蔽码全为 1，不按 CAN ID 排除报文。
    cfg.can.filter = 0; // 接收所有类型的 CAN 帧。
    cfg.can.mode = 0; // 正常模式，可接收、发送并参与总线应答。
    CHANNEL_HANDLE ch = ZCAN_InitCAN(dev, index, &cfg); // &cfg 传入配置地址，index 指定面板通道编号。
    if (ch == INVALID_CHANNEL_HANDLE) // 初始化失败时不能继续启动。
        return INVALID_CHANNEL_HANDLE; // 报告失败，由 main 关闭设备。
    if (ZCAN_StartCAN(ch) != STATUS_OK) // 启动通道，检查返回状态。
        return INVALID_CHANNEL_HANDLE; // 启动失败，同样交由 main 关闭设备。
    return ch; // 返回有效句柄，供后续接收或发送使用。
} // 辅助函数结束。

int main() // 程序入口。
{ // main 开始。
    DEVICE_HANDLE dev = ZCAN_OpenDevice(ZCAN_USBCAN_8E_U, 0, 0); // 打开第一台该型号设备；设备索引为 0，保留参数为 0。
    if (dev == INVALID_DEVICE_HANDLE) // 判断设备是否打开失败。
    { // 打开失败分支开始。
        std::cerr << "Open device failed\n"; // 输出错误信息。
        return 1; // 以失败状态退出，此时没有有效设备需要关闭。
    } // 打开失败分支结束。
    CHANNEL_HANDLE can0 = initChannel(dev, 0); // 初始化并启动 CAN0，作为输入通道。
    CHANNEL_HANDLE can4 = initChannel(dev, 4); // 初始化并启动 CAN4，作为输出通道。
    if (can0 == INVALID_CHANNEL_HANDLE || can4 == INVALID_CHANNEL_HANDLE) // 任一通道不可用都停止。
    { // 通道失败分支开始。
        std::cerr << "Init/start channel failed\n"; // 输出初始化或启动失败信息。
        ZCAN_CloseDevice(dev); // 关闭设备并释放其通道资源。
        return 1; // 返回失败状态。
    } // 通道失败分支结束。
    int result = 0; // 默认正常退出，收发失败时改为 1。
    while (!(_kbhit() && _getch() == 27)) // 未按 Esc 就继续；短路求值保证没有按键时不调用 _getch。
    { // 接收、校验、转发循环开始；Esc 键值为 27。
        ZCAN_Receive_Data rx{}; // 接收对象清零，包含 CAN 帧及接收时间戳。
        UINT count = ZCAN_Receive(can0, &rx, 1, 100); // 从 CAN0 最多读 1 帧，最多等待 100 ms，返回实际接收帧数。
        if (count == 0) // 等待后仍没有报文。
            continue; // 回到循环开头，检查退出键并继续接收。
        if (count != 1) // 本次只请求 1 帧，其他非零值按异常处理。
        { // 接收异常分支开始。
            std::cerr << "Receive failed\n"; // 输出接收错误。
            result = 1; // 标记失败。
            break; // 跳出循环，随后关闭设备。
        } // 接收异常分支结束。
        if (rx.frame.can_id & (CAN_RTR_FLAG | CAN_ERR_FLAG)) // 远程帧无业务数据，错误帧也不作为业务报文处理。
            continue; // 跳过这些帧。
        if (rx.frame.can_dlc > CAN_MAX_DLEN) // 经典 CAN 数据最多 8 字节，防止无效长度传给 CRC。
            continue; // 丢弃长度异常的帧。
        if (!CRC(rx.frame.data, rx.frame.can_dlc)) // 将数据地址和有效字节数传给 CRC；返回 0 表示失败。
            continue; // 校验失败的报文不转发。
        ZCAN_Transmit_Data tx{}; // 创建发送对象并清零；transmit_type 为 0，表示正常发送。
        tx.frame = rx.frame; // 复制 ID、帧格式、长度和数据；接收时间戳不属于 frame，不会复制。
        tx.frame.__pad = tx.frame.__res0 = tx.frame.__res1 = 0; // 清除回显、延迟发送等 SDK 附加标志，按普通帧发送。
        if (ZCAN_Transmit(can4, &tx, 1) != 1) // 从 CAN4 发送 1 帧；返回值应是成功发送的帧数 1。
        { // 发送失败分支开始。
            std::cerr << "Forward failed\n"; // 报告转发失败。
            result = 1; // 标记失败。
            break; // 离开循环，执行设备关闭操作。
        } // 发送失败分支结束。
    } // 按 Esc 或遇到收发异常后结束循环。
    ZCAN_CloseDevice(dev); // 关闭设备，释放 CAN0 和 CAN4 等设备资源。
    return result; // 返回 0 表示正常退出，1 表示失败。
} // main 结束。
