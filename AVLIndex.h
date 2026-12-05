// Teya - F5
#ifndef AVLINDEX_H
#define AVLINDEX_H

#include "Index.h"

// one node of the AVL tree. same idea as the hash index: one node for
// each different value and all the IDs with that value go in ids.
// this way duplicates don't mess up the left < node < right rule.
struct AVLNode
{
    Key key;
    std::vector<int> ids;
    AVLNode* left;
    AVLNode* right;
    int height;   // a leaf has height 1
};

// AVLIndex is an index made with our own AVL tree (a BST that keeps
// itself balanced). Because the values are in order it can also do
// range, sorted, min/max and top-k, not just exact match.
// After every insert and delete we go back up the tree and rotate any
// node whose balance became 2 or -2, so the height stays around log n.
class AVLIndex : public Index
{
private:
    AVLNode* root;
    int nodeCount;

    int height(AVLNode* n) const;
    int balanceFactor(AVLNode* n) const;
    void updateHeight(AVLNode* n);
    AVLNode* rotateRight(AVLNode* y);
    AVLNode* rotateLeft(AVLNode* x);
    AVLNode* rebalance(AVLNode* n);

    AVLNode* insertNode(AVLNode* n, const Key& key, int id);
    AVLNode* removeId(AVLNode* n, const Key& key, int id);
    AVLNode* deleteNode(AVLNode* n, const Key& key);
    void destroy(AVLNode* n);

    void collectRange(AVLNode* n, const Key& low, const Key& high, bool hasLow, bool hasHigh, std::vector<int>& out) const;
    void inOrder(AVLNode* n, bool ascending, int limit, std::vector<int>& out) const;
    void printSideways(AVLNode* n, int depth) const;
    bool checkBalanced(AVLNode* n) const;

public:
    AVLIndex(int fieldNumber);
    ~AVLIndex();

    std::string getType() const;
    void insert(const Key& key, int id);
    void remove(const Key& key, int id);
    std::vector<int> findEqual(const Key& key) const;
    int distinctKeys() const;
    void printStats() const;

    bool supportsOrder() const;
    std::vector<int> findRange(const Key& low, const Key& high, bool hasLow, bool hasHigh) const;
    std::vector<int> sortedAll(bool ascending) const;
    std::vector<int> firstK(int k, bool lowest) const;
    std::vector<int> minRecords() const;
    std::vector<int> maxRecords() const;
    void printStructure() const;

    int getHeight() const;
};

#endif
