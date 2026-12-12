#pragma once

#include <memory>
#include <utility>

template <typename T>
class AVLTree {
private:
    struct Node {
        T data;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
        Node* parent; // מצביע צופה בלבד (ללא בעלות)
        int height;

        explicit Node(const T& val, Node* p = nullptr)
            : data(val), left(nullptr), right(nullptr), parent(p), height(0) {}
    };

    std::unique_ptr<Node> root;
    int treeSize;

    // פונקציות עזר לגבהים ואיזון
    int getHeight(const Node* node) const {
        return node ? node->height : -1;
    }

    int maxInt(int a, int b) const {
        return (a > b) ? a : b;
    }

    void updateHeight(Node* node) {
        if (node) {
            node->height = 1 + maxInt(getHeight(node->left.get()), getHeight(node->right.get()));
        }
    }

    int getBalance(const Node* node) const {
        return node ? getHeight(node->left.get()) - getHeight(node->right.get()) : 0;
    }

    // גלגול ימינה עם העברת בעלות (std::move) ועדכון מצביעי parent
    std::unique_ptr<Node> rotateRight(std::unique_ptr<Node> y) {
        Node* origParent = y->parent;
        std::unique_ptr<Node> x = std::move(y->left);
        std::unique_ptr<Node> T2 = std::move(x->right);

        if (T2) {
            T2->parent = y.get();
        }
        y->left = std::move(T2);

        y->parent = x.get();
        x->right = std::move(y);
        x->parent = origParent;

        updateHeight(x->right.get()); // y הישן
        updateHeight(x.get());
        return x;
    }

    // גלגול שמאלה עם העברת בעלות (std::move) ועדכון מצביעי parent
    std::unique_ptr<Node> rotateLeft(std::unique_ptr<Node> x) {
        Node* origParent = x->parent;
        std::unique_ptr<Node> y = std::move(x->right);
        std::unique_ptr<Node> T2 = std::move(y->left);

        if (T2) {
            T2->parent = x.get();
        }
        x->right = std::move(T2);

        x->parent = y.get();
        y->left = std::move(x);
        y->parent = origParent;

        updateHeight(y->left.get()); // x הישן
        updateHeight(y.get());
        return y;
    }

    // איזון צומת לאחר הכנסה או מחיקה
    std::unique_ptr<Node> rebalance(std::unique_ptr<Node> node) {
        updateHeight(node.get());
        int bf = getBalance(node.get());

        if (bf > 1) {
            if (getBalance(node->left.get()) < 0) { // מקרה LR
                node->left = rotateLeft(std::move(node->left));
            }
            return rotateRight(std::move(node)); // מקרה LL
        }

        if (bf < -1) {
            if (getBalance(node->right.get()) > 0) { // מקרה RL
                node->right = rotateRight(std::move(node->right));
            }
            return rotateLeft(std::move(node)); // מקרה RR
        }

        return node;
    }

    // הכנסה רקורסיבית תוך העברת מצביע האב כלפי מטה
    std::unique_ptr<Node> insertNode(std::unique_ptr<Node> node, Node* parentNode,
                                     const T& value, bool& inserted) {
        if (!node) {
            inserted = true;
            return std::unique_ptr<Node>(new Node(value, parentNode));
        }

        if (value < node->data) {
            node->left = insertNode(std::move(node->left), node.get(), value, inserted);
        } else if (node->data < value) {
            node->right = insertNode(std::move(node->right), node.get(), value, inserted);
        } else {
            inserted = false;
            return node;
        }

        return rebalance(std::move(node));
    }

    Node* getMinNode(Node* node) const {
        Node* current = node;
        while (current && current->left) {
            current = current->left.get();
        }
        return current;
    }

    // מחיקה רקורסיבית ועדכון מצביע האב של הבן השורד
    std::unique_ptr<Node> removeNode(std::unique_ptr<Node> node, const T& value, bool& removed) {
        if (!node) {
            return nullptr;
        }

        if (value < node->data) {
            node->left = removeNode(std::move(node->left), value, removed);
        } else if (node->data < value) {
            node->right = removeNode(std::move(node->right), value, removed);
        } else {
            removed = true;

            // מקרה 1 ו-2: עלה או צומת עם בן יחיד
            if (!node->left || !node->right) {
                std::unique_ptr<Node> temp = node->left ? std::move(node->left) : std::move(node->right);
                if (temp) {
                    temp->parent = node->parent;
                }
                return temp; // node משתחרר אוטומטית מהזיכרון
            }

            // מקרה 3: צומת עם שני בנים - החלפת ערך עם העוקב (Successor)
            Node* successor = getMinNode(node->right.get());
            node->data = std::move(successor->data);
            bool dummy = false;
            node->right = removeNode(std::move(node->right), node->data, dummy);
        }

        return rebalance(std::move(node));
    }

    // שכפול עמוק לצורך בנאי העתקה
    std::unique_ptr<Node> cloneNodes(const Node* node, Node* parentNode) const {
        if (!node) {
            return nullptr;
        }
        std::unique_ptr<Node> newNode(new Node(node->data, parentNode));
        newNode->height = node->height;
        newNode->left = cloneNodes(node->left.get(), newNode.get());
        newNode->right = cloneNodes(node->right.get(), newNode.get());
        return newNode;
    }

public:
    AVLTree() : root(nullptr), treeSize(0) {}

    // Rule of Five: העתקה עמוקה ידנית, העברה (Move) והשמדה ברירת מחדל
    AVLTree(const AVLTree& other)
        : root(cloneNodes(other.root.get(), nullptr)), treeSize(other.treeSize) {}

    AVLTree& operator=(const AVLTree& other) {
        if (this != &other) {
            std::unique_ptr<Node> newRoot = cloneNodes(other.root.get(), nullptr);
            root = std::move(newRoot);
            treeSize = other.treeSize;
        }
        return *this;
    }

    AVLTree(AVLTree&&) noexcept = default;
    AVLTree& operator=(AVLTree&&) noexcept = default;
    ~AVLTree() = default;

    bool insert(const T& value) {
        bool inserted = false;
        root = insertNode(std::move(root), nullptr, value, inserted);
        if (inserted) {
            ++treeSize;
        }
        return inserted;
    }

    bool remove(const T& value) {
        bool removed = false;
        root = removeNode(std::move(root), value, removed);
        if (removed) {
            --treeSize;
        }
        return removed;
    }

    T* find(const T& value) {
        Node* current = root.get();
        while (current) {
            if (value < current->data) {
                current = current->left.get();
            } else if (current->data < value) {
                current = current->right.get();
            } else {
                return &(current->data);
            }
        }
        return nullptr;
    }

    const T* find(const T& value) const {
        const Node* current = root.get();
        while (current) {
            if (value < current->data) {
                current = current->left.get();
            } else if (current->data < value) {
                current = current->right.get();
            } else {
                return &(current->data);
            }
        }
        return nullptr;
    }

    bool contains(const T& value) const {
        return find(value) != nullptr;
    }

    int size() const {
        return treeSize;
    }

    bool empty() const {
        return treeSize == 0;
    }

    void clear() {
        root.reset();
        treeSize = 0;
    }
};

