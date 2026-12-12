#pragma once

template <typename T>
class AVLTree {
private:
    struct Node {
        T data;
        Node* left;
        Node* right;
        int height;

        explicit Node(const T& val)
            : data(val), left(nullptr), right(nullptr), height(0) {}
    };

    Node* root;
    int treeSize;

    // פונקציות עזר לגבהים ואיזון
    int getHeight(Node* node) const {
        return node ? node->height : -1;
    }

    int maxInt(int a, int b) const {
        return (a > b) ? a : b;
    }

    void updateHeight(Node* node) {
        if (node) {
            node->height = 1 + maxInt(getHeight(node->left), getHeight(node->right));
        }
    }

    int getBalance(Node* node) const {
        return node ? getHeight(node->left) - getHeight(node->right) : 0;
    }

    // גלגולים (Rotations)
    Node* rotateRight(Node* y) {
        Node* x = y->left;
        Node* T2 = x->right;

        x->right = y;
        y->left = T2;

        updateHeight(y);
        updateHeight(x);
        return x;
    }

    Node* rotateLeft(Node* x) {
        Node* y = x->right;
        Node* T2 = y->left;

        y->left = x;
        x->right = T2;

        updateHeight(x);
        updateHeight(y);
        return y;
    }

    // איזון צומת לאחר הכנסה או מחיקה (מטפל ב-LL, LR, RR, RL)
    Node* rebalance(Node* node) {
        updateHeight(node);
        int bf = getBalance(node);

        // תת-עץ שמאלי כבד מדי
        if (bf > 1) {
            if (getBalance(node->left) < 0) { // מקרה LR
                node->left = rotateLeft(node->left);
            }
            return rotateRight(node); // מקרה LL
        }

        // תת-עץ ימני כבד מדי
        if (bf < -1) {
            if (getBalance(node->right) > 0) { // מקרה RL
                node->right = rotateRight(node->right);
            }
            return rotateLeft(node); // מקרה RR
        }

        return node;
    }

    // הכנסה רקורסיבית
    Node* insertNode(Node* node, const T& value, bool& inserted) {
        if (!node) {
            inserted = true;
            return new Node(value);
        }

        if (value < node->data) {
            node->left = insertNode(node->left, value, inserted);
        } else if (node->data < value) {
            node->right = insertNode(node->right, value, inserted);
        } else {
            // האיבר כבר קיים בעץ - לא מכניסים כפילויות
            inserted = false;
            return node;
        }

        return rebalance(node);
    }

    Node* getMinNode(Node* node) const {
        Node* current = node;
        while (current && current->left) {
            current = current->left;
        }
        return current;
    }

    // מחיקה רקורסיבית
    Node* removeNode(Node* node, const T& value, bool& removed) {
        if (!node) {
            return nullptr;
        }

        if (value < node->data) {
            node->left = removeNode(node->left, value, removed);
        } else if (node->data < value) {
            node->right = removeNode(node->right, value, removed);
        } else {
            removed = true;

            // מקרה 1 ו-2: עלה או צומת עם בן יחיד
            if (!node->left || !node->right) {
                Node* temp = node->left ? node->left : node->right;
                delete node;
                return temp;
            }

            // מקרה 3: צומת עם שני בנים - החלפה עם העוקב (המינימום בתת-העץ הימני)
            Node* successor = getMinNode(node->right);
            node->data = successor->data;
            bool dummy = false;
            node->right = removeNode(node->right, successor->data, dummy);
        }

        return rebalance(node);
    }

    // פונקציות עזר לניהול זיכרון
    void clearNodes(Node* node) {
        if (!node) return;
        clearNodes(node->left);
        clearNodes(node->right);
        delete node;
    }

    Node* cloneNodes(Node* node) const {
        if (!node) return nullptr;
        Node* newNode = new Node(node->data);
        newNode->height = node->height;
        newNode->left = cloneNodes(node->left);
        newNode->right = cloneNodes(node->right);
        return newNode;
    }

public:
    // 1. יצירת עץ ריק
    AVLTree() : root(nullptr), treeSize(0) {}

    // בנאי העתקה והשמה (Rule of Three) למניעת דליפות או מחיקה כפולה
    AVLTree(const AVLTree& other)
        : root(cloneNodes(other.root)), treeSize(other.treeSize) {}

    AVLTree& operator=(const AVLTree& other) {
        if (this != &other) {
            Node* newRoot = cloneNodes(other.root);
            clearNodes(root);
            root = newRoot;
            treeSize = other.treeSize;
        }
        return *this;
    }

    ~AVLTree() {
        clearNodes(root);
    }

    // 2. הכנסה לעץ - מחזיר true אם הוכנס, false אם כבר קיים
    bool insert(const T& value) {
        bool inserted = false;
        root = insertNode(root, value, inserted);
        if (inserted) {
            ++treeSize;
        }
        return inserted;
    }

    // 3. הוצאה (מחיקה) מהעץ - מחזיר true אם נמחק, false אם לא נמצא
    bool remove(const T& value) {
        bool removed = false;
        root = removeNode(root, value, removed);
        if (removed) {
            --treeSize;
        }
        return removed;
    }

    // 4. חיפוש בעץ - מחזיר מצביע לאיבר (או nullptr אם לא קיים)
    T* find(const T& value) {
        Node* current = root;
        while (current) {
            if (value < current->data) {
                current = current->left;
            } else if (current->data < value) {
                current = current->right;
            } else {
                return &(current->data);
            }
        }
        return nullptr;
    }

    const T* find(const T& value) const {
        Node* current = root;
        while (current) {
            if (value < current->data) {
                current = current->left;
            } else if (current->data < value) {
                current = current->right;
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
        clearNodes(root);
        root = nullptr;
        treeSize = 0;
    }
};
