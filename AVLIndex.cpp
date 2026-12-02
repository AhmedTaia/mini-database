// Teya - F5
#include "AVLIndex.h"
#include "Record.h"
#include <iostream>

using namespace std;

// a bigger tree won't fit on the screen
const int MAX_NODES_TO_DRAW = 40;

AVLIndex::AVLIndex(int fieldNumber) : Index(fieldNumber)
{
    root = nullptr;
    nodeCount = 0;
}

AVLIndex::~AVLIndex()
{
    destroy(root);
}

void AVLIndex::destroy(AVLNode* n)
{
    if (n == nullptr)
        return;
    destroy(n->left);
    destroy(n->right);
    delete n;
}

string AVLIndex::getType() const
{
    return "AVL";
}

bool AVLIndex::supportsOrder() const
{
    return true;
}

// ---- balancing helpers ----

int AVLIndex::height(AVLNode* n) const
{
    if (n == nullptr)
        return 0;
    return n->height;
}

int AVLIndex::balanceFactor(AVLNode* n) const
{
    return height(n->left) - height(n->right);
}

void AVLIndex::updateHeight(AVLNode* n)
{
    int l = height(n->left);
    int r = height(n->right);
    n->height = 1 + (l > r ? l : r);
}

// right rotation: x (y's left child) goes up, y goes down to the right,
// and x's right subtree moves to be y's left
//       y              x
//     x   C    -->   A   y
//   A   B              B   C
AVLNode* AVLIndex::rotateRight(AVLNode* y)
{
    AVLNode* x = y->left;
    y->left = x->right;
    x->right = y;
    updateHeight(y);   // y is under x now so we update it first
    updateHeight(x);
    return x;
}

AVLNode* AVLIndex::rotateLeft(AVLNode* x)
{
    AVLNode* y = x->right;
    x->right = y->left;
    y->left = x;
    updateHeight(x);
    updateHeight(y);
    return y;
}

// the 4 cases from the lecture (LL, LR, RR, RL).
// we call this on every node on the way back up after insert/delete
AVLNode* AVLIndex::rebalance(AVLNode* n)
{
    updateHeight(n);
    int bf = balanceFactor(n);

    if (bf > 1)   // left side too tall
    {
        if (balanceFactor(n->left) < 0)       // LR case
            n->left = rotateLeft(n->left);
        return rotateRight(n);                // LL case
    }
    if (bf < -1)  // right side too tall
    {
        if (balanceFactor(n->right) > 0)      // RL case
            n->right = rotateRight(n->right);
        return rotateLeft(n);                 // RR case
    }
    return n;
}

// ---- insert / remove ----

AVLNode* AVLIndex::insertNode(AVLNode* n, const Key& key, int id)
{
    if (n == nullptr)
    {
        AVLNode* node = new AVLNode;
        node->key = key;
        node->ids.push_back(id);
        node->left = nullptr;
        node->right = nullptr;
        node->height = 1;
        nodeCount++;
        return node;
    }
    if (key < n->key)
        n->left = insertNode(n->left, key, id);
    else if (key > n->key)
        n->right = insertNode(n->right, key, id);
    else
    {
        n->ids.push_back(id);   // same value, just add the id (tree doesn't change)
        return n;
    }
    return rebalance(n);
}

void AVLIndex::insert(const Key& key, int id)
{
    root = insertNode(root, key, id);
}

// removes one record id. we only delete the node when it has no ids left
AVLNode* AVLIndex::removeId(AVLNode* n, const Key& key, int id)
{
    if (n == nullptr)
        return nullptr;
    if (key < n->key)
        n->left = removeId(n->left, key, id);
    else if (key > n->key)
        n->right = removeId(n->right, key, id);
    else
    {
        for (int i = 0; i < (int)n->ids.size(); i++)
        {
            if (n->ids[i] == id)
            {
                n->ids.erase(n->ids.begin() + i);
                break;
            }
        }
        if (n->ids.empty())
            return deleteNode(n, key);
        return n;
    }
    return rebalance(n);
}

// normal BST delete, then rebalance
AVLNode* AVLIndex::deleteNode(AVLNode* n, const Key& key)
{
    if (n == nullptr)
        return nullptr;
    if (key < n->key)
        n->left = deleteNode(n->left, key);
    else if (key > n->key)
        n->right = deleteNode(n->right, key);
    else
    {
        if (n->left == nullptr || n->right == nullptr)
        {
            AVLNode* child = (n->left != nullptr) ? n->left : n->right;
            delete n;
            nodeCount--;
            return child;
        }
        // two children: copy the smallest node from the right side
        // into here, then delete that one instead
        AVLNode* successor = n->right;
        while (successor->left != nullptr)
            successor = successor->left;
        n->key = successor->key;
        n->ids = successor->ids;
        n->right = deleteNode(n->right, successor->key);
    }
    return rebalance(n);
}

void AVLIndex::remove(const Key& key, int id)
{
    root = removeId(root, key, id);
}

// ---- searches ----

vector<int> AVLIndex::findEqual(const Key& key) const
{
    AVLNode* cur = root;
    while (cur != nullptr)
    {
        if (key < cur->key)
            cur = cur->left;
        else if (key > cur->key)
            cur = cur->right;
        else
            return cur->ids;
    }
    return vector<int>();
}

// in-order walk, but we skip the sides that can't be in the range
// so we don't visit the whole tree
void AVLIndex::collectRange(AVLNode* n, const Key& low, const Key& high, bool hasLow, bool hasHigh, vector<int>& out) const
{
    if (n == nullptr)
        return;
    bool aboveLow = !hasLow || n->key >= low;
    bool belowHigh = !hasHigh || n->key <= high;

    if (aboveLow)   // only go left if we're not already below low
        collectRange(n->left, low, high, hasLow, hasHigh, out);
    if (aboveLow && belowHigh)
    {
        for (int i = 0; i < (int)n->ids.size(); i++)
            out.push_back(n->ids[i]);
    }
    if (belowHigh)
        collectRange(n->right, low, high, hasLow, hasHigh, out);
}

vector<int> AVLIndex::findRange(const Key& low, const Key& high, bool hasLow, bool hasHigh) const
{
    vector<int> out;
    collectRange(root, low, high, hasLow, hasHigh, out);
    return out;
}

// ascending = left, node, right. descending = right, node, left.
// limit = stop after this many ids (-1 means no limit). top-k uses it
// so we stop early instead of going through the whole tree
void AVLIndex::inOrder(AVLNode* n, bool ascending, int limit, vector<int>& out) const
{
    if (n == nullptr || (limit >= 0 && (int)out.size() >= limit))
        return;
    inOrder(ascending ? n->left : n->right, ascending, limit, out);
    for (int i = 0; i < (int)n->ids.size(); i++)
    {
        if (limit >= 0 && (int)out.size() >= limit)
            return;
        out.push_back(n->ids[i]);
    }
    inOrder(ascending ? n->right : n->left, ascending, limit, out);
}

vector<int> AVLIndex::sortedAll(bool ascending) const
{
    vector<int> out;
    inOrder(root, ascending, -1, out);
    return out;
}

vector<int> AVLIndex::firstK(int k, bool lowest) const
{
    vector<int> out;
    inOrder(root, lowest, k, out);
    return out;
}

// min is the leftmost node and max is the rightmost one.
// we return all the ids there since many records can have the same min
vector<int> AVLIndex::minRecords() const
{
    if (root == nullptr)
        return vector<int>();
    AVLNode* cur = root;
    while (cur->left != nullptr)
        cur = cur->left;
    return cur->ids;
}

vector<int> AVLIndex::maxRecords() const
{
    if (root == nullptr)
        return vector<int>();
    AVLNode* cur = root;
    while (cur->right != nullptr)
        cur = cur->right;
    return cur->ids;
}

// ---- info / display ----

int AVLIndex::distinctKeys() const
{
    return nodeCount;
}

int AVLIndex::getHeight() const
{
    return height(root);
}

// checks every node so the stats can show the tree is really balanced
bool AVLIndex::checkBalanced(AVLNode* n) const
{
    if (n == nullptr)
        return true;
    int bf = balanceFactor(n);
    if (bf > 1 || bf < -1)
        return false;
    return checkBalanced(n->left) && checkBalanced(n->right);
}

void AVLIndex::printStats() const
{
    cout << "AVL index on " << FIELD_NAMES[field] << ": height " << getHeight()
         << ", " << nodeCount << " nodes (distinct values), balanced: "
         << (checkBalanced(root) ? "yes" : "NO") << endl;
}

// prints the tree on its side: root on the left, right side on top.
// each node shows value (how many records)
void AVLIndex::printSideways(AVLNode* n, int depth) const
{
    if (n == nullptr)
        return;
    printSideways(n->right, depth + 1);
    cout << string(depth * 6, ' ') << n->key.toString() << " (" << n->ids.size() << ")" << endl;
    printSideways(n->left, depth + 1);
}

void AVLIndex::printStructure() const
{
    printStats();
    if (root == nullptr)
    {
        cout << "(empty tree)" << endl;
        return;
    }
    if (nodeCount > MAX_NODES_TO_DRAW)
    {
        cout << "Tree has " << nodeCount << " nodes, too big to draw (limit "
             << MAX_NODES_TO_DRAW << "). Try an index on a field with fewer values, e.g. HomeTeam." << endl;
        return;
    }
    cout << "Tree (turn your head left: root is on the left, right child is above):" << endl;
    printSideways(root, 0);
}
