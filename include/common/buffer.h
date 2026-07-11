//
// Created by cw on 2026/7/7.
//

#ifndef KV_RPC_BUFFER_H
#define KV_RPC_BUFFER_H



#include<vector>
#include<cstring>
#include<stdexcept>

class Buffer {
    std::vector<char> data;
    size_t read_pos_=0;//读到哪里了
    size_t write_pos_=0;//写到哪里了
public:
    void Write(const void* src,size_t len) {
        //空间不够扩容
        if (write_pos_+len>data.size()) {
            data.resize(write_pos_+len);
        }
        std::memcpy(&data[write_pos_],src,len);//这行代码的核心作用就是：把 src 指向的 len 个字节的数据，原封不动地拷贝到 data 这个缓冲区（buffer）里，并且是从 write_pos_ 这个位置开始写入。

       // 把它拆解成通俗的话，就是“向一个字节数组的指定偏移位置写入一段二进制数据”。
        write_pos_+=len;
    }
    void Read(void* dst,size_t len) {
        if (read_pos_+len>write_pos_) {
            throw std::out_of_range("not enough data");
        }
        std::memcpy(dst,&data[read_pos_],len);
        read_pos_+=len;

    }
    //Peek:和Read一样拷贝数据，但不移动read_pos
    //用于“先看一眼消息头，确认数据完整了再正式读“
    void Peek(void* dst,size_t len)const {
        if (read_pos_+len>write_pos_) {
            throw std::out_of_range("not enough data for peek");
        }
        std::memcpy(dst,&data[read_pos_],len);
    }
    size_t ReadableBytes() const {
        return write_pos_-read_pos_;
    }
    //返回可读数据的起始指针（用于send等需要裸指针的系统调用)
    const char* Data() const {
        return &data[read_pos_];
    }
};
#endif //KV_RPC_BUFFER_H