#ifndef ITEM_H
#define ITEM_H

#include <string>

// ============================================================
// 数据模型：定义物品用到的枚举和 Item 类
// 分类口径依据 GB/T 19095—2019《生活垃圾分类标志》四分类
// ============================================================

// 三值属性：回答"是 / 否 / 未知"。
// 未知表示这条属性缺失，分类时不能猜，必须提示补充。
enum class Tri { Yes, No, Unknown };

// 电池类型。只有"是否含电池"为是时才有意义。
enum class BatteryType { None, Button, Rechargeable, DryCell, Unknown };

// 主要材料。前五种属于可回收材质。
enum class Material {
    Metal,      // 金属
    Plastic,    // 塑料
    Paper,      // 纸类
    Glass,      // 玻璃
    Textile,    // 织物
    Food,       // 食物
    Ceramic,    // 陶瓷
    Rubber,     // 橡胶
    Wood,       // 木竹
    Composite,  // 复合材料
    Other,      // 其他
    Unknown     // 未知
};

// 垃圾类别。Unknown 表示无法判定，不属于四分类之一。
enum class Category { Recyclable, Hazardous, Kitchen, Other, Unknown };

// 物品：名称 + 各项属性 + 标准类别（作为练习时的标准答案）
class Item {
public:
    Item();
    explicit Item(const std::string& name);

    // ---- 读取属性 ----
    const std::string& getName() const;
    Tri getHasBattery() const;
    BatteryType getBattery() const;
    Tri getHasHazard() const;
    Tri getPerishable() const;
    Tri getContaminated() const;
    Material getMaterial() const;
    Category getCategory() const;

    // ---- 修改属性 ----
    void setName(const std::string& n);
    void setHasBattery(Tri v);
    void setBattery(BatteryType v);
    void setHasHazard(Tri v);
    void setPerishable(Tri v);
    void setContaminated(Tri v);
    void setMaterial(Material v);
    void setCategory(Category v);

    // ---- 与数据文件之间的转换 ----
    // 写成一行文本，字段之间用竖线分隔
    std::string toLine() const;
    // 从一行文本解析；格式不对返回 false，out 不变
    static bool fromLine(const std::string& line, Item& out);

private:
    std::string name_;
    Tri hasBattery_;      // 是否含电池
    BatteryType battery_; // 电池类型
    Tri hasHazard_;       // 是否含有害物质（汞、镉、铅或化学危险品）
    Tri perishable_;      // 是否易腐的食物残余
    Tri contaminated_;    // 是否严重污染、难以清洁
    Material material_;   // 主要材料
    Category category_;   // 标准类别
};

// ---- 枚举与中文文本互相转换 ----
std::string toText(Tri v);
std::string toText(BatteryType v);
std::string toText(Material v);
std::string toText(Category v);

Tri parseTri(const std::string& s);
BatteryType parseBattery(const std::string& s);
Material parseMaterial(const std::string& s);
Category parseCategory(const std::string& s);

// 去掉字符串首尾的空白和回车
std::string trim(const std::string& s);

#endif
