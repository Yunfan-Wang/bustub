#include <atomic>
#include <thread>

#include "../txn/txn_common.h"

namespace bustub {

TEST(P4Concurrent, write2) {
  BusTubInstance db;
  Execute(db, "CREATE TABLE items(a int)");
  Execute(db, "INSERT INTO items VALUES (0)");
  std::atomic<int> ready{0};
  std::atomic<int> success{0};
  auto write = [&]() {
    auto *txn = db.txn_manager_->Begin();
    ready++;
    while (ready.load() < 2) {
      std::this_thread::yield();
    }
    StringVectorWriter out;
    if (db.ExecuteSqlTxn("UPDATE items SET a = a + 1", out, txn)) {
      if (db.txn_manager_->Commit(txn)) {
        success++;
      }
    } else {
      db.txn_manager_->Abort(txn);
    }
  };
  std::thread first(write);
  std::thread second(write);
  first.join();
  second.join();
  EXPECT_EQ(1, success.load());
  auto *reader = db.txn_manager_->Begin();
  WithTxn(reader, QueryShowResult(db, _var, _txn, "SELECT * FROM items", IntResult{{1}}));
}

TEST(P4Concurrent, abort8) {
  BusTubInstance db;
  Execute(db, "CREATE TABLE items(a int, b int)");
  Execute(db, "INSERT INTO items VALUES (0, 0), (1, 0), (2, 0), (3, 0), (4, 0), (5, 0), (6, 0), (7, 0)");
  std::vector<Transaction *> txns;
  for (int i = 0; i < 8; i++) {
    auto *txn = db.txn_manager_->Begin();
    StringVectorWriter out;
    ASSERT_TRUE(db.ExecuteSqlTxn("UPDATE items SET b = 1 WHERE a = " + std::to_string(i), out, txn));
    txns.push_back(txn);
  }
  std::atomic<int> ready{0};
  std::vector<std::thread> threads;
  for (auto *txn : txns) {
    threads.emplace_back([&, txn]() {
      ready++;
      while (ready.load() < 8) {
        std::this_thread::yield();
      }
      db.txn_manager_->Abort(txn);
    });
  }
  for (auto &thread : threads) {
    thread.join();
  }
  for (auto *txn : txns) {
    EXPECT_EQ(TransactionState::ABORTED, txn->GetTransactionState());
  }
  auto *reader = db.txn_manager_->Begin();
  WithTxn(reader,
          QueryShowResult(db, _var, _txn, "SELECT b FROM items", IntResult{{0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}}));
  EXPECT_EQ(reader->GetReadTs(), db.txn_manager_->GetWatermark());
}

}  // namespace bustub
