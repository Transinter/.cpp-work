#include "tree.h"

// ============================================================
// tree.cpp：判断树的建树、遍历分类和结构打印
// ============================================================

// ---------- 属性名称 ----------
std::string attrName(Attr a) {
    switch (a) {
        case Attr::HasBattery:   return "是否含电池";
        case Attr::Battery:      return "电池类型";
        case Attr::HasHazard:    return "是否含有害物质";
        case Attr::Perishable:   return "是否易腐";
        case Attr::Contaminated: return "是否严重污染";
        case Attr::Material:     return "主要材料";
    }
    return "未知属性";
}

// ---------- 取出物品在某属性上的取值 ----------
std::string attrText(Attr a, const Item& item) {
    switch (a) {
        case Attr::HasBattery:   return toText(item.getHasBattery());
        case Attr::Battery:      return toText(item.getBattery());
        case Attr::HasHazard:    return toText(item.getHasHazard());
        case Attr::Perishable:   return toText(item.getPerishable());
        case Attr::Contaminated: return toText(item.getContaminated());
        case Attr::Material:     return toText(item.getMaterial());
    }
    return "?";
}

// ---------- 建树工具 ----------
int DecisionTree::addLeaf(Category c) {
    Node n;
    n.isLeaf = true;
    n.leaf = c;
    nodes_.push_back(n);
    return static_cast<int>(nodes_.size()) - 1;
}

int DecisionTree::addQuestion(Attr a, const std::string& question,
                              const std::vector<Branch>& branches) {
    Node n;
    n.isLeaf = false;
    n.attr = a;
    n.question = question;
    n.branches = branches;
    nodes_.push_back(n);
    return static_cast<int>(nodes_.size()) - 1;
}

// ---------- 构造：把整棵树建起来 ----------
// 建树顺序是"从叶子往根"，因为父节点要知道子节点的下标。
DecisionTree::DecisionTree() {
    // 四个结论
    const int leafRecyclable = addLeaf(Category::Recyclable);
    const int leafHazardous  = addLeaf(Category::Hazardous);
    const int leafKitchen    = addLeaf(Category::Kitchen);
    const int leafOther      = addLeaf(Category::Other);

    // 第 6 层：是否严重污染
    //   干净 → 可回收物；脏到没法清洁 → 其他垃圾
    const int nodeContaminated = addQuestion(
        Attr::Contaminated, "是否严重污染、难以清洁",
        {
            {"是", leafOther},
            {"否", leafRecyclable},
        });

    // 第 5 层：主要材料
    //   食物直接归厨余；陶瓷、橡胶、其他材质不可回收；
    //   其余材质先看污染情况
    const int nodeMaterial = addQuestion(
        Attr::Material, "主要材料",
        {
            {"食物", leafKitchen},
            {"金属", nodeContaminated},
            {"塑料", nodeContaminated},
            {"纸类", nodeContaminated},
            {"玻璃", nodeContaminated},
            {"织物", nodeContaminated},
            {"木竹", nodeContaminated},
            {"复合", nodeContaminated},
            {"陶瓷", leafOther},
            {"橡胶", leafOther},
            {"其他", leafOther},
        });

    // 第 4 层：是否易腐
    const int nodePerishable = addQuestion(
        Attr::Perishable, "是否易腐的食物残余",
        {
            {"是", leafKitchen},
            {"否", nodeMaterial},
        });

    // 第 3 层：电池类型
    //   纽扣电池、充电电池含重金属 → 有害垃圾
    //   普通干电池现在多数城市归其他垃圾（口径差异，报告里单独讨论）
    const int nodeBattery = addQuestion(
        Attr::Battery, "电池类型",
        {
            {"纽扣", leafHazardous},
            {"充电", leafHazardous},
            {"干电池", leafOther},
        });

    // 第 2 层：是否含电池
    const int nodeHasBattery = addQuestion(
        Attr::HasBattery, "是否含电池",
        {
            {"是", nodeBattery},
            {"否", nodePerishable},
        });

    // 第 1 层（根）：是否含有害物质
    const int nodeHazard = addQuestion(
        Attr::HasHazard, "是否含有害物质（汞、镉、铅或化学危险品）",
        {
            {"是", leafHazardous},
            {"否", nodeHasBattery},
        });

    root_ = nodeHazard;
}

// ---------- 分类：从根节点往下走 ----------
ClassifyResult DecisionTree::classify(const Item& item) const {
    ClassifyResult result;

    if (root_ < 0) {                      // 树没建起来，属于规则未覆盖
        result.notCovered = true;
        result.path.push_back("判断树是空的，无法判定。");
        return result;
    }

    int index = root_;
    int step = 1;

    while (true) {
        const Node& node = nodes_[index];

        // 走到叶子：得到结论
        if (node.isLeaf) {
            result.category = node.leaf;
            result.path.push_back("结论：" + toText(node.leaf));
            return result;
        }

        // 内部节点：先看这个属性有没有值
        const std::string value = attrText(node.attr, item);

        if (value == "?") {
            // 属性缺失：到此为止，明确提示补充，不能猜
            result.missingAttribute = true;
            result.missingWhat = attrName(node.attr);
            result.path.push_back("第 " + std::to_string(step) + " 步：询问「" +
                                  node.question + "」→ 该属性缺失，无法继续判断");
            return result;
        }

        // 按取值找分支
        int next = -1;
        for (const Branch& b : node.branches) {
            if (b.valueText == value) {
                next = b.child;
                break;
            }
        }

        if (next < 0) {
            // 取值有值但没有对应分支：规则没覆盖
            result.notCovered = true;
            result.path.push_back("第 " + std::to_string(step) + " 步：询问「" +
                                  node.question + "」→ 取值「" + value +
                                  "」不在任何分支里，规则未覆盖");
            return result;
        }

        result.path.push_back("第 " + std::to_string(step) + " 步：询问「" +
                              node.question + "」→ " + value);

        index = next;
        ++step;
    }
}

// ---------- 打印树结构 ----------
void DecisionTree::printNode(std::ostream& os, int index, int depth) const {
    const std::string indent(static_cast<size_t>(depth) * 4, ' ');
    const Node& node = nodes_[index];

    if (node.isLeaf) {
        os << indent << "结论：" << toText(node.leaf) << "\n";
        return;
    }

    os << indent << "询问：" << node.question << "\n";
    for (const Branch& b : node.branches) {
        const Node& child = nodes_[b.child];
        os << indent << "    " << b.valueText << " → ";
        if (child.isLeaf) {
            os << toText(child.leaf) << "\n";
        } else {
            os << "继续往下问\n";
            printNode(os, b.child, depth + 1);
        }
    }
}

void DecisionTree::printStructure(std::ostream& os) const {
    if (root_ < 0) {
        os << "判断树是空的。\n";
        return;
    }
    os << "共 " << nodeCount() << " 个节点，其中结论节点 " << leafCount() << " 个。\n";
    printNode(os, root_, 0);
}

// ---------- 统计 ----------
int DecisionTree::nodeCount() const {
    return static_cast<int>(nodes_.size());
}

int DecisionTree::leafCount() const {
    int count = 0;
    for (const Node& n : nodes_) {
        if (n.isLeaf) ++count;
    }
    return count;
}
