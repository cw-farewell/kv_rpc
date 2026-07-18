//
// Created by cw on 2026/7/18.
//

  #include "common/rpc_client.h"
  #include "common/codec.h"
  #include <iostream>
  #include <thread>
  #include <vector>
  #include <chrono>
  #include <atomic>
  #include <cassert>

  // ─── 小工具：计时器 ───
  class Timer {
      using clock = std::chrono::steady_clock;
      clock::time_point start_ = clock::now();
  public:
      // 返回从构造到现在的毫秒数
      double elapsed_ms() const {
          auto dur = clock::now() - start_;
          return std::chrono::duration<double, std::milli>(dur).count();
      }
  };

  // ─── 测试1：异步接口基本正确性 ───
  void test_async_correctness(Kv_rpc::Client& client) {
      std::cout << "\n=== Test 1: AsyncCall Correctness ===" << std::endl;

      // PUT
      auto f1 = client.AsyncCall(EncodeKeyValue("name", "zhangsan"), kMsgPut);
      std::string r1 = f1.get();
      std::cout << "PUT name=zhangsan  => " << r1 << std::endl;
      assert(r1 == "OK");

      // GET
      auto f2 = client.AsyncCall(EncodeKey("name"), kMsgGet);
      std::string r2 = f2.get();
      std::cout << "GET name           => " << r2 << std::endl;
      assert(r2 == "zhangsan");

      // DELETE
      auto f3 = client.AsyncCall(EncodeKey("name"), kMsgDelete);
      std::string r3 = f3.get();
      std::cout << "DELETE name        => " << r3 << std::endl;
      assert(r3 == "OK");

      // GET after delete
      auto f4 = client.AsyncCall(EncodeKey("name"), kMsgGet);
      std::string r4 = f4.get();
      std::cout << "GET name (deleted) => " << r4 << std::endl;
      assert(r4 == "NOT_FOUND");

      std::cout << "✓ Test 1 PASSED" << std::endl;
  }

  // ─── 测试2：多线程共享一个 Client ───
  void test_concurrent(Kv_rpc::Client& client) {
      std::cout << "\n=== Test 2: Concurrent Access (4 threads × 250 ops) ===" <<
  std::endl;

      const int kThreads = 4;
      const int kOpsPerThread = 250;
      std::atomic<int> success{0};
      std::atomic<int> failure{0};
      std::vector<std::thread> threads;

      for (int t = 0; t < kThreads; ++t) {
          threads.emplace_back([&, t]() {
              for (int i = 0; i < kOpsPerThread; ++i) {
                  try {
                      // 每个线程用自己的 key 前缀，避免互相覆盖导致的断言失败
                      std::string key = "conc_t" + std::to_string(t) + "_k" +
  std::to_string(i);
                      std::string value = "val_" + std::to_string(i);

                      auto f = client.AsyncCall(EncodeKeyValue(key, value), kMsgPut);
                      std::string r = f.get();
                      if (r == "OK") {
                          success++;
                      } else {
                          failure++;
                      }
                  } catch (const std::exception& e) {
                      std::cerr << "Thread " << t << " error: " << e.what() <<
  std::endl;
                      failure++;
                  }
              }
          });
      }

      for (auto& th : threads) th.join();

      std::cout << "Success: " << success << ", Failure: " << failure << std::endl;
      assert(failure == 0);
      assert(success == kThreads * kOpsPerThread);
      std::cout << "✓ Test 2 PASSED" << std::endl;
  }

  // ─── 测试3：同步 vs 流水线 性能对比 ───
  void test_benchmark(Kv_rpc::Client& client) {
      std::cout << "\n=== Test 3: Sync vs Pipeline Benchmark ===" << std::endl;
      const int kN = 2000;

      // ── 3a：同步 Call（串行：发一个→等→发下一个）──
      std::cout << "Running " << kN << " synchronous Calls..." << std::endl;
      {
          Timer t;
          for (int i = 0; i < kN; ++i) {
              std::string key = "bench_k" + std::to_string(i);
              std::string value = "bench_v" + std::to_string(i);
              client.Call(EncodeKeyValue(key, value), kMsgPut);
          }
          double ms = t.elapsed_ms();
          double qps = kN / (ms / 1000.0);
          std::cout << "  Sync:   " << ms << " ms,  QPS = " << (int)qps << std::endl;
      }

      // ── 3b：AsyncCall 流水线（全发出去 → 统一收）──
      std::cout << "Running " << kN << " pipelined AsyncCalls..." << std::endl;
      {
          Timer t;
          std::vector<std::future<std::string>> futures;
          futures.reserve(kN);

          // 全部扔进管道，不做任何等待
          for (int i = 0; i < kN; ++i) {
              std::string key = "bench2_k" + std::to_string(i);
              std::string value = "bench2_v" + std::to_string(i);
              futures.push_back(
                  client.AsyncCall(EncodeKeyValue(key, value), kMsgPut));
          }

          // 现在统一等结果
          int ok = 0, fail = 0;
          for (auto& f : futures) {
              try {
                  if (f.get() == "OK") ok++;
                  else fail++;
              } catch (...) {
                  fail++;
              }
          }

          double ms = t.elapsed_ms();
          double qps = kN / (ms / 1000.0);
          std::cout << "  Async:  " << ms << " ms,  QPS = " << (int)qps
                    << "  (ok=" << ok << " fail=" << fail << ")" << std::endl;
      }

      std::cout << "✓ Test 3 DONE — check QPS ratio above" << std::endl;
  }

  // ─── main ───
  int main() {
      Kv_rpc::Client client;
      if (!client.Connect("127.0.0.1", 8080)) {
          std::cerr << "Failed to connect. Is the server running?" << std::endl;
          return 1;
      }

      test_async_correctness(client);
      test_concurrent(client);
      test_benchmark(client);

      client.Disconnect();
      std::cout << "\n=== All tests done ===" << std::endl;
      return 0;
  }