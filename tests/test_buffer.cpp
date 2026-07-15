//
// Created by cw on 2026/7/7.
//
#include "common/buffer.h"
#include <cassert>
#include <iostream>

#include "../include/common/buffer.h"

int main() {
    Kv_rpc::Buffer buf;
    //测试一:写入和读取
    buf.Write("hello",5);
    assert(buf.ReadableBytes()==5);
    char results[6]={};
    buf.Read(results,5);
    assert(std::string(results)=="hello");
    assert(buf.ReadableBytes()==0);
    std::cout<<"Buffer tests passed!"<<std::endl;
    return 0;
}
