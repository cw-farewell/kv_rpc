  #include "common/rpc_client.h"
#include "common/codec.h"
#include <iostream>

int main() {
    Kv_rpc::Client client;

    if (!client.Connect("127.0.0.1", 8080)) {
        return 1;
    }

    // PUT
    client.Call(EncodeKeyValue("name", "zhangsan"), kMsgPut);
    std::cout << "PUT name=zhangsan" << std::endl;

    // GET
    std::string result = client.Call(EncodeKey("name"), kMsgGet);
    std::cout << "GET name => " << result << std::endl;

    // DELETE
    client.Call(EncodeKey("name"), kMsgDelete);
    std::cout << "DELETE name" << std::endl;

    // GET again — should be NOT_FOUND
    result = client.Call(EncodeKey("name"), kMsgGet);
    std::cout << "GET name => " << result << std::endl;

    client.Disconnect();
    return 0;
}