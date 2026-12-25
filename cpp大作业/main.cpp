#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "item.h"
#include "library.h"
#include "quiz.h"
#include "tree.h"

#ifdef _WIN32
#include <windows.h>
#endif

// ============================================================
// main.cpp：只负责菜单和输入输出。
// 数据的增删改查交给 ItemLibrary，分类算法交给 tree.cpp。
// ============================================================

// 数据文件名用相对路径，程序放到任何目录都能跑
const std::string DATA_FILE = "items.txt";      // 物品库：设计判断树时参考的数据
const std::string RECORDS_FILE = "records.txt";  // 练习记录
const std::string TEST_FILE = "items_test.txt"; // 最终测试数据：不参与建树

// ---------- 输入工具：所有输入都整行读取，方便检查 ----------
static std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) {   // 读到文件结尾
        std::cin.clear();
        return "";
    }
    return trim(s);
}

// 读一个范围内的整数，输入不对就重新问
static int readInt(const std::string& prompt, int low, int high) {
    while (true) {
        std::string s = readLine(prompt);
        try {
            size_t used = 0;
            int v = std::stoi(s, &used);
            if (used == s.size() && v >= low && v <= high) return v;
        } catch (const std::exception&) {
            // 不是数字，走下面的提示重新输入
        }
        std::cout << "输入有误，请输入 " << low << " 到 " << high << " 之间的整数。\n";
    }
}

// 读一个"是/否/未知"
static Tri askTri(const std::string& question) {
    while (true) {
        std::string s = readLine(question + "（是/否/?）：");
        if (s == "是") return Tri::Yes;
        if (s == "否") return Tri::No;
        if (s == "?" || s == "？") return Tri::Unknown;
        std::cout << "输入有误，请输入 是、否 或 ?。\n";
    }
}

static BatteryType askBattery() {
    while (true) {
        std::string s = readLine("电池类型（纽扣/充电/干电池/?）：");
        if (s == "?" || s == "？") return BatteryType::Unknown;
        BatteryType v = parseBattery(s);
        if (v != BatteryType::Unknown) return v;
        std::cout << "输入有误，请输入 纽扣、充电、干电池 或 ?。\n";
    }
}

static Material askMaterial() {
    while (true) {
        std::string s = readLine(
            "主要材料（金属/塑料/纸类/玻璃/织物/食物/陶瓷/橡胶/木竹/复合/其他/?）：");
        if (s == "?" || s == "？") return Material::Unknown;
        Material v = parseMaterial(s);
        if (v != Material::Unknown) return v;
        std::cout << "输入有误，请按括号里的名称选择。\n";
    }
}

static Category askCategory() {
    while (true) {
        std::string s = readLine("标准类别（可回收物/有害垃圾/厨余垃圾/其他垃圾）：");
        Category v = parseCategory(s);
        if (v != Category::Unknown) return v;
        std::cout << "输入有误，请输入四个类别之一。\n";
    }
}

// ---------- 显示 ----------
static void printItem(const Item& item) {
    std::cout << "名称：" << item.getName() << "\n";
    std::cout << "  是否含电池：" << toText(item.getHasBattery())
              << "    电池类型：" << toText(item.getBattery()) << "\n";
    std::cout << "  含有害物质：" << toText(item.getHasHazard())
              << "    是否易腐：" << toText(item.getPerishable()) << "\n";
    std::cout << "  严重污染：" << toText(item.getContaminated())
              << "    主要材料：" << toText(item.getMaterial()) << "\n";
    std::cout << "  标准类别：" << toText(item.getCategory()) << "\n";
}

static void printList(const ItemLibrary& lib) {
    if (lib.empty()) {
        std::cout << "物品库是空的。\n";
        return;
    }
    std::cout << "共 " << lib.size() << " 种物品：\n";
    int index = 1;
    for (const Item& item : lib.items()) {
        std::cout << "  " << index++ << ". " << item.getName()
                  << "  [" << toText(item.getMaterial()) << "]  "
                  << toText(item.getCategory()) << "\n";
    }
}

// ---------- 录入一个物品的全部属性 ----------
// needCategory 为 false 时不问"标准类别"，用于按属性分类演示：
// 那时类别要由判断树自己得出，不能提前告诉它答案。
static Item inputItem(const std::string& name, bool needCategory = true) {
    Item item(name);

    Tri hasBattery = askTri("是否含电池");
    item.setHasBattery(hasBattery);
    // 不含电池时，电池类型直接记为"无"，不必再问
    if (hasBattery == Tri::Yes) {
        item.setBattery(askBattery());
    } else {
        item.setBattery(BatteryType::None);
    }

    item.setHasHazard(askTri("是否含有害物质（汞、镉、铅或化学危险品）"));
    item.setPerishable(askTri("是否易腐的食物残余"));
    item.setContaminated(askTri("是否严重污染、难以清洁"));
    item.setMaterial(askMaterial());
    if (needCategory) {
        item.setCategory(askCategory());
    }
    return item;
}

// ---------- 按属性分类：把一个物品交给判断树 ----------
static void doClassify(const DecisionTree& tree) {
    std::string name = readLine("请输入物品名称：");
    if (name.empty()) {
        std::cout << "名称不能为空。\n";
        return;
    }

    Item item = inputItem(name, false);

    ClassifyResult result = tree.classify(item);

    std::cout << "\n----- 判断过程 -----\n";
    for (const std::string& line : result.path) {
        std::cout << "  " << line << "\n";
    }

    std::cout << "----- 判断结果 -----\n";
    if (result.missingAttribute) {
        std::cout << "  缺少关键属性「" << result.missingWhat
                  << "」，无法判断，请补充后再试。\n";
    } else if (result.notCovered) {
        std::cout << "  现有判断树没有覆盖这个物品，无法判定，需要补充规则。\n";
    } else {
        std::cout << "  判定类别：" << toText(result.category) << "\n";
    }
}

// ---------- 用判断树检验整个物品库 ----------
static void doVerify(const ItemLibrary& lib, const DecisionTree& tree) {
    if (lib.empty()) {
        std::cout << "物品库是空的，没有可检验的物品。\n";
        return;
    }

    int same = 0;        // 与标准类别一致
    int different = 0;   // 与标准类别不一致
    int undecided = 0;   // 判断树无法判定

    std::cout << "共 " << lib.size() << " 种物品，逐个用判断树判定：\n";
    for (const Item& item : lib.items()) {
        ClassifyResult result = tree.classify(item);

        std::string treeText;
        if (result.missingAttribute) {
            treeText = "缺属性(" + result.missingWhat + ")";
            ++undecided;
        } else if (result.notCovered) {
            treeText = "无法判定";
            ++undecided;
        } else {
            treeText = toText(result.category);
            if (result.category == item.getCategory()) {
                ++same;
            } else {
                ++different;
            }
        }

        std::cout << "  " << item.getName()
                  << "  树判定：" << treeText
                  << "  标准：" << toText(item.getCategory());
        if (!result.missingAttribute && !result.notCovered) {
            std::cout << (result.category == item.getCategory() ? "  一致" : "  不一致");
        }
        std::cout << "\n";
    }

    std::cout << "----- 检验小结 -----\n";
    std::cout << "  一致 " << same << " 种，不一致 " << different
              << " 种，无法判定 " << undecided << " 种。\n";
    int judged = same + different;
    if (judged > 0) {
        std::cout << "  判定正确率："
                  << (same * 100.0 / judged) << "%\n";
    }
}

// ---------- 查看判断树结构 ----------
static void doShowTree(const DecisionTree& tree) {
    std::cout << "----- 判断树结构 -----\n";
    tree.printStructure(std::cout);
}

// ---------- 各菜单功能 ----------
static void doAdd(ItemLibrary& lib) {
    std::string name = readLine("请输入物品名称：");
    if (name.empty()) {
        std::cout << "名称不能为空。\n";
        return;
    }
    if (lib.find(name) != nullptr) {
        std::cout << "物品库里已经有「" << name << "」了，不能重复添加。\n";
        return;
    }
    lib.add(inputItem(name));
    std::cout << "已添加「" << name << "」。\n";
}

static void doRemove(ItemLibrary& lib) {
    if (lib.empty()) {
        std::cout << "物品库是空的，没有可删除的物品。\n";
        return;
    }
    std::string name = readLine("请输入要删除的物品名称：");
    if (lib.remove(name)) {
        std::cout << "已删除「" << name << "」。\n";
    } else {
        std::cout << "没有找到「" << name << "」。\n";
    }
}

static void doUpdate(ItemLibrary& lib) {
    if (lib.empty()) {
        std::cout << "物品库是空的，没有可修改的物品。\n";
        return;
    }
    std::string name = readLine("请输入要修改的物品名称：");
    const Item* old = lib.find(name);
    if (old == nullptr) {
        std::cout << "没有找到「" << name << "」。\n";
        return;
    }
    std::cout << "原来的记录是：\n";
    printItem(*old);
    std::cout << "请重新录入各项属性。\n";
    lib.update(inputItem(name));
    std::cout << "已修改「" << name << "」。\n";
}

static void doQuery(const ItemLibrary& lib) {
    if (lib.empty()) {
        std::cout << "物品库是空的，没有可查询的物品。\n";
        return;
    }
    std::string name = readLine("请输入要查询的物品名称：");
    const Item* found = lib.find(name);
    if (found == nullptr) {
        std::cout << "没有找到「" << name << "」。\n";
    } else {
        printItem(*found);
    }
}

static void doSave(const ItemLibrary& lib) {
    if (lib.save(DATA_FILE)) {
        std::cout << "已保存到 " << DATA_FILE << "。\n";
    } else {
        std::cout << "保存失败：无法写入 " << DATA_FILE << "。\n";
    }
}

// ---------- 随机出题练习 ----------
static void doPractice(const ItemLibrary& lib, Practice& practice, std::mt19937& rng) {
    if (lib.empty()) {
        std::cout << "物品库是空的，没法出题。\n";
        return;
    }

    int count = readInt("要出几道题（1-20）：", 1, 20);
    std::vector<Item> items = pickRandom(lib, count, rng);
    if (items.empty()) {
        std::cout << "没有抽到题目。\n";
        return;
    }

    int right = 0;
    for (size_t i = 0; i < items.size(); ++i) {
        const Item& item = items[i];

        // 只显示属性，不显示类别——类别正是要用户回答的
        std::cout << "\n第 " << (i + 1) << " 题：\n";
        std::cout << "  名称：" << item.getName() << "\n";
        std::cout << "  是否含电池：" << toText(item.getHasBattery())
                  << "    电池类型：" << toText(item.getBattery()) << "\n";
        std::cout << "  含有害物质：" << toText(item.getHasHazard())
                  << "    是否易腐：" << toText(item.getPerishable()) << "\n";
        std::cout << "  严重污染：" << toText(item.getContaminated())
                  << "    主要材料：" << toText(item.getMaterial()) << "\n";

        Category answer = askCategory();

        AnswerRecord record;
        record.name = item.getName();
        record.userAnswer = answer;
        record.correctAnswer = item.getCategory();
        record.correct = (answer == item.getCategory());
        practice.add(record);

        if (record.correct) {
            std::cout << "  答对了！\n";
            ++right;
        } else {
            std::cout << "  答错了。正确答案是：" << toText(item.getCategory()) << "\n";
        }
    }

    std::cout << "\n本轮共 " << items.size() << " 题，答对 " << right << " 题。\n";
}

// ---------- 查看错题本 ----------
static void doWrongBook(const ItemLibrary& lib, const Practice& practice) {
    std::vector<Practice::WrongEntry> book = practice.wrongBook();
    if (book.empty()) {
        std::cout << "错题本是空的，还没有答错的题。\n";
        return;
    }

    std::cout << "错题本共 " << book.size() << " 种物品（错得多的排前面）：\n";
    int index = 1;
    for (const Practice::WrongEntry& entry : book) {
        std::cout << "  " << index++ << ". " << entry.name
                  << "    答错 " << entry.wrongCount << " 次\n";
        std::cout << "     上次答成：" << toText(entry.lastAnswer)
                  << "    正确答案：" << toText(entry.correctAnswer) << "\n";

        const Item* item = lib.find(entry.name);
        if (item != nullptr) {
            std::cout << "     属性：含电池 " << toText(item->getHasBattery())
                      << "，有害物质 " << toText(item->getHasHazard())
                      << "，易腐 " << toText(item->getPerishable())
                      << "，严重污染 " << toText(item->getContaminated())
                      << "，材料 " << toText(item->getMaterial()) << "\n";
        } else {
            std::cout << "     （这个物品已经不在物品库里了）\n";
        }
    }
}

// ---------- 成绩统计 ----------
static void doStats(const Practice& practice) {
    if (practice.total() == 0) {
        std::cout << "还没有练习记录，先去出题练习吧。\n";
        return;
    }

    std::cout << "----- 成绩统计 -----\n";
    std::cout << "  总答题数：" << practice.total() << "\n";
    std::cout << "  答对：" << practice.correctCount() << "\n";
    std::cout << "  答错：" << (practice.total() - practice.correctCount()) << "\n";
    std::cout << "  总正确率：" << practice.accuracy() << "%\n";

    std::cout << "----- 分类别正确率 -----\n";
    const Category all[] = {Category::Recyclable, Category::Hazardous,
                            Category::Kitchen, Category::Other};
    for (Category c : all) {
        Practice::CategoryStat stat = practice.statOf(c);
        std::cout << "  " << toText(c) << "：出题 " << stat.asked
                  << " 次，答对 " << stat.right << " 次";
        if (stat.asked > 0) {
            std::cout << "，正确率 "
                      << (stat.right * 100.0 / stat.asked) << "%";
        }
        std::cout << "\n";
    }

    std::cout << "  错题本里有 " << practice.wrongBook().size() << " 种物品。\n";
}

// ---------- 用最终测试数据检验判断树 ----------
// 测试数据在设计判断树时没有参考过，能看出规则是否真的管用。
static void doVerifyTest(const DecisionTree& tree) {
    ItemLibrary testLib;
    if (!testLib.loadStrict(TEST_FILE)) {
        std::cout << "没有找到测试数据文件 " << TEST_FILE << "，无法检验。\n";
        return;
    }
    if (testLib.empty()) {
        std::cout << "测试数据是空的。\n";
        return;
    }

    int same = 0;
    int different = 0;
    int undecided = 0;

    for (const Item& item : testLib.items()) {
        ClassifyResult result = tree.classify(item);

        std::cout << "  " << item.getName() << "    标准：" << toText(item.getCategory());

        if (result.missingAttribute) {
            std::cout << "    树判定：缺属性（" << result.missingWhat << "）\n";
            ++undecided;
        } else if (result.notCovered) {
            std::cout << "    树判定：规则未覆盖\n";
            ++undecided;
        } else {
            std::cout << "    树判定：" << toText(result.category);
            if (result.category == item.getCategory()) {
                std::cout << "    一致\n";
                ++same;
            } else {
                std::cout << "    不一致\n";
                ++different;
            }
        }
    }

    std::cout << "----- 测试小结 -----\n";
    std::cout << "  一致 " << same << " 种，不一致 " << different
              << " 种，无法判定 " << undecided << " 种。\n";
    int judged = same + different;
    if (judged > 0) {
        std::cout << "  判定正确率：" << (same * 100.0 / judged) << "%\n";
    }
    std::cout << "  说明：无法判定的物品正是故意放进来的属性不完整或规则未覆盖的样例。\n";
}

// ---------- 主函数：菜单循环 ----------
int main() {
#ifdef _WIN32
    // 让 Windows 控制台按 UTF-8 显示和读取，避免中文乱码
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
#endif

    ItemLibrary lib;
    lib.load(DATA_FILE);

    DecisionTree tree;   // 判断树：建好之后整个程序共用一棵

    Practice practice;
    if (practice.load(RECORDS_FILE)) {
        std::cout << "已读入 " << practice.total() << " 条练习记录。\n";
    } else {
        std::cout << "提示：没有找到练习记录文件 " << RECORDS_FILE
                  << "，本次从零开始。\n";
    }

    std::random_device rd;      // 随机数种子来自系统，每次运行题目都不一样
    std::mt19937 rng(rd());

    while (true) {
        std::cout << "\n===== 垃圾分类学习系统 =====\n";
        std::cout << "1. 添加物品\n";
        std::cout << "2. 删除物品\n";
        std::cout << "3. 修改物品\n";
        std::cout << "4. 查询物品\n";
        std::cout << "5. 显示全部物品\n";
        std::cout << "6. 按属性分类（判断树）\n";
        std::cout << "7. 用判断树检验物品库\n";
        std::cout << "8. 查看判断树结构\n";
        std::cout << "9. 随机出题练习\n";
        std::cout << "10. 查看错题本\n";
        std::cout << "11. 成绩统计\n";
        std::cout << "12. 用测试数据检验判断树\n";
        std::cout << "13. 保存到文件\n";
        std::cout << "0. 退出（自动保存）\n";

        int choice = readInt("请选择：", 0, 13);
        switch (choice) {
            case 1: doAdd(lib); break;
            case 2: doRemove(lib); break;
            case 3: doUpdate(lib); break;
            case 4: doQuery(lib); break;
            case 5: printList(lib); break;
            case 6: doClassify(tree); break;
            case 7: doVerify(lib, tree); break;
            case 8: doShowTree(tree); break;
            case 9: doPractice(lib, practice, rng); break;
            case 10: doWrongBook(lib, practice); break;
            case 11: doStats(practice); break;
            case 12: doVerifyTest(tree); break;
            case 13:
                doSave(lib);
                if (practice.save(RECORDS_FILE)) {
                    std::cout << "已保存练习记录到 " << RECORDS_FILE << "。\n";
                } else {
                    std::cout << "保存失败：无法写入 " << RECORDS_FILE << "。\n";
                }
                break;
            case 0:
                doSave(lib);      // 退出前自动保存一次
                if (practice.save(RECORDS_FILE)) {
                    std::cout << "已保存练习记录到 " << RECORDS_FILE << "。\n";
                }
                std::cout << "再见。\n";
                return 0;
        }
    }
}
