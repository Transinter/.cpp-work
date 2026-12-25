#ifndef TREE_H
#define TREE_H

#include <ostream>
#include <string>
#include <vector>

#include "item.h"

// ============================================================
// tree.h：手工设计的垃圾分类判断树
//
// 设计思路：按属性的"判别力"从强到弱依次提问。
//   有害物质 > 是否含电池 > 电池类型 > 是否易腐 > 主要材料 > 是否污染
// 理由：有害物质混进别的类别危害最大，必须最先拦下；易腐次之；
// 污染和材料放在最后，只有前面都不是才轮到看材质。
//
// 分类时把每一步的判断都记下来，界面据此显示判断过程。
// 属性缺失时立刻停下并提示补充，绝不猜；规则没覆盖时明确说"无法判定"。
// ============================================================

// 判断树内部节点要询问的属性
enum class Attr {
    HasBattery,    // 是否含电池
    Battery,       // 电池类型
    HasHazard,     // 是否含有害物质
    Perishable,    // 是否易腐
    Contaminated,  // 是否严重污染
    Material       // 主要材料
};

// 属性的中文名称，用于提示"缺少哪个属性"
std::string attrName(Attr a);

// 取出物品在某个属性上的取值文本；未知统一返回 "?"
std::string attrText(Attr a, const Item& item);

// 一次分类的结果
struct ClassifyResult {
    Category category = Category::Unknown;  // 判定的类别；无法判定时为 Unknown
    bool missingAttribute = false;          // 是否因为缺少属性而中途停下
    std::string missingWhat;                // 缺少的是哪个属性
    bool notCovered = false;                // 是否属于规则没有覆盖的情况
    std::vector<std::string> path;          // 判断过程，每一步一句话
};

class DecisionTree {
public:
    // 构造时就把整棵树建好
    DecisionTree();

    // 对一个物品做分类，判断过程写入 result.path
    ClassifyResult classify(const Item& item) const;

    // 打印整棵树的结构
    void printStructure(std::ostream& os) const;

    int nodeCount() const;   // 节点总数
    int leafCount() const;   // 叶子（结论）数

private:
    // 一个分支：属性的某个取值 → 走到哪个子节点
    struct Branch {
        std::string valueText;   // 取值的中文，例如 "是"、"纽扣"、"金属"
        int child;               // 子节点下标
    };

    struct Node {
        bool isLeaf = false;                  // true 表示结论节点
        Category leaf = Category::Unknown;    // 结论节点的类别
        Attr attr = Attr::HasHazard;          // 内部节点询问的属性
        std::string question;                 // 内部节点的问题文字
        std::vector<Branch> branches;         // 内部节点的全部分支
    };

    std::vector<Node> nodes_;
    int root_ = -1;

    // 建树用的三个工具：先建子节点，再建父节点
    int addLeaf(Category c);
    int addQuestion(Attr a, const std::string& question,
                    const std::vector<Branch>& branches);

    // 递归打印子树
    void printNode(std::ostream& os, int index, int depth) const;
};

#endif
