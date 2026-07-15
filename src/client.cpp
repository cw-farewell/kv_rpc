//
// Created by cw on 2026/7/10.
//
#include<sys/socket.h>
#include<netinet/in.h>
#include<arpa/inet.h>
#include<unistd.h>
#include<iostream>
#include<cstring>


#include "../include/common/buffer.h"
#include "common/buffer.h"
#include "common/codec.h"
#include "common/message.h"

int main() {
    //1.创建socket
    int sock=socket(AF_INET,SOCK_STREAM,0);
    if (sock<0) {
        std::cerr<<"socket() failed:"<<strerror(errno)<<std::endl;
        return 1;
    }
    //2.connect---主动连接服务器
    struct sockaddr_in server_addr;
    server_addr.sin_family=AF_INET;
    server_addr.sin_port=htons(8080);
    //127.0.0.1=本机回环地址，测试使用这个
    if (inet_pton(AF_INET,"127.0.0.1",&server_addr.sin_addr)<=0) {
        std::cerr<<"inet_pton() failed"<<std::endl;
        close(sock);
        return 1;
    }
    if (connect(sock,(struct sockaddr*)&server_addr,sizeof(server_addr))<0) {
        std::cerr<<"connect() failed:"<<strerror(errno)<<std::endl;
        close(sock);
        return 1;
    }
    std::cout<<"Connected to server."<<std::endl;

    //3.发送请求PUT
    {
        std::string payload =EncodeKeyValue("name","zhangsan");
        Message req=MakeRequest(kMsgPut,1,payload);
        Kv_rpc::Buffer send_buf;
        Encode(req,send_buf);
        size_t sent=0;
        size_t total=send_buf.ReadableBytes();
        std::vector<char> tmp(total);
        send_buf.Peek(tmp.data(),total);
        const char* p=tmp.data();
        while (sent<total) {
            ssize_t ret=send(sock,p+sent,total-sent,0);
            if (ret<0) {
                std::cerr<<"send error()"<<strerror(errno)<<std::endl;
                close(sock);
                return 1;
            }
            sent+=ret;
        }
        std::cout<<"sent PUT name=zhangsan"<<std::endl;

    }
    //4.接受响应
    Kv_rpc::Buffer recv_buf;
    char tmp[4096];
    {
        ssize_t n=recv(sock,tmp,sizeof(tmp),0);
        if (n<=0) {
            std::cerr<<"recv() error or connection closed"<<std::endl;
            close(sock);
            return 1;
        }
        recv_buf.Write(tmp,n);
    }
    //5.解码响应并打印
    while (recv_buf.ReadableBytes()>=kHeaderSize) {
        Header hdr;
        recv_buf.Peek(&hdr,sizeof(Header));
        size_t total_len=sizeof(Header)+hdr.payload_length+4;
        if (recv_buf.ReadableBytes()<total_len) {
            break;
        }
        Message resp=Decode(recv_buf);
        std::cout<<"Response:request_id="<<resp.header.request_id<<"payload="<<resp.payload<<std::endl;

    }
    close(sock);
    std::cout<<"Done."<<std::endl;
    return 0;
}