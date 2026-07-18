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
#include <atomic>
#include <future>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <unistd.h>

#include "buffer.h"

namespace Kv_rpc {
    class Client {
        int sock;
    public:
        explicit Client():
        sock(-1){};
        //忘了手动调用，对象销毁时自动清除
        ~Client() {
            Disconnect();
        }
        // sock(socket(AF_INET,SOCK_STREAM,0)){};
        // 构造函数里调 socket() 有两个问题：
        // - 万一失败（返回 -1），构造函数没报错，后续全崩
        // - 语义不对——构造对象不等于要连接

        //禁止拷贝
        Client(const Client&)=delete;
        Client& operator=(const Client&)=delete;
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
            running =true;
            recv_thread=std::thread(&Client::RecvLoop,this);

            return true;

        }
        std::future<std::string> AsyncCall(const std::string& payload,uint8_t type) {

            // 知识点：fetch_add(1) 是"取当前值然后加 1"，返回的是旧值。所以第一次调用返回
            // 0，第二次返回 1……+1 让编号从 1 开始（和旧 Call 的 request_id++ 起点一致）。
            //
            // 如果你用 next_id++（operator++），它内部也是 fetch_add(1)，但写法上 fetch_add
            // 显式表达了"这行代码在你的认知里是一次原子自增"——读代码的人一眼就知道这是多线程场景，
            // 不用去查变量是不是 atomic。
            uint32_t id=next_id.fetch_add(1)+1;
//             一个容易掉的坑：get_future() 只能调一次。调完之后 promise 的 future
// 就"被取走了"。所以必须在 promise 搬进登记表之前完成这行——等它进了 map 再想
// .get_future()，只能用迭代器绕路，代码丑一大截。
            std::promise<std::string> prom;
            std::future<std::string> fut=prom.get_future();
            //先登记再发送
 //            "先登记"意味着：不管响应多快回来，甚至在你 send 还没返回之前就到了，recv
 // 线程都能在表里找到你。
            {
                std::lock_guard<std::mutex> lock(pending_mtx);
                pending.emplace(id,std::move(prom));
            }//锁释放
            Message req=MakeRequest(type,id,payload);
            Kv_rpc::Buffer send_buf;
            Encode(req,send_buf);
            size_t total=send_buf.ReadableBytes();
            std::vector<char> tmp(total);
            send_buf.Peek(tmp.data(),total);
            std::lock_guard<std::mutex> lock(send_mtx);
            size_t sent=0;
            const char* p=tmp.data();
            while (sent<total) {
                ssize_t ret=send(sock,p+sent,total-sent,0);
                if (ret<0) {
                    FailOne(id,"send failed");
                    return fut;
                }
                sent+=ret;
            }
            return fut;

        }
        void FailOne(uint32_t id,const std::string& why) {
            std::promise<std::string> prom;
            {
                std::lock_guard<std::mutex> lock(pending_mtx);
                auto it=pending.find(id);
                if (it==pending.end())return;
                prom=std::move(it->second);
                pending.erase(it);
            }
            prom.set_exception(std::make_exception_ptr(std::runtime_error(why)));
        }
        //断线时清空整张登记表，用异常叫醒所有还在等的人
        void FailAll(const std::string& why) {
            std::unordered_map<uint32_t,std::promise<std::string>> victims;
            {
                std::lock_guard<std::mutex> lock(pending_mtx);
                victims.swap(pending);//整张表搬出来.锁外慢慢处理
            }
            for (auto&kv:victims) {
                kv.second.set_exception(
                    std::make_exception_ptr(std::runtime_error(why)));
            }

        }
        std::string Call(const std::string& payload,uint8_t type) {
          try {
              return AsyncCall(payload,type).get();
          }catch (std::exception& e) {
              std::cerr<<"Call failed:"<<e.what()<<std::endl;
              return "";
          }
        }
        void Disconnect() {
            if (sock<0)return;//已经断过了
            running=false;//告诉RecvLoop下班
            // ② 【关键】shutdown 而不是直接 close！
            // 直接 close 有两个问题：
            //   - recv 线程可能正阻塞在 recv() 里，close 不一定能叫醒它
            //   - 更危险的：close 后 fd 号可能被另一个线程新建的 socket 复用，
            //     join 期间 recv 线程读到的字节根本不是这个连接的，数据乱套
            // shutdown(SHUT_RDWR) 发 FIN，让阻塞中的 recv 立刻返回 0，线程自然退出
            shutdown(sock,SHUT_RDWR);
            if (recv_thread.joinable()) {
                //等它醒过来发现自己该下班了
                recv_thread.join();
            }
            close(sock);
            sock=-1;
            //兜底清场
            FailAll("connection closed");
            std::cout<<"Disconnected."<<std::endl;
        }
    private:
        std::atomic<uint32_t> next_id{0};//发号器
        std::atomic<bool> running{false};//recv线程的下班开关
        std::mutex pending_mtx;//保护登记表
        std::unordered_map<uint32_t,std::promise<std::string>> pending;//登记表:id->等待着
        std::mutex send_mtx;//发送互斥
        std::thread recv_thread;//专职收货员
        void RecvLoop() {

            Buffer recv_buf;
            char tmp[4096];
            while (running) {
                ssize_t n=recv(sock,tmp,sizeof(tmp),0);
                if (n<=0) {
                    // running==true 说明是意外断线（不是 Disconnect 触发的
                    //shutdown），才打印错误
                    if (running) {
                        std::cerr<<"recv() error or connection closed"<<std::endl;
                    }
                    break;
                }
                recv_buf.Write(tmp,n);
                try {
                    while(recv_buf.ReadableBytes()>=kHeaderSize) {
                        Header hdr;
                        recv_buf.Peek(&hdr,sizeof(Header));
                        size_t total_len=sizeof(Header)+hdr.payload_length+4;
                        //够了去收数据
                        if (recv_buf.ReadableBytes()<total_len) {
                            break;
                        }
                        Message resp=Decode(recv_buf);
                        Dispatch(resp);
                    }
                }catch (const std::exception& e) {
                    std::cerr<<"RecvLoop decode error:"<<e.what()<<std::endl;
                    break;
                }

            }
            FailAll("connection lost");

        }
        void Dispatch(Message& resp) {
            std::promise<std::string> prom;
            {
                std::lock_guard<std::mutex> lock(pending_mtx);
                auto it=pending.find(resp.header.request_id);
                if (it==pending.end()) {
                    std::cerr<<"response with unkonwn request_id="<<resp.header.request_id<<std::endl;
                    return;
                }
                prom=std::move(it->second);
                pending.erase(it);
            }
            // 解锁后才 set_value：唤醒等待者的过程不需要占着登记表
            prom.set_value(std::move(resp.payload));
        }
    };


}
#endif //KV_RPC_RPC_CLIENT_H
