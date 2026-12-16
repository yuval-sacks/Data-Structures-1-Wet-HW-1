#pragma once

#include <memory>
#include <utility>
#include <cstdint>
#include <ostream>

struct TreeTelemetry {
    uint64_t nodesVisitedSearch = 0;
    uint64_t nodesVisitedUpdate = 0;
    uint64_t singleRotations = 0;
    uint64_t balancingPointerChanges = 0;
    uint64_t ordinaryPointerChanges = 0;
    uint64_t heightUpdates = 0;
    int currentHeight = -1;
    int maxObservedHeight = -1;

    void reset() {
        nodesVisitedSearch = 0;
        nodesVisitedUpdate = 0;
        singleRotations = 0;
        balancingPointerChanges = 0;
        ordinaryPointerChanges = 0;
        heightUpdates = 0;
        currentHeight = -1;
        maxObservedHeight = -1;
    }
};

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
    mutable TreeTelemetry metrics;

    static int maxInt(int a, int b) {
        return (a > b) ? a : b;
    }

    int getHeight(const Node* node) const {
        return node ? node->height : -1;
    }

    int getBalance(const Node* node) const {
        return node ? getHeight(node->left.get()) - getHeight(node->right.get()) : 0;
    }

    void updateHeight(Node* node) {
        if (!node) return;
        int newHeight = 1 + maxInt(getHeight(node->left.get()), getHeight(node->right.get()));
        if (newHeight != node->height) {
            node->height = newHeight;
            ++metrics.heightUpdates;
        }
    }

    void refreshTreeHeights() {
        metrics.currentHeight = getHeight(root.get());
        if (metrics.currentHeight > metrics.maxObservedHeight) {
            metrics.maxObservedHeight = metrics.currentHeight;
        }
    }

    // גלגול ימינה עם עדכון parent וספירת שינויי מצביעי אב-בן (רק כאשר new_ptr != old_ptr)
    std::unique_ptr<Node> rotateRight(std::unique_ptr<Node> y) {
        ++metrics.singleRotations;

        Node* origParent = y->parent;
        Node* oldY = y.get();
        std::unique_ptr<Node> x = std::move(y->left);
        Node* oldX = x.get();
        std::unique_ptr<Node> T2 = std::move(x->right);
        Node* oldT2 = T2.get();

        if (T2) {
            T2->parent = oldY;
        }
        if (oldT2 != oldX) {
            ++metrics.balancingPointerChanges;
        }
        y->left = std::move(T2);

        y->parent = oldX;
        if (oldY != oldT2) {
            ++metrics.balancingPointerChanges;
        }
        x->right = std::move(y);
        x->parent = origParent;

        updateHeight(x->right.get());
        updateHeight(x.get());
        return x;
    }

    // גלגול שמאלה עם עדכון parent וספירת שינויי מצביעי אב-בן (רק כאשר new_ptr != old_ptr)
    std::unique_ptr<Node> rotateLeft(std::unique_ptr<Node> x) {
        ++metrics.singleRotations;

        Node* origParent = x->parent;
        Node* oldX = x.get();
        std::unique_ptr<Node> y = std::move(x->right);
        Node* oldY = y.get();
        std::unique_ptr<Node> T2 = std::move(y->left);
        Node* oldT2 = T2.get();

        if (T2) {
            T2->parent = oldX;
        }
        if (oldT2 != oldY) {
            ++metrics.balancingPointerChanges;
        }
        x->right = std::move(T2);

        x->parent = oldY;
        if (oldX != oldT2) {
            ++metrics.balancingPointerChanges;
        }
        y->left = std::move(x);
        y->parent = origParent;

        updateHeight(y->left.get());
        updateHeight(y.get());
        return y;
    }

    std::unique_ptr<Node> rebalance(std::unique_ptr<Node> node, bool& rotatedHere) {
        rotatedHere = false;
        updateHeight(node.get());
        int bf = getBalance(node.get());

        if (bf > 1) {
            if (getBalance(node->left.get()) < 0) { // LR
                Node* oldLeft = node->left.get();
                node->left = rotateLeft(std::move(node->left));
                if (node->left.get() != oldLeft) {
                    ++metrics.balancingPointerChanges;
                }
            }
            rotatedHere = true;
            return rotateRight(std::move(node)); // LL
        }

        if (bf < -1) {
            if (getBalance(node->right.get()) > 0) { // RL
                Node* oldRight = node->right.get();
                node->right = rotateRight(std::move(node->right));
                if (node->right.get() != oldRight) {
                    ++metrics.balancingPointerChanges;
                }
            }
            rotatedHere = true;
            return rotateLeft(std::move(node)); // RR
        }

        return node;
    }

    // הכנסה או עדכון במקום (אם המפתח כבר קיים)
    std::unique_ptr<Node> insertNode(std::unique_ptr<Node> node,
                                     Node* parentNode,
                                     const T& value,
                                     bool& insertedNew,
                                     bool& pendingOrdinaryPtr,
                                     bool& rotatedHere) {
        if (!node) {
            insertedNew = true;
            pendingOrdinaryPtr = true;
            rotatedHere = false;
            return std::unique_ptr<Node>(new Node(value, parentNode));
        }

        ++metrics.nodesVisitedUpdate;

        if (value < node->data) {
            Node* oldLeft = node->left.get();
            bool childRotated = false;
            node->left = insertNode(std::move(node->left), node.get(), value, insertedNew, pendingOrdinaryPtr, childRotated);
            if (node->left.get() != oldLeft) {
                if (childRotated) {
                    ++metrics.balancingPointerChanges;
                } else if (pendingOrdinaryPtr) {
                    ++metrics.ordinaryPointerChanges;
                    pendingOrdinaryPtr = false;
                }
            }
        } else if (node->data < value) {
            Node* oldRight = node->right.get();
            bool childRotated = false;
            node->right = insertNode(std::move(node->right), node.get(), value, insertedNew, pendingOrdinaryPtr, childRotated);
            if (node->right.get() != oldRight) {
                if (childRotated) {
                    ++metrics.balancingPointerChanges;
                } else if (pendingOrdinaryPtr) {
                    ++metrics.ordinaryPointerChanges;
                    pendingOrdinaryPtr = false;
                }
            }
        } else {
            // מפתח כבר קיים -> עדכון הנתונים במקום ללא צומת כפול
            node->data = value;
            insertedNew = false;
            pendingOrdinaryPtr = false;
            rotatedHere = false;
            return node;
        }

        return rebalance(std::move(node), rotatedHere);
    }

    Node* getMinNode(Node* node) const {
        Node* current = node;
        while (current && current->left) {
            ++metrics.nodesVisitedUpdate;
            current = current->left.get();
        }
        return current;
    }

    std::unique_ptr<Node> removeNode(std::unique_ptr<Node> node,
                                     const T& value,
                                     bool& removed,
                                     bool& pendingOrdinaryPtr,
                                     bool& rotatedHere) {
        if (!node) {
            rotatedHere = false;
            return nullptr;
        }

        ++metrics.nodesVisitedUpdate;

        if (value < node->data) {
            Node* oldLeft = node->left.get();
            bool childRotated = false;
            node->left = removeNode(std::move(node->left), value, removed, pendingOrdinaryPtr, childRotated);
            if (node->left.get() != oldLeft) {
                if (childRotated) {
                    ++metrics.balancingPointerChanges;
                } else if (pendingOrdinaryPtr) {
                    ++metrics.ordinaryPointerChanges;
                    pendingOrdinaryPtr = false;
                }
            }
        } else if (node->data < value) {
            Node* oldRight = node->right.get();
            bool childRotated = false;
            node->right = removeNode(std::move(node->right), value, removed, pendingOrdinaryPtr, childRotated);
            if (node->right.get() != oldRight) {
                if (childRotated) {
                    ++metrics.balancingPointerChanges;
                } else if (pendingOrdinaryPtr) {
                    ++metrics.ordinaryPointerChanges;
                    pendingOrdinaryPtr = false;
                }
            }
        } else {
            removed = true;

            // מקרה 1 ו-2: עלה או צומת עם בן יחיד
            if (!node->left || !node->right) {
                std::unique_ptr<Node> temp = node->left ? std::move(node->left) : std::move(node->right);
                if (temp) {
                    temp->parent = node->parent;
                }
                pendingOrdinaryPtr = true;
                rotatedHere = false;
                return temp;
            }

            // מקרה 3: צומת עם שני בנים -> העתקת ערך העוקב ומחיקתו מתת-העץ הימני
            ++metrics.nodesVisitedUpdate;
            Node* successor = getMinNode(node->right.get());
            node->data = successor->data;

            Node* oldRight = node->right.get();
            bool dummyRemoved = false;
            bool childRotated = false;
            node->right = removeNode(std::move(node->right), node->data, dummyRemoved, pendingOrdinaryPtr, childRotated);
            if (node->right.get() != oldRight) {
                if (childRotated) {
                    ++metrics.balancingPointerChanges;
                } else if (pendingOrdinaryPtr) {
                    ++metrics.ordinaryPointerChanges;
                    pendingOrdinaryPtr = false;
                }
            }
        }

        return rebalance(std::move(node), rotatedHere);
    }

    std::unique_ptr<Node> cloneNodes(const Node* node, Node* parentNode) const {
        if (!node) return nullptr;
        std::unique_ptr<Node> newNode(new Node(node->data, parentNode));
        newNode->height = node->height;
        newNode->left = cloneNodes(node->left.get(), newNode.get());
        newNode->right = cloneNodes(node->right.get(), newNode.get());
        return newNode;
    }

    template <typename Serializer>
    void writeNodeJson(std::ostream& out, const Node* node, Serializer serializeData) const {
        if (!node) {
            out << "null";
            return;
        }
        out << "{";
        serializeData(out, node->data);
        out << ",\"height\":" << node->height
            << ",\"bf\":" << getBalance(node)
            << ",\"parent\":" << (node->parent ? static_cast<long long>(node->parent->data.getLicensePlate()) : -1LL)
            << ",\"left\":";
        writeNodeJson(out, node->left.get(), serializeData);
        out << ",\"right\":";
        writeNodeJson(out, node->right.get(), serializeData);
        out << "}";
    }

public:
    AVLTree() : root(nullptr), treeSize(0) {}

    AVLTree(const AVLTree& other)
        : root(cloneNodes(other.root.get(), nullptr)), treeSize(other.treeSize), metrics(other.metrics) {}

    AVLTree& operator=(const AVLTree& other) {
        if (this != &other) {
            std::unique_ptr<Node> newRoot = cloneNodes(other.root.get(), nullptr);
            root = std::move(newRoot);
            treeSize = other.treeSize;
            metrics = other.metrics;
        }
        return *this;
    }

    AVLTree(AVLTree&&) noexcept = default;
    AVLTree& operator=(AVLTree&&) noexcept = default;
    ~AVLTree() = default;

    // מחזיר true אם הוכנס צומת חדש, false אם עודכן צומת קיים
    bool insert(const T& value) {
        bool insertedNew = false;
        bool pendingOrdinaryPtr = false;
        bool rotatedHere = false;

        Node* oldRoot = root.get();
        root = insertNode(std::move(root), nullptr, value, insertedNew, pendingOrdinaryPtr, rotatedHere);
        if (root) {
            root->parent = nullptr;
        }

        if (root.get() != oldRoot) {
            if (rotatedHere) {
                ++metrics.balancingPointerChanges;
            } else if (pendingOrdinaryPtr) {
                ++metrics.ordinaryPointerChanges;
            }
        }

        if (insertedNew) {
            ++treeSize;
        }
        refreshTreeHeights();
        return insertedNew;
    }

    bool remove(const T& value) {
        bool removed = false;
        bool pendingOrdinaryPtr = false;
        bool rotatedHere = false;

        Node* oldRoot = root.get();
        root = removeNode(std::move(root), value, removed, pendingOrdinaryPtr, rotatedHere);
        if (root) {
            root->parent = nullptr;
        }

        if (root.get() != oldRoot) {
            if (rotatedHere) {
                ++metrics.balancingPointerChanges;
            } else if (pendingOrdinaryPtr) {
                ++metrics.ordinaryPointerChanges;
            }
        }

        if (removed) {
            --treeSize;
        }
        refreshTreeHeights();
        return removed;
    }

    T* find(const T& value) {
        Node* current = root.get();
        while (current) {
            ++metrics.nodesVisitedSearch;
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
            ++metrics.nodesVisitedSearch;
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

    int size() const { return treeSize; }
    bool empty() const { return treeSize == 0; }

    void clear() {
        root.reset();
        treeSize = 0;
        metrics.reset();
    }

    const TreeTelemetry& getTelemetry() const { return metrics; }

    template <typename Serializer>
    void exportTreeJson(std::ostream& out, Serializer serializeData) const {
        writeNodeJson(out, root.get(), serializeData);
    }
};