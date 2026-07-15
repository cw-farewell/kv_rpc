//
// Created by cw on 2026/7/7.
//

#ifndef KV_RPC_CODEC_H
#define KV_RPC_CODEC_H

#include "common/message.h"
#include "common/buffer.h"
#include <cstring>
#include <stdexcept>
#include <utility>
#include <string>
#include <zlib.h>


//消息类型敞亮
constexpr uint8_t kMsgPut=0x01;//写请求
constexpr uint8_t kMsgGet=0x02;//读请求
constexpr uint8_t kMsgDelete=0x03;//删请求
constexpr uint8_t kMsgResponse=0x04;//响应
//Encode Message->Buffer
inline void Encode(const Message& msg,Kv_rpc::Buffer& buf) {
    //第一步：写入固定的12字节Header
    buf.Write(&msg.header,sizeof(Header));
    uint32_t c=crc32(0L,Z_NULL,0);//初始值
    //算Header
    c=crc32(c,reinterpret_cast<const unsigned char*>(&msg.header),sizeof(Header));//喂Header
    c=crc32(c,reinterpret_cast<const unsigned char*>(msg.payload.data()),msg.payload.size());
    //第二步：写入变长的payload
    if (!msg.payload.empty())
    buf.Write(msg.payload.data(),msg.payload.size());
    buf.Write(&c,sizeof(c));//传地址进去
}
inline Message Decode(Kv_rpc::Buffer& buf) {
    //第一步：检查是否有足够的数据读Header
    if (buf.ReadableBytes()<sizeof(Header)) {
        throw std::runtime_error("Decode:not enough data for header");

    }
    //第二步：读出header
    Header hdr;
    buf.Read(&hdr,sizeof(Header));

    //第三步：校验magic和version
    if (!IsValidHeader(hdr)) {
        throw std::runtime_error("Decode:invalid magic or version");

    }
    //第四步：按payload_length读出payload
    std::string payload;
    if (hdr.payload_length>0) {
        if (buf.ReadableBytes()<hdr.payload_length) {
            throw std::runtime_error("Decode:not enough data for payload");
        }
        payload.resize(hdr.payload_length);
        buf.Read(payload.data(),hdr.payload_length);
    }
    if (buf.ReadableBytes()<4) {
        throw std::runtime_error("数据不完整，缺少CRC");
    }
    uint32_t received_crc;
    buf.Read(&received_crc,4);
    //重新校验
    uint32_t computed=crc32(0L,Z_NULL,0);
    computed=crc32(computed,reinterpret_cast<const unsigned char*>(&hdr),sizeof(Header));
    computed=crc32(computed,reinterpret_cast<const unsigned char*>(payload.data()),payload.size());
    //比对
    if (computed!=received_crc) {
        throw std::runtime_error("CRC校验失败!数据损坏");
    }
    return Message{hdr,std::move(payload)};
}
//MakeRquest:快速构造请求
inline Message MakeRequest(uint8_t type,uint32_t request_id,const std::string& payload) {
    Header hdr;
    hdr.magic=0x4B56;
    hdr.type=type;
    hdr.version=1;
    hdr.request_id=request_id;
    hdr.payload_length=static_cast<uint32_t>(payload.size());
    return Message{hdr,payload};
}
//MakeResponse快速构造响应消息
inline Message MakeResponse(uint32_t request_id,const std::string& payload) {
    Header hdr;
    hdr.magic=0x4B56;
    hdr.type=kMsgResponse;
    hdr.version=1;
    hdr.request_id=request_id;
    hdr.payload_length=static_cast<uint32_t>(payload.size());
    return Message{hdr,payload};
}
//EncodeKeyValue:把Key和value打包成payload字符串
//格式：key_len(4字节）+key+value_len(4字节）+value
inline std::string EncodeKeyValue(const std::string& key,const std::string& value) {
    std::string result;
    uint32_t key_len=static_cast<uint32_t>(key.size());
    uint32_t value_len=static_cast<uint32_t>(value.size());
    result.append(reinterpret_cast<const char*>(&key_len),sizeof(key_len));
    result.append(key);
    result.append(reinterpret_cast<const char*>(&value_len),sizeof(value_len));
    result.append(value);
    return result;

}
//DecodeKeyValue:从payload里拆回key和value
inline std::pair<std::string,std::string> DecodeKeyValue(const std::string& payload){
    //边界检查:至少要有4字节读key_len
    if (payload.size()<sizeof(uint32_t)) {
        throw std::runtime_error("DecodeKeyValue:payload too short for key_len");
    }
    const char* p=payload.data();//游标指向payload开头
    const char* end=payload.data()+payload.size();//payload末尾作为哨兵
    //第一步：读key长度（4字节）
    uint32_t key_len;
    std::memcpy(&key_len,p,sizeof(key_len));
    p+=sizeof(key_len);

    //第二步：读key内容
    if (p+key_len>end) {
        throw std::runtime_error("DecodeKeyValue:key exceeds payload");
    }
    std::string key(p,key_len);//从p开始取key_len个字符
    p+=key_len;
    //第三步：读value长度
    uint32_t value_len;
    std::memcpy(&value_len,p,sizeof(value_len));
    p+=sizeof(value_len);
    //第四步：读value长度（value_len字节）
    if (p+value_len>end) {
        throw std::runtime_error("DecodeKeyValue:value exceeds payload");
    }
    std::string value(p,value_len);
    return {key,value};
}
// EncodeKey: 只打包 key（用于 Get / Delete 请求）
inline std::string EncodeKey(const std::string& key) {
    std::string result;
    uint32_t key_len = static_cast<uint32_t>(key.size());
    result.append(reinterpret_cast<const char*>(&key_len), sizeof(key_len));
    result.append(key);
    return result;
}
// DecodeKey: 只拆回 key
inline std::string DecodeKey(const std::string& payload) {
    if (payload.size() < sizeof(uint32_t)) {
        throw std::runtime_error("DecodeKey: payload too short");
    }
    uint32_t key_len;
    std::memcpy(&key_len, payload.data(), sizeof(key_len));
    if (sizeof(uint32_t) + key_len > payload.size()) {
        throw std::runtime_error("DecodeKey: key exceeds payload");
    }
    return std::string(payload.data() + sizeof(uint32_t), key_len);
}
#endif //KV_RPC_CODEC_H
