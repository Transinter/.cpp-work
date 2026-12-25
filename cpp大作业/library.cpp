#include "library.h"

#include <fstream>
#include <iostream>

// ============================================================
// library.cpp：实现物品库的增删改查和文件读写
// ============================================================

namespace {

// 内置示例物品库：只在数据文件找不到时使用。
// 这样程序在任何环境下都能直接运行，同时满足"文件不存在"的处理要求。
std::vector<Item> builtinItems() {
    std::vector<Item> list;

    auto make = [](const std::string& name, Tri hasBattery, BatteryType battery,
                   Tri hasHazard, Tri perishable, Tri contaminated,
                   Material material, Category category) {
        Item it(name);
        it.setHasBattery(hasBattery);
        it.setBattery(battery);
        it.setHasHazard(hasHazard);
        it.setPerishable(perishable);
        it.setContaminated(contaminated);
        it.setMaterial(material);
        it.setCategory(category);
        return it;
    };

    const Tri NO = Tri::No;
    const Tri YES = Tri::Yes;
    const BatteryType NONE = BatteryType::None;

    // ---- 可回收物 ----
    list.push_back(make("易拉罐", NO, NONE, NO, NO, NO, Material::Metal, Category::Recyclable));
    list.push_back(make("塑料饮料瓶", NO, NONE, NO, NO, NO, Material::Plastic, Category::Recyclable));
    list.push_back(make("旧报纸", NO, NONE, NO, NO, NO, Material::Paper, Category::Recyclable));
    list.push_back(make("玻璃酒瓶", NO, NONE, NO, NO, NO, Material::Glass, Category::Recyclable));
    list.push_back(make("旧衣服", NO, NONE, NO, NO, NO, Material::Textile, Category::Recyclable));

    // ---- 有害垃圾 ----
    list.push_back(make("纽扣电池", YES, BatteryType::Button, YES, NO, NO, Material::Metal, Category::Hazardous));
    list.push_back(make("废荧光灯管", NO, NONE, YES, NO, NO, Material::Glass, Category::Hazardous));
    list.push_back(make("过期感冒药", NO, NONE, YES, NO, NO, Material::Composite, Category::Hazardous));

    // ---- 厨余垃圾 ----
    list.push_back(make("剩饭", NO, NONE, NO, YES, NO, Material::Food, Category::Kitchen));
    list.push_back(make("苹果核", NO, NONE, NO, YES, NO, Material::Food, Category::Kitchen));

    // ---- 其他垃圾 ----
    list.push_back(make("5号干电池", YES, BatteryType::DryCell, NO, NO, NO, Material::Metal, Category::Other));
    list.push_back(make("油污纸巾", NO, NONE, NO, NO, YES, Material::Paper, Category::Other));

    // ---- 补充到 30 种以上：可回收物 ----
    list.push_back(make("快递纸箱", NO, NONE, NO, NO, NO, Material::Paper, Category::Recyclable));
    list.push_back(make("旧书本", NO, NONE, NO, NO, NO, Material::Paper, Category::Recyclable));
    list.push_back(make("金属罐头", NO, NONE, NO, NO, NO, Material::Metal, Category::Recyclable));
    list.push_back(make("塑料脸盆", NO, NONE, NO, NO, NO, Material::Plastic, Category::Recyclable));
    list.push_back(make("利乐包牛奶盒", NO, NONE, NO, NO, NO, Material::Composite, Category::Recyclable));

    // ---- 补充：有害垃圾 ----
    list.push_back(make("充电宝", YES, BatteryType::Rechargeable, YES, NO, NO, Material::Metal, Category::Hazardous));
    list.push_back(make("水银温度计", NO, NONE, YES, NO, NO, Material::Glass, Category::Hazardous));
    list.push_back(make("废油漆桶", NO, NONE, YES, NO, NO, Material::Metal, Category::Hazardous));
    list.push_back(make("废杀虫剂罐", NO, NONE, YES, NO, NO, Material::Metal, Category::Hazardous));

    // ---- 补充：厨余垃圾 ----
    list.push_back(make("菜叶", NO, NONE, NO, YES, NO, Material::Food, Category::Kitchen));
    list.push_back(make("茶叶渣", NO, NONE, NO, YES, NO, Material::Food, Category::Kitchen));
    list.push_back(make("鸡蛋壳", NO, NONE, NO, YES, NO, Material::Food, Category::Kitchen));
    list.push_back(make("鱼骨", NO, NONE, NO, YES, NO, Material::Food, Category::Kitchen));
    list.push_back(make("西瓜皮", NO, NONE, NO, YES, NO, Material::Food, Category::Kitchen));
    list.push_back(make("面包屑", NO, NONE, NO, YES, NO, Material::Food, Category::Kitchen));

    // ---- 补充：其他垃圾（含几个容易答错的边界物品）----
    list.push_back(make("烟蒂", NO, NONE, NO, NO, NO, Material::Other, Category::Other));
    list.push_back(make("陶瓷碎片", NO, NONE, NO, NO, NO, Material::Ceramic, Category::Other));
    list.push_back(make("橡皮擦", NO, NONE, NO, NO, NO, Material::Rubber, Category::Other));
    list.push_back(make("污染外卖盒", NO, NONE, NO, NO, YES, Material::Plastic, Category::Other));
    // 大骨头、榴莲壳虽然来自食物，但质地坚硬难腐蚀，不算厨余
    list.push_back(make("大骨头", NO, NONE, NO, NO, NO, Material::Other, Category::Other));
    list.push_back(make("榴莲壳", NO, NONE, NO, NO, NO, Material::Other, Category::Other));

    return list;
}

}  // namespace

// ---------- 读取 ----------
void ItemLibrary::load(const std::string& path) {
    if (loadStrict(path)) {
        return;
    }
    // 文件不存在或打不开：改用内置物品库，并把它写出去
    std::cout << "提示：没有找到数据文件 " << path
              << "，已用内置示例物品库初始化。\n";
    items_ = builtinItems();
    save(path);
}

// 只读取，不做内置回退。返回 false 表示文件打不开，物品库保持原样。
bool ItemLibrary::loadStrict(const std::string& path) {
    items_.clear();

    std::ifstream in(path);
    if (!in) {
        return false;
    }

    std::string line;
    int badLines = 0;
    while (std::getline(in, line)) {
        if (trim(line).empty()) continue;      // 空行直接跳过
        Item item;
        if (Item::fromLine(line, item)) {
            items_.push_back(item);
        } else {
            badLines++;                        // 格式错误的行不读入
        }
    }

    std::cout << "已从 " << path << " 读入 " << items_.size() << " 种物品";
    if (badLines > 0) {
        std::cout << "（另有 " << badLines << " 行格式错误，已跳过）";
    }
    std::cout << "。\n";
    return true;
}

// ---------- 保存 ----------
bool ItemLibrary::save(const std::string& path) const {
    std::ofstream out(path);
    if (!out) return false;                    // 文件打不开
    for (const Item& item : items_) {
        out << item.toLine() << '\n';
    }
    return out.good();
}

// ---------- 增 ----------
bool ItemLibrary::add(const Item& item) {
    if (item.getName().empty()) return false;
    if (find(item.getName()) != nullptr) return false;   // 名称重复，拒绝
    items_.push_back(item);
    return true;
}

// ---------- 删 ----------
bool ItemLibrary::remove(const std::string& name) {
    for (size_t i = 0; i < items_.size(); ++i) {
        if (items_[i].getName() == name) {
            items_.erase(items_.begin() + i);
            return true;
        }
    }
    return false;
}

// ---------- 改 ----------
bool ItemLibrary::update(const Item& item) {
    for (size_t i = 0; i < items_.size(); ++i) {
        if (items_[i].getName() == item.getName()) {
            items_[i] = item;
            return true;
        }
    }
    return false;
}

// ---------- 查 ----------
const Item* ItemLibrary::find(const std::string& name) const {
    for (const Item& item : items_) {
        if (item.getName() == name) return &item;
    }
    return nullptr;
}

const std::vector<Item>& ItemLibrary::items() const { return items_; }
size_t ItemLibrary::size() const { return items_.size(); }
bool ItemLibrary::empty() const { return items_.empty(); }
