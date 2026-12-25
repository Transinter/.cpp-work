#include "item.h"

#include <sstream>
#include <vector>

// ============================================================
// item.cpp：实现 Item 类和枚举与文本的互相转换
// ============================================================

// ---------- 构造函数：所有属性默认"未知" ----------
Item::Item()
    : name_(""),
      hasBattery_(Tri::Unknown),
      battery_(BatteryType::Unknown),
      hasHazard_(Tri::Unknown),
      perishable_(Tri::Unknown),
      contaminated_(Tri::Unknown),
      material_(Material::Unknown),
      category_(Category::Unknown) {}

Item::Item(const std::string& name) : Item() { name_ = name; }

// ---------- 读取属性 ----------
const std::string& Item::getName() const { return name_; }
Tri Item::getHasBattery() const { return hasBattery_; }
BatteryType Item::getBattery() const { return battery_; }
Tri Item::getHasHazard() const { return hasHazard_; }
Tri Item::getPerishable() const { return perishable_; }
Tri Item::getContaminated() const { return contaminated_; }
Material Item::getMaterial() const { return material_; }
Category Item::getCategory() const { return category_; }

// ---------- 修改属性 ----------
void Item::setName(const std::string& n) { name_ = n; }
void Item::setHasBattery(Tri v) { hasBattery_ = v; }
void Item::setBattery(BatteryType v) { battery_ = v; }
void Item::setHasHazard(Tri v) { hasHazard_ = v; }
void Item::setPerishable(Tri v) { perishable_ = v; }
void Item::setContaminated(Tri v) { contaminated_ = v; }
void Item::setMaterial(Material v) { material_ = v; }
void Item::setCategory(Category v) { category_ = v; }

// ---------- 枚举 -> 中文文本 ----------
std::string toText(Tri v) {
    switch (v) {
        case Tri::Yes: return "是";
        case Tri::No:  return "否";
        default:       return "?";
    }
}

std::string toText(BatteryType v) {
    switch (v) {
        case BatteryType::None:         return "无";
        case BatteryType::Button:       return "纽扣";
        case BatteryType::Rechargeable: return "充电";
        case BatteryType::DryCell:      return "干电池";
        default:                        return "?";
    }
}

std::string toText(Material v) {
    switch (v) {
        case Material::Metal:     return "金属";
        case Material::Plastic:   return "塑料";
        case Material::Paper:     return "纸类";
        case Material::Glass:     return "玻璃";
        case Material::Textile:   return "织物";
        case Material::Food:      return "食物";
        case Material::Ceramic:   return "陶瓷";
        case Material::Rubber:    return "橡胶";
        case Material::Wood:      return "木竹";
        case Material::Composite: return "复合";
        case Material::Other:     return "其他";
        default:                  return "?";
    }
}

std::string toText(Category v) {
    switch (v) {
        case Category::Recyclable: return "可回收物";
        case Category::Hazardous:  return "有害垃圾";
        case Category::Kitchen:    return "厨余垃圾";
        case Category::Other:      return "其他垃圾";
        default:                   return "无法判定";
    }
}

// ---------- 中文文本 -> 枚举（认不出来的统一当"未知"） ----------
Tri parseTri(const std::string& s) {
    if (s == "是") return Tri::Yes;
    if (s == "否") return Tri::No;
    return Tri::Unknown;
}

BatteryType parseBattery(const std::string& s) {
    if (s == "无")     return BatteryType::None;
    if (s == "纽扣")   return BatteryType::Button;
    if (s == "充电")   return BatteryType::Rechargeable;
    if (s == "干电池") return BatteryType::DryCell;
    return BatteryType::Unknown;
}

Material parseMaterial(const std::string& s) {
    if (s == "金属") return Material::Metal;
    if (s == "塑料") return Material::Plastic;
    if (s == "纸类") return Material::Paper;
    if (s == "玻璃") return Material::Glass;
    if (s == "织物") return Material::Textile;
    if (s == "食物") return Material::Food;
    if (s == "陶瓷") return Material::Ceramic;
    if (s == "橡胶") return Material::Rubber;
    if (s == "木竹") return Material::Wood;
    if (s == "复合") return Material::Composite;
    if (s == "其他") return Material::Other;
    return Material::Unknown;
}

Category parseCategory(const std::string& s) {
    if (s == "可回收物") return Category::Recyclable;
    if (s == "有害垃圾") return Category::Hazardous;
    if (s == "厨余垃圾") return Category::Kitchen;
    if (s == "其他垃圾") return Category::Other;
    return Category::Unknown;
}

// ---------- 去掉首尾空白 ----------
std::string trim(const std::string& s) {
    const std::string blanks = " \t\r\n";
    size_t begin = s.find_first_not_of(blanks);
    if (begin == std::string::npos) return "";   // 全是空白
    size_t end = s.find_last_not_of(blanks);
    return s.substr(begin, end - begin + 1);
}

// ---------- 把一行文本按分隔符切开 ----------
static std::vector<std::string> splitBy(const std::string& line, char sep) {
    std::vector<std::string> fields;
    std::string current;
    for (char c : line) {
        if (c == sep) {
            fields.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }
    fields.push_back(current);
    return fields;
}

// ---------- 物品 -> 一行文本 ----------
// 格式：名称|含电池|电池类型|有害|易腐|污染|材料|类别
std::string Item::toLine() const {
    std::ostringstream os;
    os << name_ << '|' << toText(hasBattery_) << '|' << toText(battery_) << '|'
       << toText(hasHazard_) << '|' << toText(perishable_) << '|'
       << toText(contaminated_) << '|' << toText(material_) << '|'
       << toText(category_);
    return os.str();
}

// ---------- 一行文本 -> 物品 ----------
bool Item::fromLine(const std::string& line, Item& out) {
    std::vector<std::string> f = splitBy(line, '|');
    if (f.size() != 8) return false;        // 字段数不对，格式错误

    std::string name = trim(f[0]);
    if (name.empty()) return false;         // 名称不能为空

    Item temp(name);
    temp.setHasBattery(parseTri(trim(f[1])));
    temp.setBattery(parseBattery(trim(f[2])));
    temp.setHasHazard(parseTri(trim(f[3])));
    temp.setPerishable(parseTri(trim(f[4])));
    temp.setContaminated(parseTri(trim(f[5])));
    temp.setMaterial(parseMaterial(trim(f[6])));
    temp.setCategory(parseCategory(trim(f[7])));

    out = temp;                             // 全部解析成功才赋值给 out
    return true;
}
