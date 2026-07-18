  //
// KV-RPC Server
//
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <iostream>
#include <cstring>
#include <thread>

#include "common/buffer.h"
#include "common/codec.h"
#include "common/message.h"
#include "common/lru_cache.h"
void HandleClient(int client_fd,LRUCache& store);
int main() {
    std::cout << "KV-RPC Server starting..." << std::endl;

    // 第1步：创建 socket
    // AF_INET = IPv4
    // SOCK_STREAM = TCP（流式传输）
    // 0 = 自动选择协议（TCP）
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        std::cerr << "socket() failed" << std::endl;
        return 1;
    }
    std::cout << "Socket created." << std::endl;
    //第二步:bind--给socket绑定地址和端口
    struct sockaddr_in addr;
    addr.sin_family=AF_INET;//IPV4
    addr.sin_port=htons(8080);//htons转成网络字节序
    addr.sin_addr.s_addr=INADDR_ANY;//监听本机所有网卡(0.0.0.0)
    if (bind(server_fd,(struct sockaddr*)&addr,sizeof(addr))<0) {
        std::cerr<<"bind() failed:"<<strerror(errno)<<std::endl;
        close(server_fd);
        return 1;
    }
    std::cout<<"Bind successful on port 8080."<<std::endl;
    //第三步：listen()-把socket设为监听模式
    //SOMAXCONN=系统允许的最大等待队列长度
    if (listen(server_fd,SOMAXCONN)<0) {
        std::cerr<<"listen() failed:"<<strerror(errno)<<std::endl;
        close(server_fd);
        return 1;
    }
    std::cout<<"Listening on port 8080..."<<std::endl;
    //第四步:accept()--接受客户端连接，进入时间循环
    std::cout<<"Waiting for clients..."<<std::endl;
    LRUCache store;
    while (true) {
        //accept:从全连接队列中取出一个客户端
        struct sockaddr_in client_addr;
        socklen_t client_len=sizeof(client_addr);
        int client_fd=accept(server_fd,(struct sockaddr*)&client_addr,&client_len);
        if (client_fd<0) {
            std::cerr<<"accept() falied:"<<strerror(errno)<<std::endl;
            continue;//单次失败不知名，继续等下一个
        }
        //把客户端IP和端口打印出来;
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET,&client_addr.sin_addr,client_ip,sizeof(client_ip));
        int client_port=ntohs(client_addr.sin_port);
        std::cout<<"Client connected:"<<client_ip<<":"<<client_port<<std::endl;
       // HandleClient(client_fd,store);
        std::thread(HandleClient,client_fd,std::ref(store)).detach();
        //     //第五步：从client_fd中读取请求并处理
        //     Kv_rpc::Buffer buf;
        //     char recv_buf[4096];
        //     while (true) {
        //         //从客户端读取数据
        //         ssize_t n=recv(client_fd,recv_buf,sizeof(recv_buf),0);
        //         if (n<0) {
        //             std::cerr<<"recv():error:"<<strerror(errno)<<std::endl;
        //             break;
        //         }
        //         if (n==0) {
        //             //recv返回0=客户端正常关闭连接(发了Fin)
        //             std::cout<<"Client closed connection"<<std::endl;
        //             break;
        //         }
        //         //把收到的字节写入Buffer(攒流组包）
        //         buf.Write(recv_buf,n);
        //         //循环解码:Buffer里可能有多条完整消息
        //         while (buf.ReadableBytes()>=kHeaderSize) {
        //             //Peek header看payload_length,不消耗数据
        //             Header hdr;
        //             buf.Peek(&hdr,sizeof(Header));
        //             //检查消息是否收全了
        //             size_t total_len=sizeof(Header)+hdr.payload_length+4;//有了四字节的CRC
        //             if (buf.ReadableBytes()<total_len) {
        //                 break;//数据不够，等下次recv
        //             }
        //             //数据完整，正式解码
        //             Message msg=Decode(buf);
        //
        //             //根据消息类型分发处理
        //             std::string response_payload;
        //             switch (msg.header.type) {
        //                 case kMsgPut: {
        //                     auto[key,value]=DecodeKeyValue(msg.payload);
        //                     store.Put(key,value);
        //                     response_payload="OK";
        //                     std::cout<<"PUT key="<<key<<"value="<<value<<std::endl;
        //                     break;
        //                 }
        //                 case kMsgGet: {
        //                     std::string key=DecodeKey(msg.payload);
        //                     auto result=store.Get(key);
        //                     if (result.has_value()) {
        //                         response_payload=*result;
        //
        //                     }else {
        //                         response_payload="NOT_FOUND";
        //
        //                     }
        //                     std::cout<<"GET key="<<key<<"result="<<response_payload<<std::endl;
        //                     break;
        //                 }
        //                 case kMsgDelete: {
        //                     std::string key=DecodeKey(msg.payload);
        //                     bool deleted=store.Delete(key);
        //                     response_payload=deleted?"OK":"NOT_FOUND";
        //                     std::cout<<"DELETE key="<<key<<"deleted="<<deleted<<std::endl;
        //                     break;
        //                 }
        //                     default:
        //                     response_payload="UNKNOWN_TYPE";
        //                     std::cerr<<"Unknown message type:"<<(int)msg.header.type<<std::endl;
        //                     break;
        //             }
        //             //构造响应，编码，发送
        //             Message resp=MakeResponse(msg.header.request_id,response_payload);
        //             Kv_rpc::Buffer send_buf;
        //             Encode(resp,send_buf);
        //             // send 可能只发出部分数据，用循环保证全部发出
        //             // （send_buf 的数据在 vector 中，用 &data[0] 取首地址）
        //             // 注意：我们需要从 vector 中取数据
        //             //send 循环：确保所有字节都发出
        //             size_t sent=0;
        //             size_t total=send_buf.ReadableBytes();
        //             std::vector<char> tmp(total);
        //             send_buf.Peek(tmp.data(),total);
        //             const char* p=tmp.data();
        //             while (sent<total) {
        //                 ssize_t ret=send(client_fd,p+sent,total-sent,0);
        //                 if (ret<0) {
        //                     std::cerr<<"send() error:"<<strerror(errno)<<std::endl;
        //                     break;
        //                 }
        //                 sent+=ret;
        //             }
        //         }
        //     }
        //
        //     close(client_fd);
        //     std::cout<<"Client disconnected."<<std::endl;
        // }

    }
    close(server_fd);
    return 0;
}
    void HandleClient(int client_fd,LRUCache& store) {
        Kv_rpc::Buffer buf;
        char recv_buf[4096];
        while (true) {
            //从客户端读取数据
            ssize_t n=recv(client_fd,recv_buf,sizeof(recv_buf),0);
            if (n<0) {
                std::cerr<<"recv():error:"<<strerror(errno)<<std::endl;
                break;
            }
            if (n==0) {
                //recv返回0=客户端正常关闭连接(发了Fin)
                std::cout<<"Client closed connection"<<std::endl;
                break;
            }
            //把收到的字节写入Buffer(攒流组包）
            buf.Write(recv_buf,n);
            //循环解码:Buffer里可能有多条完整消息
            while (buf.ReadableBytes()>=kHeaderSize) {
                //Peek header看payload_length,不消耗数据
                Header hdr;
                buf.Peek(&hdr,sizeof(Header));
                //检查消息是否收全了
                size_t total_len=sizeof(Header)+hdr.payload_length+4;//有了四字节的CRC
                if (buf.ReadableBytes()<total_len) {
                    break;//数据不够，等下次recv
                }
                //数据完整，正式解码
                Message msg=Decode(buf);

                //根据消息类型分发处理
                std::string response_payload;
                switch (msg.header.type) {
                    case kMsgPut: {
                        auto[key,value]=DecodeKeyValue(msg.payload);
                        store.Put(key,value);
                        response_payload="OK";
                        std::cout<<"PUT key="<<key<<"value="<<value<<std::endl;
                        break;
                    }
                    case kMsgGet: {
                        std::string key=DecodeKey(msg.payload);
                        auto result=store.Get(key);
                        if (result.has_value()) {
                            response_payload=*result;

                        }else {
                            response_payload="NOT_FOUND";

                        }
                        std::cout<<"GET key="<<key<<"result="<<response_payload<<std::endl;
                        break;
                    }
                    case kMsgDelete: {
                        std::string key=DecodeKey(msg.payload);
                        bool deleted=store.Delete(key);
                        response_payload=deleted?"OK":"NOT_FOUND";
                        std::cout<<"DELETE key="<<key<<"deleted="<<deleted<<std::endl;
                        break;
                    }
                    default:
                        response_payload="UNKNOWN_TYPE";
                        std::cerr<<"Unknown message type:"<<(int)msg.header.type<<std::endl;
                        break;
                }
                //构造响应，编码，发送
                Message resp=MakeResponse(msg.header.request_id,response_payload);
                Kv_rpc::Buffer send_buf;
                Encode(resp,send_buf);
                // send 可能只发出部分数据，用循环保证全部发出
                // （send_buf 的数据在 vector 中，用 &data[0] 取首地址）
                // 注意：我们需要从 vector 中取数据
                //send 循环：确保所有字节都发出
                size_t sent=0;
                size_t total=send_buf.ReadableBytes();
                std::vector<char> tmp(total);
                send_buf.Peek(tmp.data(),total);
                const char* p=tmp.data();
                while (sent<total) {
                    ssize_t ret=send(client_fd,p+sent,total-sent,0);
                    if (ret<0) {
                        std::cerr<<"send() error:"<<strerror(errno)<<std::endl;
                        break;
                    }
                    sent+=ret;
                }
            }
        }

        close(client_fd);
        std::cout<<"Client disconnected."<<std::endl;

    }
