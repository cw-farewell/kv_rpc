//
// Created by cw on 2026/7/7.
//

#ifndef KV_RPC_MESSAGE_H
#define KV_RPC_MESSAGE_H


#include<string>
#include<cstdint>
// === 协议常量：放这里 ===
 constexpr size_t kHeaderSize = 12;
#pragma pack(push,1)
// 为什么需要 #pragma pack(1)？
//
//  不加的情况： 编译器为了性能，会在结构体字段之间插入"填充字节"（padding），让每个字段
//  对齐到自己的自然边界。比如：
struct Header {
    uint16_t magic=0x4B56;
    uint8_t type=0x01;
    uint8_t version=1;
    uint32_t request_id=0;
    uint32_t payload_length=0;
};
#pragma pack(pop) 
// === Header 校验函数：放这里（紧跟在 Header 后面）===
inline bool IsValidHeader(const Header& hdr) {
    return hdr.magic==0x4B56&& hdr.version==1;
}
       // 恢复之前保存的对齐设置
struct Message {
    Header header;
    std::string payload;
};
#endif //KV_RPC_MESSAGE_H