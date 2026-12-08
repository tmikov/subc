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

/// Get the payload data from a const node.
static inline const void *nodeDataConst(const RBTreeNode *node) {
  return node->data;
}

/// Get the grandparent of a node.
static inline RBTreeNode *grandparent(RBTreeNode *node) {
  return (node && node->parent) ? node->parent->parent : NULL;
}

/// Get the uncle of a node.
static inline RBTreeNode *uncle(RBTreeNode *node) {
  RBTreeNode *g = grandparent(node);
  if (!g)
    return NULL;
  return (node->parent == g->left) ? g->right : g->left;
}

/// Check if a node is red.
static inline bool isRed(RBTreeNode *node) {
  return node && node->color == RB_RED;
}

/// Check if a node is black (NULL nodes are considered black).
static inline bool isBlack(RBTreeNode *node) {
  return !node || node->color == RB_BLACK;
}

/// Create a new node with the given payload.
static RBTreeNode *createNode(RBTree *tree, const void *payload) {
  RBTreeNode *node = FixedSizePool_alloc(&tree->nodePool);

  node->parent = NULL;
  node->left = NULL;
  node->right = NULL;
  node->color = RB_RED;

  memcpy(RBTree_nodeData(node), payload, tree->payloadSize);
  return node;
}

/// Rotate left around the given node.
static void rotateLeft(RBTree *tree, RBTreeNode *node) {
  assert(node && node->right);

  RBTreeNode *right = node->right;
  node->right = right->left;

  if (right->left)
    right->left->parent = node;

  right->parent = node->parent;

  if (!node->parent)
    tree->root = right;
  else if (node == node->parent->left)
    node->parent->left = right;
  else
    node->parent->right = right;

  right->left = node;
  node->parent = right;
}

/// Rotate right around the given node.
static void rotateRight(RBTree *tree, RBTreeNode *node) {
  assert(node && node->left);

  RBTreeNode *left = node->left;
  node->left = left->right;

  if (left->right)
    left->right->parent = node;

  left->parent = node->parent;

  if (!node->parent)
    tree->root = left;
  else if (node == node->parent->right)
    node->parent->right = left;
  else
    node->parent->left = left;

  left->right = node;
  node->parent = left;
}

/// Fix Red-Black tree violations after insertion.
static void insertFixup(RBTree *tree, RBTreeNode *node) {
  while (node != tree->root && isRed(node->parent)) {
    RBTreeNode *u = uncle(node);

    if (isRed(u)) {
      // Case 1: Uncle is red
      node->parent->color = RB_BLACK;
      u->color = RB_BLACK;
      grandparent(node)->color = RB_RED;
      node = grandparent(node);
    } else {
      // Uncle is black
      if (node->parent == grandparent(node)->left) {
        if (node == node->parent->right) {
          // Case 2: Node is right child
          node = node->parent;
          rotateLeft(tree, node);
        }
        // Case 3: Node is left child
        node->parent->color = RB_BLACK;
        grandparent(node)->color = RB_RED;
        rotateRight(tree, grandparent(node));
      } else {
        // Mirror cases
        if (node == node->parent->left) {
          // Case 2: Node is left child
          node = node->parent;
          rotateRight(tree, node);
        }
        // Case 3: Node is right child
        node->parent->color = RB_BLACK;
        grandparent(node)->color = RB_RED;
        rotateLeft(tree, grandparent(node));
      }
    }
  }

  tree->root->color = RB_BLACK;
}

/// Find a node with the given payload.
static RBTreeNode *
findNode(RBTreeNode *root, const void *payload, RBTreeCmp cmp, void *cmpContext) {
  RBTreeNode *node = root;

  while (node) {
    int result = cmp(payload, nodeDataConst(node), cmpContext);
    if (result < 0)
      node = node->left;
    else if (result > 0)
      node = node->right;
    else
      return node;
  }

  return NULL;
}

/// Find the minimum node in a subtree.
static RBTreeNode *findMin(RBTreeNode *node) {
  while (node && node->left)
    node = node->left;
  return node;
}

/// Find the maximum node in a subtree.
static RBTreeNode *findMax(RBTreeNode *node) {
  while (node && node->right)
    node = node->right;
  return node;
}

/// Replace one node with another in the tree structure.
static void transplant(RBTree *tree, RBTreeNode *u, RBTreeNode *v) {
  if (!u->parent)
    tree->root = v;
  else if (u == u->parent->left)
    u->parent->left = v;
  else
    u->parent->right = v;

  if (v)
    v->parent = u->parent;
}

/// Fix Red-Black tree violations after deletion.
static void deleteFixup(RBTree *tree, RBTreeNode *node, RBTreeNode *parent) {
  while (node != tree->root && isBlack(node)) {
    RBTreeNode *s = (parent->left == node) ? parent->right : parent->left;

    if (node == parent->left) {
      if (isRed(s)) {
        // Case 1: Sibling is red
        s->color = RB_BLACK;
        parent->color = RB_RED;
        rotateLeft(tree, parent);
        s = parent->right;
      }

      if (isBlack(s->left) && isBlack(s->right)) {
        // Case 2: Both of sibling's children are black
        s->color = RB_RED;
        node = parent;
        parent = node->parent;
      } else {
        if (isBlack(s->right)) {
          // Case 3: Sibling's right child is black
          if (s->left)
            s->left->color = RB_BLACK;
          s->color = RB_RED;
          rotateRight(tree, s);
          s = parent->right;
        }
        // Case 4: Sibling's right child is red
        s->color = parent->color;
        parent->color = RB_BLACK;
        if (s->right)
          s->right->color = RB_BLACK;
        rotateLeft(tree, parent);
        node = tree->root;
      }
    } else {
      // Mirror cases
      if (isRed(s)) {
        s->color = RB_BLACK;
        parent->color = RB_RED;
        rotateRight(tree, parent);
        s = parent->left;
      }

      if (isBlack(s->right) && isBlack(s->left)) {
        s->color = RB_RED;
        node = parent;
        parent = node->parent;
      } else {
        if (isBlack(s->left)) {
          if (s->right)
            s->right->color = RB_BLACK;
          s->color = RB_RED;
          rotateLeft(tree, s);
          s = parent->left;
        }
        s->color = parent->color;
        parent->color = RB_BLACK;
        if (s->left)
          s->left->color = RB_BLACK;
        rotateRight(tree, parent);
        node = tree->root;
      }
    }
  }

  if (node)
    node->color = RB_BLACK;
}

/// Delete a node from the tree.
static void deleteNode(RBTree *tree, RBTreeNode *node) {
  RBTreeNode *y = node;
  RBTreeNode *x = NULL;
  RBTreeNode *xParent = NULL;
  RBColor yOriginalColor = y->color;

  if (!node->left) {
    x = node->right;
    xParent = node->parent;
    transplant(tree, node, node->right);
  } else if (!node->right) {
    x = node->left;
    xParent = node->parent;
    transplant(tree, node, node->left);
  } else {
    y = findMin(node->right);
    yOriginalColor = y->color;
    x = y->right;
    xParent = y;

    if (y->parent == node) {
      if (x)
        x->parent = y;
    } else {
      xParent = y->parent;
      transplant(tree, y, y->right);
      y->right = node->right;
      y->right->parent = y;
    }

    transplant(tree, node, y);
    y->left = node->left;
    y->left->parent = y;
    y->color = node->color;
  }

  if (yOriginalColor == RB_BLACK && (x || xParent))
    deleteFixup(tree, x, xParent);

  FixedSizePool_free(&tree->nodePool, node);
  --tree->size;
}

void RBTree_init(RBTree *tree, size_t payloadSize, RBTreeCmp cmp, void *cmpContext) {
  assert(tree && "tree must not be NULL");
  assert(payloadSize > 0 && "payloadSize must be positive");
  assert(cmp && "cmp comparator must not be NULL");

  tree->root = NULL;
  tree->size = 0;
  tree->payloadSize = payloadSize;
  tree->cmp = cmp;
  tree->cmpContext = cmpContext;

  // Initialize the pool with the total node size. Checked at run time, like an allocation size.
  if (payloadSize > SIZE_MAX - sizeof(RBTreeNode)) {
    fprintf(stderr, "RBTree_init: payload size %zu is too large\n", payloadSize);
    abort();
  }
  size_t nodeSize = sizeof(RBTreeNode) + payloadSize;
  // Use a reasonable chunk size (e.g., 64 nodes per chunk)
  FixedSizePool_init(&tree->nodePool, nodeSize, 64);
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
  RBTreeNode **link = &tree->root;

  while (*link) {
    parent = *link;
    const void *nodePayload = nodeDataConst(parent);
    int result = tree->cmp(payload, nodePayload, tree->cmpContext);

    if (result < 0)
      link = &parent->left;
    else if (result > 0)
      link = &parent->right;
    else {
      if (inserted)
        *inserted = false;
      return parent; // Already exists
    }
  }

  // Create and insert new node
  RBTreeNode *node = createNode(tree, payload);
  node->parent = parent;
  *link = node;
  ++tree->size;

  // Fix Red-Black violations
  insertFixup(tree, node);

  if (inserted)
    *inserted = true;

  return node;
}

RBTreeNode *RBTree_find(const RBTree *tree, const void *payload) {
  assert(tree && "tree must not be NULL");
  assert(payload && "payload must not be NULL");

  return findNode(tree->root, payload, tree->cmp, tree->cmpContext);
}

RBTreeNode *RBTree_findWithCmp(const RBTree *tree, const void *key, RBTreeCmp cmp, void *context) {
  assert(tree && "tree must not be NULL");
  assert(key && "key must not be NULL");
  assert(cmp && "cmp must not be NULL");

  return findNode(tree->root, key, cmp, context);
}

void RBTree_removeNode(RBTree *tree, RBTreeNode *node) {
  assert(tree && "tree must not be NULL");
  assert(node && "node must not be NULL");
  deleteNode(tree, node);
}

size_t RBTree_size(const RBTree *tree) {
  assert(tree && "tree must not be NULL");
  return tree->size;
}

bool RBTree_isEmpty(const RBTree *tree) {
  assert(tree && "tree must not be NULL");
  return tree->size == 0;
}

void RBTree_clear(RBTree *tree) {
  assert(tree && "tree must not be NULL");
  // Every node comes from the pool, so freeing the pool frees them all. FixedSizePool_done()
  // leaves the pool initialized and reusable, so the tree can be inserted into again.
  FixedSizePool_done(&tree->nodePool);
  tree->root = NULL;
  tree->size = 0;
}

RBTreeNode *RBTree_first(const RBTree *tree) {
  assert(tree && "tree must not be NULL");
  return findMin(tree->root);
}

RBTreeNode *RBTree_last(const RBTree *tree) {
  assert(tree && "tree must not be NULL");
  return findMax(tree->root);
}

RBTreeNode *RBTree_next(RBTreeNode *node) {
  assert(node && "node must not be NULL");

  if (node->right) {
    return findMin(node->right);
  } else {
    RBTreeNode *parent = node->parent;
    while (parent && node == parent->right) {
      node = parent;
      parent = parent->parent;
    }
    return parent;
  }
}

RBTreeNode *RBTree_prev(RBTreeNode *node) {
  assert(node && "node must not be NULL");

  if (node->left) {
    return findMax(node->left);
  } else {
    RBTreeNode *parent = node->parent;
    while (parent && node == parent->left) {
      node = parent;
      parent = parent->parent;
    }
    return parent;
  }
}

RBTreeNode *RBTree_lowerBound(const RBTree *tree, const void *payload) {
  assert(tree && "tree must not be NULL");
  assert(payload && "payload must not be NULL");

  RBTreeNode *node = tree->root;
  RBTreeNode *result = NULL;

  while (node) {
    int cmpResult = tree->cmp(payload, nodeDataConst(node), tree->cmpContext);

    // payload <= node: node is a candidate, look for an earlier one.
    if (cmpResult <= 0) {
      result = node;
      node = node->left;
    } else {
      node = node->right;
    }
  }

  return result;
}

RBTreeNode *RBTree_upperBound(const RBTree *tree, const void *payload) {
  assert(tree && "tree must not be NULL");
  assert(payload && "payload must not be NULL");

  RBTreeNode *node = tree->root;
  RBTreeNode *result = NULL;

  while (node) {
    const void *nodePayload = nodeDataConst(node);
    int cmpResult = tree->cmp(payload, nodePayload, tree->cmpContext);

    if (cmpResult < 0) {
      result = node;
      node = node->left;
    } else {
      node = node->right;
    }
  }

  return result;
}
