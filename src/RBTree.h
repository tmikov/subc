#ifndef RBTREE_H
#define RBTREE_H

/// \file RBTree.h
/// General-purpose Red-Black tree implementation.
///
/// This module provides a generic Red-Black tree that can store arbitrary
/// payloads. The payload size and comparison function are specified at
/// initialization time. Payloads are stored inline at the end of each node
/// for better cache locality.
///
/// A node pointer stays valid until that node is removed or the tree is cleared or destroyed;
/// inserting or removing other nodes does not move it.
///
/// The payload of a node may be modified through RBTree_nodeData(), but only in ways that do not
/// change how it compares with the other payloads: the tree is not re-sorted, so a change of the
/// order breaks every later search and the iteration order.

#include "FixedSizePool.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/// Comparison function type for RBTree elements.
///
/// The tree always passes the searched or inserted value as \p a and the payload of a node in the
/// tree as \p b. It must define a strict weak order, and the order of the payloads in the tree
/// must not change while they are in it (see RBTree_nodeData()).
///
/// \param a the value being searched for or inserted
/// \param b the payload of a node in the tree
/// \param context the user-provided context
/// \return a negative value if a < b, 0 if a == b, a positive value if a > b
typedef int (*RBTreeCmp)(const void *a, const void *b, void *context);

/// Forward declaration of node structure.
struct RBTreeNode;
typedef struct RBTreeNode RBTreeNode;

/// The Red-Black tree structure. All fields are private: use the functions below.
struct RBTree {
  /// Root of the tree.
  RBTreeNode *root_;
  /// Number of nodes in the tree.
  size_t size_;
  /// Size of each payload in bytes.
  size_t payloadSize_;
  /// Comparison function.
  RBTreeCmp cmp_;
  /// User context for comparison function.
  void *cmpContext_;
  /// Pool for node allocation.
  FixedSizePool nodePool_;
};
typedef struct RBTree RBTree;

/// Color of a Red-Black tree node.
typedef enum { RB_BLACK = 0, RB_RED = 1 } RBColor;

/// A node in the Red-Black tree. All fields are private: use RBTree_nodeData() to reach the
/// payload and RBTree_next()/RBTree_prev() to walk the tree.
struct RBTreeNode {
  /// Parent node, NULL for the root.
  RBTreeNode *parent_;
  /// Left child.
  RBTreeNode *left_;
  /// Right child.
  RBTreeNode *right_;
  /// Node color (RED or BLACK).
  RBColor color_;
  /// Payload data follows immediately after this struct.
  _Alignas(max_align_t) char data_[];
};

/// Initialize a new, empty Red-Black tree. No memory is allocated until the first insertion.
/// \param tree Pointer to the tree structure to initialize, must not be NULL
/// \param payloadSize Size of each payload in bytes, must be greater than 0. A size so large that a
///   chunk of nodes would not fit in half of the address space aborts, like a failed allocation
///   (such a chunk could never be allocated).
/// \param cmp Comparison function for ordering elements, must not be NULL
/// \param cmpContext User context passed to comparison function
void RBTree_init(RBTree *tree, size_t payloadSize, RBTreeCmp cmp, void *cmpContext);

/// Destroy a Red-Black tree and free all its nodes, invalidating every node pointer.
///
/// The tree is left empty, so calling RBTree_done() again is harmless.
///
/// \param tree The tree to destroy, must not be NULL
void RBTree_done(RBTree *tree);

/// Find an existing element or insert a new element into the tree. If the key is already present,
/// it is not updated.
/// \param tree The tree to insert into, must not be NULL
/// \param payload Pointer to the payload to insert, must not be NULL. payloadSize bytes are copied
///   into the new node.
/// \param inserted Output parameter that will be set to true if a new node was inserted. Optional.
/// \return Pointer to the found or inserted node.
RBTreeNode *RBTree_insert(RBTree *tree, const void *payload, bool *inserted);

/// Find an element in the tree.
/// \param tree The tree to search, must not be NULL
/// \param payload Pointer to the payload to find, must not be NULL
/// \return Pointer to the found node, or NULL if not found
RBTreeNode *RBTree_find(const RBTree *tree, const void *payload);

/// Find an element in the tree using a custom comparison function, which allows searching with a
/// key of a different type than the payload.
///
/// \p cmp must be consistent with the order of the tree: in tree order, the payloads that \p key
/// compares less than must all come after the payloads it compares greater than.
///
/// \param tree The tree to search, must not be NULL
/// \param key Pointer to the key to find, must not be NULL. It is passed to \p cmp as its first
///   argument.
/// \param cmp Comparison function, must not be NULL. It is called as cmp(key, payload, context)
///   and returns a negative value, 0 or a positive value if key is less than, equal to or greater
///   than payload.
/// \param context User context passed to \p cmp as its third argument
/// \return Pointer to the found node, or NULL if not found
RBTreeNode *RBTree_findWithCmp(const RBTree *tree, const void *key, RBTreeCmp cmp, void *context);

/// Remove a node from the tree and free it, invalidating \p node.
/// \param tree The tree to remove from, must not be NULL
/// \param node The node to remove, must not be NULL and must belong to \p tree
void RBTree_removeNode(RBTree *tree, RBTreeNode *node);

/// Get the number of elements in the tree.
/// \param tree The tree to query, must not be NULL
/// \return Number of elements
size_t RBTree_size(const RBTree *tree);

/// Check if the tree is empty.
/// \param tree The tree to check, must not be NULL
/// \return true if empty, false otherwise
bool RBTree_isEmpty(const RBTree *tree);

/// Remove and free all elements of the tree, invalidating every node pointer. The tree remains
/// initialized and can be inserted into again.
/// \param tree The tree to clear, must not be NULL
void RBTree_clear(RBTree *tree);

/// Get the first element (minimum) in the tree.
/// \param tree The tree to search, must not be NULL
/// \return Node pointer to the first element, or NULL if empty
RBTreeNode *RBTree_first(const RBTree *tree);

/// Get the last element (maximum) in the tree.
/// \param tree The tree to search, must not be NULL
/// \return Node pointer to the last element, or NULL if empty
RBTreeNode *RBTree_last(const RBTree *tree);

/// Get the next element in order.
/// \param node Current node, must not be NULL
/// \return Next node in order, or NULL if at end
RBTreeNode *RBTree_next(RBTreeNode *node);

/// Get the previous element in order.
/// \param node Current node, must not be NULL
/// \return Previous node in order, or NULL if at beginning
RBTreeNode *RBTree_prev(RBTreeNode *node);

/// Get the payload from a node.
///
/// The payload may be modified, but only in ways that keep its order relative to the other
/// payloads in the tree: the tree is not re-sorted, so for example changing a key breaks later
/// searches and the iteration order.
///
/// \param node The node, must not be NULL
/// \return Pointer to the payload, aligned to max_align_t.
static inline void *RBTree_nodeData(RBTreeNode *node) {
  assert(node && "node must not be NULL");
  return node->data_;
}

/// Find the first element not less than the given value (lower bound).
/// \param tree The tree to search, must not be NULL
/// \param payload The value to search for, must not be NULL
/// \return Node pointer to the found element or NULL
RBTreeNode *RBTree_lowerBound(const RBTree *tree, const void *payload);

/// Find the first element greater than the given value (upper bound).
/// \param tree The tree to search, must not be NULL
/// \param payload The value to search for, must not be NULL
/// \return Node pointer to the found element or NULL
RBTreeNode *RBTree_upperBound(const RBTree *tree, const void *payload);

#endif // RBTREE_H
