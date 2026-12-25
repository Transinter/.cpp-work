#ifndef LIBRARY_H
#define LIBRARY_H

#include <string>
#include <vector>

#include "item.h"

// ============================================================
// 物品库：负责"数据处理"——增删改查，以及和文件打交道。
// 菜单在 main.cpp，分类算法在 tree.cpp，三者分开。
// ============================================================
class ItemLibrary {
public:
    // 从文件读取物品库。
    // 文件不存在时，自动用内置示例物品库初始化并写出文件。
    void load(const std::string& path);

    // 只读取、不做内置回退。文件打不开时返回 false，物品库保持原样。
    // 用于读"最终测试数据"——测试数据不该被内置数据顶替。
    bool loadStrict(const std::string& path);

    // 把物品库写回文件。成功返回 true。
    bool save(const std::string& path) const;

    // 增：名称重复时拒绝添加，返回 false
    bool add(const Item& item);
    // 删：按名称删除，找不到返回 false
    bool remove(const std::string& name);
    // 改：按名称覆盖已有物品，找不到返回 false
    bool update(const Item& item);
    // 查：按名称精确查找，找不到返回 nullptr
    const Item* find(const std::string& name) const;

    const std::vector<Item>& items() const;
    size_t size() const;
    bool empty() const;

private:
    std::vector<Item> items_;   // 物品库用 vector 存放
};

#endif
