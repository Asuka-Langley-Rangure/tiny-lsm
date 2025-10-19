#include "../../include/skiplist/skiplist.h"
#include <cstdint>
#include <iostream>
#include <spdlog/spdlog.h>
#include <stdexcept>
#include <tuple>
#include <utility>

namespace tiny_lsm {

// ************************ SkipListIterator ************************
BaseIterator &SkipListIterator::operator++() {
  // TODO: Lab1.2 任务：实现SkipListIterator的++操作符
  printf("SkipListIterator--operator++()\n");
  return *this;
}

bool SkipListIterator::operator==(const BaseIterator &other) const {
  // TODO: Lab1.2 任务：实现SkipListIterator的==操作符
  return true;
}

bool SkipListIterator::operator!=(const BaseIterator &other) const {
  // TODO: Lab1.2 任务：实现SkipListIterator的!=操作符
  return true;
}

SkipListIterator::value_type SkipListIterator::operator*() const {
  // TODO: Lab1.2 任务：实现SkipListIterator的*操作符
  return {"", ""};
}

IteratorType SkipListIterator::get_type() const {
  // TODO: Lab1.2 任务：实现SkipListIterator的get_type
  // ? 主要是为了熟悉基类的定义和继承关系
  return IteratorType::Undefined;
}

bool SkipListIterator::is_valid() const {
  return current && !current->key_.empty();
}
bool SkipListIterator::is_end() const { return current == nullptr; }

std::string SkipListIterator::get_key() const { return current->key_; }
std::string SkipListIterator::get_value() const { return current->value_; }
uint64_t SkipListIterator::get_tranc_id() const { return current->tranc_id_; }

// ************************ SkipList ************************
// 构造函数
SkipList::SkipList(int max_lvl) : max_level(max_lvl), current_level(1) {
  head = std::make_shared<SkipListNode>("", "", max_level, 0);
  dis_01 = std::uniform_int_distribution<>(0, 1);
  dis_level = std::uniform_int_distribution<>(0, (1 << max_lvl) - 1);
  gen = std::mt19937(std::random_device()());
}

int SkipList::random_level() {
  // ? 通过"抛硬币"的方式随机生成层数：
  // ? - 每次有50%的概率增加一层
  // ? - 确保层数分布为：第1层100%，第2层50%，第3层25%，以此类推
  // ? - 层数范围限制在[1, max_level]之间，避免浪费内存
  // TODO: Lab1.1 任务：插入时随机为这一次操作确定其最高连接的链表层数
  int level = 1;
  while(dis_01(gen) == 1 && level < max_level) {
    level++;
  }
  return level;
}

// 插入或更新键值对
void SkipList::put(const std::string &key, const std::string &value,
                   uint64_t tranc_id) {
  spdlog::trace("SkipList--put({}, {}, {})", key, value, tranc_id);

  // TODO: Lab1.1  任务：实现插入或更新键值对
  // ? Hint: 你需要保证不同`Level`的步长从底层到高层逐渐增加
  // ? 你可能需要使用到`random_level`函数以确定层数, 其注释中为你提供一种思路
  // ? tranc_id 为事务id, 现在你不需要关注它, 直接将其传递到 SkipListNode 的构造函数中即可
  std::vector<std::shared_ptr<SkipListNode>> update(max_level);
  auto x = head;
  //1. 找到我需要插入的节点在每一层的前驱节点
  for(int i = current_level - 1; i >= 0; i --){
    while(x -> forward_[i] != nullptr && x->forward_[i]->key_ < key){
      x = x->forward_[i];
    }
    spdlog::trace("SkipList--put({}, {}, {}), level{} needs updating", key,
                  value, tranc_id, i);
    update[i] = x;
  }
  //2. 检查我插入的节点的值是否已经存在,如果已存在，那就直接覆盖
  if(x->forward_[0] != nullptr && x->forward_[0]->key_ == key) {
    x->forward_[0]->value_ = value;
    x->forward_[0]->tranc_id_ = tranc_id;
    return;
  }
  //3. 创建新节点
  int level = std::max(random_level(), current_level);
  auto new_node = std::make_shared<SkipListNode>(key, value, level, tranc_id);

  //4.插入到各层中
  for(int i = 0; i < level; i ++){
    new_node -> forward_[i] = update[i] -> forward_[i];
    update[i] ->forward_[i] = new_node;

    //同时更新backword
    if(new_node->forward_[i] != nullptr){
      new_node->forward_[i]->backward_[i] = new_node;
    }
    new_node->backward_[i] = update[i];
  }

  //更新当前最大层数
  if(level > current_level){
    current_level = level;
  }
}

// 查找键值对
SkipListIterator SkipList::get(const std::string &key, uint64_t tranc_id) {
  // spdlog::trace("SkipList--get({}) called", key);
  // ? 你可以参照上面的注释完成日志输出以便于调试
  // ? 日志为输出到你执行二进制所在目录下的log文件夹

  // TODO: Lab1.1 任务：实现查找键值对,
  // TODO: 并且你后续需要额外实现SkipListIterator中的TODO部分(Lab1.2)
  auto x = head;
  for(int i = current_level - 1; i>=0; i--){
    while(x->forward_[i] != nullptr && x->forward_[i]->key_ < key){
      x = x->forward_[i];
    }
  }
  auto target = x->forward_[0];
  if(target && target->key_ == key){
    return SkipListIterator(target);
  }
  return SkipListIterator{};
}

// 删除键值对
// ! 这里的 remove 是跳表本身真实的 remove,  lsm 应该使用 put 空值表示删除,
// ! 这里只是为了实现完整的 SkipList 不会真正被上层调用
void SkipList::remove(const std::string &key) {
  // TODO: Lab1.1 任务：实现删除键值对
  //1. 找到我需要删除的节点在每一层的位置
  // auto x = head;
  // for(int i = current_level - 1; i >= 0; i --){
  //   while(x -> forward_[i] != nullptr && x->forward_[i]->key_ <= key){
  //     x = x->forward_[i];
  //     if(x->key_ == key) break;
  //   }
  // }
  // int n = x->forward_.size();
  // for(int i = 0; i < n; i ++){
  //   if(x->forward_[i]!= nullptr){
  //     x->forward_[i]->backward_[i] = x->backward_[i];
      
  //   }
  //   auto tmp = x->backward_[i].lock();
  //   tmp->forward_[i] = x->forward_[i];
  // }
  // return ;我直接使用forward和backward数组来进行删除操作，但会有安全问题
  // 1. 准备 update 数组
    std::vector<std::shared_ptr<SkipListNode>> update(max_level);
    auto x = head;

    // 2. 查找各层前驱
    for (int i = current_level - 1; i >= 0; i--) {
        while (x->forward_[i] != nullptr && x->forward_[i]->key_ < key) {
            x = x->forward_[i];
        }
        update[i] = x;
    }

    // 3. 检查目标节点是否存在（在 Level 0）
    x = update[0]->forward_[0];// 此时 x 是 Level 0 中最后一个小于 key 的节点，如果他后面的节点不是目标节点，说明目标节点根本不在此表中
    if (x == nullptr || x->key_ != key) {
        // key 不存在，直接返回
        return;
    }

    // 4. 获取要删除节点的层数
    int level = x->forward_.size(); // 或你存储的 level 成员

    // 5. 从第 0 层到 level-1 层，断开连接
    for (int i = 0; i < level; i++) {
        // 更新前驱的 forward
        update[i]->forward_[i] = x->forward_[i];

        // 更新后继的 backward（如果存在）
        if (x->forward_[i] != nullptr) {
            x->forward_[i]->backward_[i] = update[i];
        }
        // 注意：x 的 backward 不需要更新，因为 x 即将被销毁
    }
    // 6. 更新 current_level（可选，但推荐）
    while (current_level > 1 && head->forward_[current_level - 1] == nullptr) {
        current_level--;
    }
}

// 刷盘时可以直接遍历最底层链表
std::vector<std::tuple<std::string, std::string, uint64_t>> SkipList::flush() {
  // std::shared_lock<std::shared_mutex> slock(rw_mutex);
  spdlog::debug("SkipList--flush(): Starting to flush skiplist data");

  std::vector<std::tuple<std::string, std::string, uint64_t>> data;
  auto node = head->forward_[0];
  while (node) {
    data.emplace_back(node->key_, node->value_, node->tranc_id_);
    node = node->forward_[0];
  }

  spdlog::debug("SkipList--flush(): Flushed {} entries", data.size());

  return data;
}

size_t SkipList::get_size() {
  // std::shared_lock<std::shared_mutex> slock(rw_mutex);
  return size_bytes;
}

// 清空跳表，释放内存
void SkipList::clear() {
  // std::unique_lock<std::shared_mutex> lock(rw_mutex);
  head = std::make_shared<SkipListNode>("", "", max_level, 0);
  size_bytes = 0;
}

SkipListIterator SkipList::begin() {
  // return SkipListIterator(head->forward[0], rw_mutex);
  return SkipListIterator(head->forward_[0]);
}

SkipListIterator SkipList::end() {
  return SkipListIterator(); // 使用空构造函数
}

// 找到前缀的起始位置
// 返回第一个前缀匹配或者大于前缀的迭代器
SkipListIterator SkipList::begin_preffix(const std::string &preffix) {
  // TODO: Lab1.3 任务：实现前缀查询的起始位置
  return SkipListIterator{};
}

// 找到前缀的终结位置
SkipListIterator SkipList::end_preffix(const std::string &prefix) {
  // TODO: Lab1.3 任务：实现前缀查询的终结位置
  return SkipListIterator{};
}

// ? 这里单调谓词的含义是, 整个数据库只会有一段连续区间满足此谓词
// ? 例如之前特化的前缀查询，以及后续可能的范围查询，都可以转化为谓词查询
// ? 返回第一个满足谓词的位置和最后一个满足谓词的迭代器
// ? 如果不存在, 范围nullptr
// ? 谓词作用于key, 且保证满足谓词的结果只在一段连续的区间内, 例如前缀匹配的谓词
// ? predicate返回值:
// ?   0: 满足谓词
// ?   >0: 不满足谓词, 需要向右移动
// ?   <0: 不满足谓词, 需要向左移动
// ! Skiplist 中的谓词查询不会进行事务id的判断, 需要上层自己进行判断
std::optional<std::pair<SkipListIterator, SkipListIterator>>
SkipList::iters_monotony_predicate(
    std::function<int(const std::string &)> predicate) {
  // TODO: Lab1.3 任务：实现谓词查询的起始位置
  return std::nullopt;
}

// ? 打印跳表, 你可以在出错时调用此函数进行调试
void SkipList::print_skiplist() {
  for (int level = 0; level < current_level; level++) {
    std::cout << "Level " << level << ": ";
    auto current = head->forward_[level];
    while (current) {
      std::cout << current->key_;
      current = current->forward_[level];
      if (current) {
        std::cout << " -> ";
      }
    }
    std::cout << std::endl;
  }
  std::cout << std::endl;
}
} // namespace tiny_lsm