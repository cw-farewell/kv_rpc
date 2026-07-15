//
// Created by cw on 2026/7/7.
//

#ifndef KV_RPC_BUFFER_H
#define KV_RPC_BUFFER_H



#include<vector>
#include<cstring>
#include<stdexcept>

namespace Kv_rpc {
    class Buffer {
        std::vector<char> data_;
        size_t read_pos_=0;//读到哪里了
        size_t write_pos_=0;//写到哪里了
        size_t count_=0;//存了多少数据
        static constexpr size_t kMaxSize=64*1024;
    public:
        explicit Buffer(size_t capacity=4096)
            :data_(capacity)
        ,read_pos_(0)
        ,write_pos_(0)
        ,count_(0)
        {}
        void Write(const void* src,size_t len) {
            if (len>WriteableBytes()) {
                //扩容
                EnsureWritableBytes(len);
            }
            size_t len1=std::min(len,data_.size()-write_pos_);
            size_t len2=len-len1;
            std::memcpy(&data_[write_pos_],src,len1);
            std::memcpy(&data_[0],static_cast<const char*>(src)+len1,len2);
            write_pos_=(write_pos_+len)%data_.size();
            count_+=len;
        }
        void Read(void* dst,size_t len) {
            if (ReadableBytes()<len) {
                throw std::out_of_range("not enough data");
            }
            size_t len1=std::min(data_.size()-read_pos_,len);
            size_t len2=len-len1;

            std::memcpy(static_cast<char*>(dst),&data_[read_pos_],len1);
            std::memcpy(static_cast<char*>(dst)+len1,&data_[0],len2);
            read_pos_=(read_pos_+len)%data_.size();
            count_-=len;

        }
        //Peek:和Read一样拷贝数据，但不移动read_pos
        //用于“先看一眼消息头，确认数据完整了再正式读“
        void Peek(void* dst,size_t len)const {

            if (ReadableBytes()<len) {
                throw std::out_of_range("not enough data for peek");
            }
            size_t len1=std::min(data_.size()-read_pos_,len);
            size_t len2=len-len1;

            std::memcpy(static_cast<char*>(dst),&data_[read_pos_],len1);
            std::memcpy(static_cast<char*>(dst)+len1,&data_[0],len2);
        }
        //丢弃len字节，不拷贝数据，只移动读指针
        void Skip(size_t len) {
            if (len>ReadableBytes()) {
                throw std::out_of_range("not enough data for skip");
            }
            read_pos_=(read_pos_+len)%data_.size();
            count_-=len;
        }
        //
        void EnsureWritableBytes(size_t len) {
            if (WriteableBytes()>=len)return;
            size_t cap=Capacity();
            while (len>cap-count_&&cap<kMaxSize) {
                cap=cap*2;

            }
            if (len>cap-count_) {
                throw std::out_of_range("容量不够");
            }
            std::vector<char> new_data(cap);
            size_t len1=std::min(data_.size()-read_pos_,count_);
            size_t len2=count_-len1;
            std::memcpy(&new_data[0],&data_[read_pos_],len1);
            std::memcpy(&new_data[0]+len1,&data_[0],len2);
            data_=std::move(new_data);
            read_pos_=0;
            write_pos_=count_;
        }
        // AdvanceWrite(n) 是 WritePtr() 的搭档——WritePtr() 返回写区域的裸指针，外部（比如
        //recv()）直接往里写数据，写完后调用 AdvanceWrite(n) 推进写指针。
        void AdvanceWrite(size_t n) {
            write_pos_=(write_pos_+n)%data_.size();
            count_+=n;
        }
        //返回写指针
        char* WritePtr() {
            return &data_[write_pos_];
        }
        size_t ReadableBytes() const {
            return count_;
        }
        size_t WriteableBytes() const {
            return data_.size()-count_;
        }
        //返回可读数据的起始指针（用于send等需要裸指针的系统调用)
        // const char* Data() const {
        //     return &data_[read_pos_];
        // }
        //清空缓冲区
        void Clear() {
            read_pos_=0;
            write_pos_=0;
            count_=0;
        }
        //读缓冲区是否为空
        bool Empty() const{
            return count_==0;
        }
        //返回容量
        size_t Capacity()const {
            return data_.size();
        }
        //返回std::string
        std::string ReadString(size_t len) {
            if (ReadableBytes()<len) {
                throw std::out_of_range("not enough data");
            }

            size_t len1=std::min(data_.size()-read_pos_,len);
            size_t len2=len-len1;
            std::string ans(len,'\0');
            std::memcpy(&ans[0],&data_[read_pos_],len1);
            std::memcpy(&ans[0]+len1,&data_[0],len2);
            read_pos_=(read_pos_+len)%data_.size();
            count_-=len;
            return ans;
        }
        //写入字符串
        void WriteString(const std::string &str) {
            Write(str.data(),str.size());
        }
        template<typename T>
        T ReadAs() {
            T v;
            Read(&v,sizeof(T));
            return v;
        }
        template<typename T>
        void WriteAs(T v) {
            Write(&v,sizeof(T));
        }
    };
}
#endif //KV_RPC_BUFFER_H