//
// Created by cw on 2026/7/15.
//
#ifndef KV_RPC_RPC_CLIENT_H
#define KV_RPC_RPC_CLIENT_H
#include<sys/socket.h>
#include<iostream>
#include<cstring>
#include "common/codec.h"
#include "common/message.h"
#include "common/buffer.h"
#include <netinet/in.h>
#include <arpa/inet.h>


namespace Kv_rpc {
    class Client {
        uint32_t request_id;//和codec.h中匹配
        int sock;
    public:
        explicit Client():
        request_id(0),
        sock(-1){};
        // sock(socket(AF_INET,SOCK_STREAM,0)){};
        // 构造函数里调 socket() 有两个问题：
        // - 万一失败（返回 -1），构造函数没报错，后续全崩
        // - 语义不对——构造对象不等于要连接

        bool Connect(const std::string& ip,int port) {
            sock=socket(AF_INET,SOCK_STREAM,0);
            if (sock<0) {
                std::cerr<<"socket() failed:"<<strerror(errno)<<std::endl;

                return false;
            }
            struct sockaddr_in server_addr;
            server_addr.sin_family=AF_INET;
            server_addr.sin_port=htons(port);
            if (inet_pton(AF_INET,ip.c_str(),&server_addr.sin_addr)<=0) {
                std::cerr<<"inet_pton() failed"<<std::endl;
                Disconnect();
                return false;
            }
            if (connect(sock,(struct sockaddr*)&server_addr,sizeof(server_addr))<0) {
                std::cerr<<"connect() failed:"<<strerror(errno)<<std::endl;
                Disconnect();
                return false;
            }
            std::cout<<"connected to server."<<std::endl;
            return true;

        }
        std::string Call(const std::string& payload,uint8_t type) {
            //1.生成request_id
            request_id++;
            //2.构造请求消息
            Message req=MakeRequest(type,request_id,payload);
            //3.编码到send_buf
            Kv_rpc::Buffer   send_buf;
            Encode(req,send_buf);
            //4.发送send_buf
            size_t sent=0;
            size_t total=send_buf.ReadableBytes();
            std::vector<char> send_tmp(total);
            send_buf.Peek(send_tmp.data(),total);
            const char* p=send_tmp.data();
            while (sent<total) {
                ssize_t ret=send(sock,p+sent,total-sent,0);
                if (ret<0) {
                    std::cerr<<"send error()"<<strerror(errno)<<std::endl;
                    Disconnect();
                    return "";
                }
                sent+=ret;
            }

            //5.接收响应(recv->Buffer->Peek header->收完整),循环接收响应
            Kv_rpc::Buffer recv_buf;
            char tmp[4096];
            while (true) {
                //6.解码.校验request_id,返回payload
                if(recv_buf.ReadableBytes()>=kHeaderSize) {
                    Header hdr;
                    recv_buf.Peek(&hdr,sizeof(Header));
                    size_t total_len=sizeof(Header)+hdr.payload_length+4;
                    //够了去收数据
                    if (recv_buf.ReadableBytes()>=total_len) {
                        break;
                    }
                }
                ssize_t n=recv(sock,tmp,sizeof(tmp),0);
                if (n<=0) {
                    std::cerr<<"recv() error or connection closed"<<std::endl;
                    Disconnect();
                    return "";
                }
                recv_buf.Write(tmp,n);
            }
            Message resp=Decode(recv_buf);
            if (resp.header.request_id!=request_id) {
                std::cerr<<"接收id不匹配"<<std::endl;
            }
            return resp.payload;
        }
        void Disconnect() {
            request_id=0;
            close(sock);
            std::cout<<"Done."<<std::endl;
        }
    };
}
#endif //KV_RPC_RPC_CLIENT_H
