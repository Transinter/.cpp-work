#include "quiz.h"

#include <algorithm>
#include <fstream>

// ============================================================
// quiz.cpp：练习记录的读写、成绩统计和错题本
// ============================================================

namespace {

// 按竖线把一行切成几段
std::vector<std::string> splitByBar(const std::string& line) {
    std::vector<std::string> parts;
    std::string current;
    for (char ch : line) {
        if (ch == '|') {
            parts.push_back(trim(current));
            current.clear();
        } else {
            current.push_back(ch);
        }
    }
    parts.push_back(trim(current));
    return parts;
}

}  // namespace

// ---------- 记录读写 ----------
// 文件格式：名称|用户答案|标准答案|对错
bool Practice::load(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        return false;
    }

    records_.clear();
    std::string line;
    while (std::getline(in, line)) {
        if (trim(line).empty()) continue;
        std::vector<std::string> parts = splitByBar(line);
        if (parts.size() != 4) continue;          // 字段数不对的行直接跳过

        AnswerRecord r;
        r.name = parts[0];
        r.userAnswer = parseCategory(parts[1]);
        r.correctAnswer = parseCategory(parts[2]);
        r.correct = (parts[3] == "对");
        if (r.name.empty()) continue;

        records_.push_back(r);
    }
    return true;
}

bool Practice::save(const std::string& path) const {
    std::ofstream out(path);
    if (!out) return false;
    for (const AnswerRecord& r : records_) {
        out << r.name << '|' << toText(r.userAnswer) << '|'
            << toText(r.correctAnswer) << '|' << (r.correct ? "对" : "错")
            << '\n';
    }
    return out.good();
}

void Practice::add(const AnswerRecord& record) {
    records_.push_back(record);
}

void Practice::clear() {
    records_.clear();
}

const std::vector<AnswerRecord>& Practice::records() const {
    return records_;
}

// ---------- 总体成绩 ----------
int Practice::total() const {
    return static_cast<int>(records_.size());
}

int Practice::correctCount() const {
    int count = 0;
    for (const AnswerRecord& r : records_) {
        if (r.correct) ++count;
    }
    return count;
}

double Practice::accuracy() const {
    if (records_.empty()) return 0.0;
    return correctCount() * 100.0 / static_cast<double>(records_.size());
}

// ---------- 分类别成绩 ----------
Practice::CategoryStat Practice::statOf(Category c) const {
    CategoryStat stat;
    for (const AnswerRecord& r : records_) {
        if (r.correctAnswer != c) continue;
        ++stat.asked;
        if (r.correct) ++stat.right;
    }
    return stat;
}

// ---------- 错题本：把答错的记录按名称聚合 ----------
std::vector<Practice::WrongEntry> Practice::wrongBook() const {
    std::vector<WrongEntry> book;

    for (const AnswerRecord& r : records_) {
        if (r.correct) continue;

        // 已经在错题本里就累计次数，否则新开一条
        auto it = std::find_if(book.begin(), book.end(),
                               [&](const WrongEntry& e) { return e.name == r.name; });
        if (it == book.end()) {
            WrongEntry e;
            e.name = r.name;
            e.wrongCount = 1;
            e.lastAnswer = r.userAnswer;
            e.correctAnswer = r.correctAnswer;
            book.push_back(e);
        } else {
            ++it->wrongCount;
            it->lastAnswer = r.userAnswer;
            it->correctAnswer = r.correctAnswer;
        }
    }

    // 错得多的排前面，方便先复习
    std::sort(book.begin(), book.end(),
              [](const WrongEntry& a, const WrongEntry& b) {
                  return a.wrongCount > b.wrongCount;
              });
    return book;
}

// ---------- 随机抽题 ----------
std::vector<Item> pickRandom(const ItemLibrary& lib, int count, std::mt19937& rng) {
    std::vector<Item> picked;

    std::vector<size_t> index;
    index.reserve(lib.size());
    for (size_t i = 0; i < lib.size(); ++i) {
        index.push_back(i);
    }

    // 洗牌后取前 count 个，保证不重复
    std::shuffle(index.begin(), index.end(), rng);

    int take = count;
    if (take > static_cast<int>(index.size())) {
        take = static_cast<int>(index.size());
    }

    for (int i = 0; i < take; ++i) {
        picked.push_back(lib.items()[index[static_cast<size_t>(i)]]);
    }
    return picked;
}
