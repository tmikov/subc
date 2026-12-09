/// \file RBTree.c
/// Implementation of the Red-Black tree.

#include "RBTree.h"

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// Number of nodes allocated at once by the node pool.
#define NODES_PER_CHUNK 64

/// Get the payload data from a const node.
/// \param node the node, must not be NULL
/// \return pointer to the payload
static inline const void *nodeDataConst(const RBTreeNode *node) {
  return node->data_;
}

/// Get the grandparent of a node.
/// \param node the node, may be NULL
/// \return the grandparent, or NULL if \p node, its parent or its grandparent is missing
static inline RBTreeNode *grandparent(RBTreeNode *node) {
  return (node && node->parent_) ? node->parent_->parent_ : NULL;
}

/// Get the uncle of a node (the sibling of its parent).
/// \param node the node, must not be NULL
/// \return the uncle, or NULL if there is no grandparent or the uncle is missing
static inline RBTreeNode *uncle(RBTreeNode *node) {
  RBTreeNode *g = grandparent(node);
  if (!g)
    return NULL;
  return (node->parent_ == g->left_) ? g->right_ : g->left_;
}

/// Check if a node is red.
/// \param node the node, may be NULL
/// \return true if \p node is not NULL and red
static inline bool isRed(RBTreeNode *node) {
  return node && node->color_ == RB_RED;
}

/// Check if a node is black (NULL nodes are considered black).
/// \param node the node, may be NULL
/// \return true if \p node is NULL or black
static inline bool isBlack(RBTreeNode *node) {
  return !node || node->color_ == RB_BLACK;
}

/// Create a new red node with the given payload and no links.
/// \param tree the tree whose pool allocates the node
/// \param payload the payload, payloadSize_ bytes of which are copied into the node
/// \return the new node
static RBTreeNode *createNode(RBTree *tree, const void *payload) {
  RBTreeNode *node = FixedSizePool_alloc(&tree->nodePool_);

  node->parent_ = NULL;
  node->left_ = NULL;
  node->right_ = NULL;
  node->color_ = RB_RED;

  memcpy(RBTree_nodeData(node), payload, tree->payloadSize_);
  return node;
}

/// Rotate left around the given node: its right child takes its place.
/// \param tree the tree, whose root changes if \p node is the root
/// \param node the node, must have a right child
static void rotateLeft(RBTree *tree, RBTreeNode *node) {
  assert(node && node->right_);

  RBTreeNode *right = node->right_;
  node->right_ = right->left_;

  if (right->left_)
    right->left_->parent_ = node;

  right->parent_ = node->parent_;

  if (!node->parent_)
    tree->root_ = right;
  else if (node == node->parent_->left_)
    node->parent_->left_ = right;
  else
    node->parent_->right_ = right;

  right->left_ = node;
  node->parent_ = right;
}

/// Rotate right around the given node: its left child takes its place.
/// \param tree the tree, whose root changes if \p node is the root
/// \param node the node, must have a left child
static void rotateRight(RBTree *tree, RBTreeNode *node) {
  assert(node && node->left_);

  RBTreeNode *left = node->left_;
  node->left_ = left->right_;

  if (left->right_)
    left->right_->parent_ = node;

  left->parent_ = node->parent_;

  if (!node->parent_)
    tree->root_ = left;
  else if (node == node->parent_->right_)
    node->parent_->right_ = left;
  else
    node->parent_->left_ = left;

  left->right_ = node;
  node->parent_ = left;
}

/// Fix Red-Black tree violations after insertion.
/// \param tree the tree
/// \param node the newly inserted red node
static void insertFixup(RBTree *tree, RBTreeNode *node) {
  while (node != tree->root_ && isRed(node->parent_)) {
    RBTreeNode *u = uncle(node);

    if (isRed(u)) {
      // Case 1: Uncle is red
      node->parent_->color_ = RB_BLACK;
      u->color_ = RB_BLACK;
      grandparent(node)->color_ = RB_RED;
      node = grandparent(node);
    } else {
      // Uncle is black
      if (node->parent_ == grandparent(node)->left_) {
        if (node == node->parent_->right_) {
          // Case 2: Node is right child
          node = node->parent_;
          rotateLeft(tree, node);
        }
        // Case 3: Node is left child
        node->parent_->color_ = RB_BLACK;
        grandparent(node)->color_ = RB_RED;
        rotateRight(tree, grandparent(node));
      } else {
        // Mirror cases
        if (node == node->parent_->left_) {
          // Case 2: Node is left child
          node = node->parent_;
          rotateRight(tree, node);
        }
        // Case 3: Node is right child
        node->parent_->color_ = RB_BLACK;
        grandparent(node)->color_ = RB_RED;
        rotateLeft(tree, grandparent(node));
      }
    }
  }

  tree->root_->color_ = RB_BLACK;
}

/// Find a node with the given payload.
/// \param root root of the subtree to search, may be NULL
/// \param payload the value to search for, passed to \p cmp as its first argument
/// \param cmp comparison function
/// \param cmpContext context passed to \p cmp
/// \return the node comparing equal to \p payload, or NULL if there is none
static RBTreeNode *
findNode(RBTreeNode *root, const void *payload, RBTreeCmp cmp, void *cmpContext) {
  RBTreeNode *node = root;

  while (node) {
    int result = cmp(payload, nodeDataConst(node), cmpContext);
    if (result < 0)
      node = node->left_;
    else if (result > 0)
      node = node->right_;
    else
      return node;
  }

  return NULL;
}

/// Find the minimum node in a subtree.
/// \param node root of the subtree, may be NULL
/// \return the leftmost node, or NULL if \p node is NULL
static RBTreeNode *findMin(RBTreeNode *node) {
  while (node && node->left_)
    node = node->left_;
  return node;
}

/// Find the maximum node in a subtree.
/// \param node root of the subtree, may be NULL
/// \return the rightmost node, or NULL if \p node is NULL
static RBTreeNode *findMax(RBTreeNode *node) {
  while (node && node->right_)
    node = node->right_;
  return node;
}

/// Replace the subtree rooted at \p u with the subtree rooted at \p v in u's parent (or as the
/// root). Does not change the children of \p u or \p v.
/// \param tree the tree
/// \param u the node to replace, must not be NULL
/// \param v the replacement, may be NULL
static void transplant(RBTree *tree, RBTreeNode *u, RBTreeNode *v) {
  if (!u->parent_)
    tree->root_ = v;
  else if (u == u->parent_->left_)
    u->parent_->left_ = v;
  else
    u->parent_->right_ = v;

  if (v)
    v->parent_ = u->parent_;
}

/// Fix Red-Black tree violations after deletion, when a black node was removed or moved and the
/// path through \p node is one black node short.
/// \param tree the tree
/// \param node the node that took the removed node's place; may be NULL (an empty leaf), which is
///   why its parent is passed separately
/// \param parent the parent of \p node; NULL only if \p node is the root
static void deleteFixup(RBTree *tree, RBTreeNode *node, RBTreeNode *parent) {
  while (node != tree->root_ && isBlack(node)) {
    RBTreeNode *s = (parent->left_ == node) ? parent->right_ : parent->left_;

    if (node == parent->left_) {
      if (isRed(s)) {
        // Case 1: Sibling is red
        s->color_ = RB_BLACK;
        parent->color_ = RB_RED;
        rotateLeft(tree, parent);
        s = parent->right_;
      }

      if (isBlack(s->left_) && isBlack(s->right_)) {
        // Case 2: Both of sibling's children are black
        s->color_ = RB_RED;
        node = parent;
        parent = node->parent_;
      } else {
        if (isBlack(s->right_)) {
          // Case 3: Sibling's right child is black
          if (s->left_)
            s->left_->color_ = RB_BLACK;
          s->color_ = RB_RED;
          rotateRight(tree, s);
          s = parent->right_;
        }
        // Case 4: Sibling's right child is red
        s->color_ = parent->color_;
        parent->color_ = RB_BLACK;
        if (s->right_)
          s->right_->color_ = RB_BLACK;
        rotateLeft(tree, parent);
        node = tree->root_;
      }
    } else {
      // Mirror cases
      if (isRed(s)) {
        s->color_ = RB_BLACK;
        parent->color_ = RB_RED;
        rotateRight(tree, parent);
        s = parent->left_;
      }

      if (isBlack(s->right_) && isBlack(s->left_)) {
        s->color_ = RB_RED;
        node = parent;
        parent = node->parent_;
      } else {
        if (isBlack(s->left_)) {
          if (s->right_)
            s->right_->color_ = RB_BLACK;
          s->color_ = RB_RED;
          rotateLeft(tree, s);
          s = parent->left_;
        }
        s->color_ = parent->color_;
        parent->color_ = RB_BLACK;
        if (s->left_)
          s->left_->color_ = RB_BLACK;
        rotateRight(tree, parent);
        node = tree->root_;
      }
    }
  }

  if (node)
    node->color_ = RB_BLACK;
}

/// Unlink a node from the tree, rebalance, and free it.
/// \param tree the tree
/// \param node the node to delete, must belong to \p tree
static void deleteNode(RBTree *tree, RBTreeNode *node) {
  RBTreeNode *y = node;
  RBTreeNode *x = NULL;
  RBTreeNode *xParent = NULL;
  RBColor yOriginalColor = y->color_;

  if (!node->left_) {
    x = node->right_;
    xParent = node->parent_;
    transplant(tree, node, node->right_);
  } else if (!node->right_) {
    x = node->left_;
    xParent = node->parent_;
    transplant(tree, node, node->left_);
  } else {
    y = findMin(node->right_);
    yOriginalColor = y->color_;
    x = y->right_;
    xParent = y;

    if (y->parent_ == node) {
      if (x)
        x->parent_ = y;
    } else {
      xParent = y->parent_;
      transplant(tree, y, y->right_);
      y->right_ = node->right_;
      y->right_->parent_ = y;
    }

    transplant(tree, node, y);
    y->left_ = node->left_;
    y->left_->parent_ = y;
    y->color_ = node->color_;
  }

  if (yOriginalColor == RB_BLACK && (x || xParent))
    deleteFixup(tree, x, xParent);

  FixedSizePool_free(&tree->nodePool_, node);
  --tree->size_;
}

void RBTree_init(RBTree *tree, size_t payloadSize, RBTreeCmp cmp, void *cmpContext) {
  assert(tree && "tree must not be NULL");
  assert(payloadSize > 0 && "payloadSize must be positive");
  assert(cmp && "cmp comparator must not be NULL");

  tree->root_ = NULL;
  tree->size_ = 0;
  tree->payloadSize_ = payloadSize;
  tree->cmp_ = cmp;
  tree->cmpContext_ = cmpContext;

  // Checked at run time, like an allocation size. FixedSizePool rounds the node size up to the
  // alignment and only asserts that a chunk of NODES_PER_CHUNK nodes fits in size_t, so reject
  // any size whose chunk would exceed half of the address space: it could never be allocated.
  if (payloadSize > SIZE_MAX / 2 / NODES_PER_CHUNK - sizeof(RBTreeNode) - _Alignof(max_align_t)) {
    fprintf(stderr, "RBTree_init: payload size %zu is too large\n", payloadSize);
    abort();
  }
  size_t nodeSize = sizeof(RBTreeNode) + payloadSize;
  FixedSizePool_init(&tree->nodePool_, nodeSize, NODES_PER_CHUNK);
}

void RBTree_done(RBTree *tree) {
  assert(tree && "tree must not be NULL");
  RBTree_clear(tree);
}

RBTreeNode *RBTree_insert(RBTree *tree, const void *payload, bool *inserted) {
  assert(tree && "tree must not be NULL");
  assert(payload && "payload must not be NULL");

  // Find insertion point
  RBTreeNode *parent = NULL;
  RBTreeNode **link = &tree->root_;

  while (*link) {
    parent = *link;
    const void *nodePayload = nodeDataConst(parent);
    int result = tree->cmp_(payload, nodePayload, tree->cmpContext_);

    if (result < 0)
      link = &parent->left_;
    else if (result > 0)
      link = &parent->right_;
    else {
      if (inserted)
        *inserted = false;
      return parent; // Already exists
    }
  }

  // Create and insert new node
  RBTreeNode *node = createNode(tree, payload);
  node->parent_ = parent;
  *link = node;
  ++tree->size_;

  // Fix Red-Black violations
  insertFixup(tree, node);

  if (inserted)
    *inserted = true;

  return node;
}

RBTreeNode *RBTree_find(const RBTree *tree, const void *payload) {
  assert(tree && "tree must not be NULL");
  assert(payload && "payload must not be NULL");

  return findNode(tree->root_, payload, tree->cmp_, tree->cmpContext_);
}

RBTreeNode *RBTree_findWithCmp(const RBTree *tree, const void *key, RBTreeCmp cmp, void *context) {
  assert(tree && "tree must not be NULL");
  assert(key && "key must not be NULL");
  assert(cmp && "cmp must not be NULL");

  return findNode(tree->root_, key, cmp, context);
}

void RBTree_removeNode(RBTree *tree, RBTreeNode *node) {
  assert(tree && "tree must not be NULL");
  assert(node && "node must not be NULL");
  deleteNode(tree, node);
}

size_t RBTree_size(const RBTree *tree) {
  assert(tree && "tree must not be NULL");
  return tree->size_;
}

bool RBTree_isEmpty(const RBTree *tree) {
  assert(tree && "tree must not be NULL");
  return tree->size_ == 0;
}

void RBTree_clear(RBTree *tree) {
  assert(tree && "tree must not be NULL");
  // Every node comes from the pool, so freeing the pool frees them all. FixedSizePool_done()
  // leaves the pool initialized and reusable, so the tree can be inserted into again.
  FixedSizePool_done(&tree->nodePool_);
  tree->root_ = NULL;
  tree->size_ = 0;
}

RBTreeNode *RBTree_first(const RBTree *tree) {
  assert(tree && "tree must not be NULL");
  return findMin(tree->root_);
}

RBTreeNode *RBTree_last(const RBTree *tree) {
  assert(tree && "tree must not be NULL");
  return findMax(tree->root_);
}

RBTreeNode *RBTree_next(RBTreeNode *node) {
  assert(node && "node must not be NULL");

  if (node->right_) {
    return findMin(node->right_);
  } else {
    RBTreeNode *parent = node->parent_;
    while (parent && node == parent->right_) {
      node = parent;
      parent = parent->parent_;
    }
    return parent;
  }
}

RBTreeNode *RBTree_prev(RBTreeNode *node) {
  assert(node && "node must not be NULL");

  if (node->left_) {
    return findMax(node->left_);
  } else {
    RBTreeNode *parent = node->parent_;
    while (parent && node == parent->left_) {
      node = parent;
      parent = parent->parent_;
    }
    return parent;
  }
}

RBTreeNode *RBTree_lowerBound(const RBTree *tree, const void *payload) {
  assert(tree && "tree must not be NULL");
  assert(payload && "payload must not be NULL");

  RBTreeNode *node = tree->root_;
  RBTreeNode *result = NULL;

  while (node) {
    int cmpResult = tree->cmp_(payload, nodeDataConst(node), tree->cmpContext_);

    // payload <= node: node is a candidate, look for an earlier one.
    if (cmpResult <= 0) {
      result = node;
      node = node->left_;
    } else {
      node = node->right_;
    }
  }

  return result;
}

RBTreeNode *RBTree_upperBound(const RBTree *tree, const void *payload) {
  assert(tree && "tree must not be NULL");
  assert(payload && "payload must not be NULL");

  RBTreeNode *node = tree->root_;
  RBTreeNode *result = NULL;

  while (node) {
    const void *nodePayload = nodeDataConst(node);
    int cmpResult = tree->cmp_(payload, nodePayload, tree->cmpContext_);

    if (cmpResult < 0) {
      result = node;
      node = node->left_;
    } else {
      node = node->right_;
    }
  }

  return result;
}
