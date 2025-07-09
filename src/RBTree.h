#ifndef RBTREE_H
#define RBTREE_H

/// \file RBTree.h
/// General-purpose Red-Black tree implementation.
///
/// This module provides a generic Red-Black tree that can store arbitrary
/// payloads. The payload size and comparison function are specified at
/// initialization time. Payloads are stored inline at the end of each node
/// for better cache locality.

#include "FixedSizePool.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// Comparison function type for RBTree elements.
/// \param a First element to compare
/// \param b Second element to compare
/// \param context User-provided context
/// \return -1 if a < b, 0 if a == b, 1 if a > b
typedef int (*RBTreeCmp)(const void *a, const void *b, void *context);

/// Forward declaration of node structure.
struct RBTreeNode;
typedef struct RBTreeNode RBTreeNode;

/// The Red-Black tree structure.
struct RBTree {
  /// Root of the tree.
  RBTreeNode *root;
  /// Number of nodes in the tree.
  size_t size;
  /// Size of each payload in bytes.
  size_t payloadSize;
  /// Comparison function.
  RBTreeCmp cmp;
  /// User context for comparison function.
  void *cmpContext;
  /// Pool for node allocation.
  FixedSizePool nodePool;
};
typedef struct RBTree RBTree;

/// Color of a Red-Black tree node.
typedef enum { RB_BLACK = 0, RB_RED = 1 } RBColor;

/// A node in the Red-Black tree.
struct RBTreeNode {
  /// Parent node.
  RBTreeNode *parent;
  /// Left child.
  RBTreeNode *left;
  /// Right child.
  RBTreeNode *right;
  /// Node color (RED or BLACK).
  RBColor color;
  /// Payload data follows immediately after this struct.
  _Alignas(max_align_t) char data[];
};

/// Initialize a new Red-Black tree.
/// \param tree Pointer to the tree structure to initialize
/// \param payloadSize Size of each payload in bytes
/// \param cmp Comparison function for ordering elements
/// \param cmpContext User context passed to comparison function
void RBTree_init(RBTree *tree, size_t payloadSize, RBTreeCmp cmp, void *cmpContext);

/// Destroy a Red-Black tree and free all its nodes.
/// \param tree The tree to destroy
void RBTree_done(RBTree *tree);

/// Find an existing element or insert a new element into the tree. If the key is already present,
/// it is not updated.
/// \param tree The tree to insert into
/// \param payload Pointer to the payload to insert
/// \param inserted Output parameter that will be set to true if a new node was inserted. Optional.
/// \return Pointer to the found or inserted node.
RBTreeNode *RBTree_insert(RBTree *tree, const void *payload, bool *inserted);

/// Find an element in the tree.
/// \param tree The tree to search
/// \param payload Pointer to the payload to find
/// \return Pointer to the found node, or NULL if not found
RBTreeNode *RBTree_find(const RBTree *tree, const void *payload);

/// Find an element in the tree using a custom comparison function.
/// This is an advanced function that should be used carefully.
///
/// \param tree The tree to search
/// \param key Pointer to the payload to find
/// \param cmp Comparison function that takes (key, payload, context) and returns -1, 0, 1.
/// \return Pointer to the found node, or NULL if not found
RBTreeNode *RBTree_findWithCmp(
    const RBTree *tree,
    const void *key,
    int (*cmp)(const void *key, const void *payload, void *context),
    void *context);

/// Remove a node from the tree.
/// \param tree The tree to remove from
/// \param node The node to remove
/// \return true if element was removed, false if not found
void RBTree_removeNode(RBTree *tree, RBTreeNode *node);

/// Get the number of elements in the tree.
/// \param tree The tree to query
/// \return Number of elements
size_t RBTree_size(const RBTree *tree);

/// Check if the tree is empty.
/// \param tree The tree to check
/// \return true if empty, false otherwise
bool RBTree_isEmpty(const RBTree *tree);

/// Clear all elements from the tree.
/// \param tree The tree to clear
void RBTree_clear(RBTree *tree);

/// Get the first element (minimum) in the tree.
/// \param tree The tree to search
/// \return Node pointer to the first element, or NULL if empty
RBTreeNode *RBTree_first(const RBTree *tree);

/// Get the last element (maximum) in the tree.
/// \param tree The tree to search
/// \return Node pointer to the last element, or NULL if empty
RBTreeNode *RBTree_last(const RBTree *tree);

/// Get the next element in order.
/// \param node Current node
/// \return Next node in order, or NULL if at end
RBTreeNode *RBTree_next(RBTreeNode *node);

/// Get the previous element in order.
/// \param node Current node
/// \return Previous node in order, or NULL if at beginning
RBTreeNode *RBTree_prev(RBTreeNode *node);

/// Get the payload from a node.
/// \param node The node
/// \return Pointer to the payload.
// void *RBTree_nodeData(RBTreeNode *node);
static inline void *RBTree_nodeData(RBTreeNode *node) {
  return node->data;
}

/// Find the first element not less than the given value (lower bound).
/// \param tree The tree to search
/// \param payload The value to search for
/// \return Node pointer to the found element or NULL
RBTreeNode *RBTree_lowerBound(const RBTree *tree, const void *payload);

/// Find the first element greater than the given value (upper bound).
/// \param tree The tree to search
/// \param payload The value to search for
/// \return Node pointer to the found element or NULL
RBTreeNode *RBTree_upperBound(const RBTree *tree, const void *payload);

#endif // RBTREE_H
