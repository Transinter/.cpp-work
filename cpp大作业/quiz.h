#ifndef QUIZ_H
#define QUIZ_H

#include <random>
#include <string>
#include <vector>

#include "item.h"
#include "library.h"

// ============================================================
// quiz.h：练习环节——随机出题、练习记录、错题本、成绩统计
//
// 练习记录是"流水账"：每答一题记一条。
// 错题本不单独存，而是从记录里把答错的题按名称聚合出来，
// 这样两份数据永远不会对不上。
// ============================================================

// 一次作答的记录
struct AnswerRecord {
    std::string name;                            // 物品名称
    Category userAnswer = Category::Unknown;     // 用户答的类别
    Category correctAnswer = Category::Unknown;  // 标准答案
    bool correct = false;                        // 是否答对
};

class Practice {
public:
    // 读/写练习记录文件。文件打不开时 load 返回 false，记录保持原样。
    bool load(const std::string& path);
    bool save(const std::string& path) const;

    void add(const AnswerRecord& record);
    void clear();

    const std::vector<AnswerRecord>& records() const;

    // ---- 总体成绩 ----
    int total() const;          // 总答题数
    int correctCount() const;   // 答对数
    double accuracy() const;    // 正确率，0~100

    // ---- 分类别成绩：按"标准答案"归类 ----
    struct CategoryStat {
        int asked = 0;
        int right = 0;
    };
    CategoryStat statOf(Category c) const;

    // ---- 错题本 ----
    struct WrongEntry {
        std::string name;
        int wrongCount = 0;                        // 累计答错次数
        Category lastAnswer = Category::Unknown;   // 最近一次答成什么
        Category correctAnswer = Category::Unknown;
    };
    std::vector<WrongEntry> wrongBook() const;

private:
    std::vector<AnswerRecord> records_;
};

// 从物品库随机抽 count 个不重复的物品。
// 物品库不足 count 个时，返回全部物品（不重复）。
std::vector<Item> pickRandom(const ItemLibrary& lib, int count, std::mt19937& rng);

#endif
