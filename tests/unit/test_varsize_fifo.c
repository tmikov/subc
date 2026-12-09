/// \file test_varsize_fifo.c
/// Unit tests for VarSizeFifo.

#include "VarSizeFifo.h"

#include "test_common.h"
#include "xmalloc.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/// Element used by most tests. The padding is filled by setElement() and checked by
/// elementMatches(), so that copies of the whole element are verified.
typedef struct TestElement {
  /// The element's value.
  int value;
  /// Bytes derived from \c value.
  char padding[12];
} TestElement;

/// Set \p elem to \p value, filling the padding with bytes derived from it.
/// \param elem the element to set
/// \param value the value to store
static void setElement(TestElement *elem, int value) {
  elem->value = value;
  for (int i = 0; i < 12; ++i)
    elem->padding[i] = (char)(value * 13 + i);
}

/// Check that \p elem holds \p value and the padding setElement() derives from it.
/// \param elem the element to check
/// \param value the expected value
/// \return true if every byte of the element matches
static bool elementMatches(const TestElement *elem, int value) {
  if (elem->value != value)
    return false;
  for (int i = 0; i < 12; ++i) {
    if (elem->padding[i] != (char)(value * 13 + i))
      return false;
  }
  return true;
}

static void test_init_done(void) {
  VarSizeFifo fifo;
  VarSizeFifo_initCapacity(&fifo, sizeof(TestElement), 4);

  TEST_ASSERT(VarSizeFifo_size(&fifo) == 0, "initial size should be 0");
  TEST_ASSERT(fifo.capacity_ == 4, "capacity should be 4");
  TEST_ASSERT(VarSizeFifo_peekFront(&fifo, 0) == NULL, "front of empty fifo should be NULL");
  TEST_ASSERT(VarSizeFifo_peekBack(&fifo, 0) == NULL, "back of empty fifo should be NULL");

  VarSizeFifo_done(&fifo);
  TEST_ASSERT(fifo.data_ == NULL, "data should be NULL after done");
  TEST_ASSERT(fifo.capacity_ == 0, "capacity should be 0 after done");
  // A second done is harmless.
  VarSizeFifo_done(&fifo);

  // The default init allocates a default capacity.
  VarSizeFifo_init(&fifo, sizeof(int));
  TEST_ASSERT(fifo.capacity_ == 8, "default capacity should be 8");
  TEST_ASSERT(fifo.elementWidth_ == sizeof(int), "element width should match");
  VarSizeFifo_done(&fifo);
}

static void test_power_of_2_rounding(void) {
  VarSizeFifo fifo;

  VarSizeFifo_initCapacity(&fifo, sizeof(TestElement), 5);
  TEST_ASSERT(fifo.capacity_ == 8, "capacity 5 should round up to 8");
  VarSizeFifo_done(&fifo);

  VarSizeFifo_initCapacity(&fifo, sizeof(TestElement), 8);
  TEST_ASSERT(fifo.capacity_ == 8, "capacity 8 should stay 8");
  VarSizeFifo_done(&fifo);

  VarSizeFifo_initCapacity(&fifo, sizeof(TestElement), 0);
  TEST_ASSERT(fifo.capacity_ == 0, "capacity 0 should stay 0 for lazy allocation");
  VarSizeFifo_done(&fifo);

  VarSizeFifo_initCapacity(&fifo, 1, 1);
  TEST_ASSERT(fifo.capacity_ == 1, "capacity 1 should stay 1");
  VarSizeFifo_done(&fifo);

  VarSizeFifo_initCapacity(&fifo, 1, 1025);
  TEST_ASSERT(fifo.capacity_ == 2048, "capacity 1025 should round up to 2048");
  VarSizeFifo_done(&fifo);
}

static void test_push_pop(void) {
  VarSizeFifo fifo;
  VarSizeFifo_initCapacity(&fifo, sizeof(TestElement), 2);

  TestElement *elem = (TestElement *)VarSizeFifo_push(&fifo);
  elem->value = 42;

  TEST_ASSERT(VarSizeFifo_size(&fifo) == 1, "size after one push should be 1");

  elem = (TestElement *)VarSizeFifo_push(&fifo);
  elem->value = 84;

  TEST_ASSERT(VarSizeFifo_size(&fifo) == 2, "size after two pushes should be 2");

  TestElement *popped = (TestElement *)VarSizeFifo_pop(&fifo);
  TEST_ASSERT(popped != NULL, "pop should not return NULL");
  TEST_ASSERT(popped->value == 42, "first popped value should be 42");
  TEST_ASSERT(VarSizeFifo_size(&fifo) == 1, "size after one pop should be 1");

  popped = (TestElement *)VarSizeFifo_pop(&fifo);
  TEST_ASSERT(popped != NULL, "pop should not return NULL");
  TEST_ASSERT(popped->value == 84, "second popped value should be 84");
  TEST_ASSERT(VarSizeFifo_size(&fifo) == 0, "size after two pops should be 0");

  popped = (TestElement *)VarSizeFifo_pop(&fifo);
  TEST_ASSERT(popped == NULL, "pop from empty fifo should return NULL");

  VarSizeFifo_done(&fifo);
}

static void test_front_back(void) {
  VarSizeFifo fifo;
  VarSizeFifo_initCapacity(&fifo, sizeof(TestElement), 8);

  for (int i = 0; i < 5; ++i) {
    TestElement *elem = (TestElement *)VarSizeFifo_push(&fifo);
    elem->value = i * 10;
  }

  TestElement *front = (TestElement *)VarSizeFifo_peekFront(&fifo, 0);
  TEST_ASSERT(front != NULL, "front should not be NULL");
  TEST_ASSERT(front->value == 0, "front value should be 0");

  TestElement *back = (TestElement *)VarSizeFifo_peekBack(&fifo, 0);
  TEST_ASSERT(back != NULL, "back should not be NULL");
  TEST_ASSERT(back->value == 40, "back value should be 40");

  VarSizeFifo_pop(&fifo);
  front = (TestElement *)VarSizeFifo_peekFront(&fifo, 0);
  TEST_ASSERT(front->value == 10, "front value after pop should be 10");

  VarSizeFifo_done(&fifo);
}

static void test_peek(void) {
  VarSizeFifo fifo;
  VarSizeFifo_initCapacity(&fifo, sizeof(TestElement), 8);

  for (int i = 0; i < 5; ++i) {
    TestElement *elem = (TestElement *)VarSizeFifo_push(&fifo);
    elem->value = i;
  }

  TestElement *elem = (TestElement *)VarSizeFifo_peekFront(&fifo, 0);
  TEST_ASSERT(elem != NULL && elem->value == 0, "peekFront(0) should return first element");

  elem = (TestElement *)VarSizeFifo_peekFront(&fifo, 2);
  TEST_ASSERT(elem != NULL && elem->value == 2, "peekFront(2) should return third element");

  elem = (TestElement *)VarSizeFifo_peekFront(&fifo, 5);
  TEST_ASSERT(elem == NULL, "peekFront beyond size should return NULL");

  elem = (TestElement *)VarSizeFifo_peekBack(&fifo, 0);
  TEST_ASSERT(elem != NULL && elem->value == 4, "peekBack(0) should return last element");

  elem = (TestElement *)VarSizeFifo_peekBack(&fifo, 2);
  TEST_ASSERT(elem != NULL && elem->value == 2, "peekBack(2) should return middle element");

  elem = (TestElement *)VarSizeFifo_peekBack(&fifo, 5);
  TEST_ASSERT(elem == NULL, "peekBack beyond size should return NULL");

  VarSizeFifo_done(&fifo);
}

static void test_clear(void) {
  VarSizeFifo fifo;
  VarSizeFifo_initCapacity(&fifo, sizeof(TestElement), 4);

  for (int i = 0; i < 3; ++i) {
    TestElement *elem = (TestElement *)VarSizeFifo_push(&fifo);
    elem->value = i;
  }

  TEST_ASSERT(VarSizeFifo_size(&fifo) == 3, "size should be 3 before clear");

  VarSizeFifo_clear(&fifo);
  TEST_ASSERT(VarSizeFifo_size(&fifo) == 0, "size should be 0 after clear");
  TEST_ASSERT(VarSizeFifo_peekFront(&fifo, 0) == NULL, "front should be NULL after clear");

  TestElement *elem = (TestElement *)VarSizeFifo_push(&fifo);
  elem->value = 99;
  TEST_ASSERT(VarSizeFifo_size(&fifo) == 1, "size should be 1 after push following clear");

  elem = (TestElement *)VarSizeFifo_peekFront(&fifo, 0);
  TEST_ASSERT(elem->value == 99, "front value should be 99");

  VarSizeFifo_done(&fifo);
}

static void test_wrap_around(void) {
  VarSizeFifo fifo;
  VarSizeFifo_initCapacity(&fifo, sizeof(TestElement), 8);

  // Fill the FIFO with 8 elements
  for (int i = 0; i < 8; ++i) {
    TestElement *elem = (TestElement *)VarSizeFifo_push(&fifo);
    elem->value = i;
  }

  // Pop 5 elements, leaving 3 elements (5, 6, 7) with head at position 5
  for (int i = 0; i < 5; ++i) {
    TestElement *elem = (TestElement *)VarSizeFifo_pop(&fifo);
    TEST_ASSERT(elem->value == i, "popped value should match");
  }

  // Push 4 more elements. These should wrap around: positions 0, 1, 2
  for (int i = 8; i < 12; ++i) {
    TestElement *elem = (TestElement *)VarSizeFifo_push(&fifo);
    elem->value = i;
  }

  TEST_ASSERT(VarSizeFifo_size(&fifo) == 7, "size should be 7");
  TEST_ASSERT(fifo.capacity_ == 8, "capacity should still be 8");

  // Front should be at position 5 with value 5
  TestElement *front = (TestElement *)VarSizeFifo_peekFront(&fifo, 0);
  TEST_ASSERT(front->value == 5, "front value should be 5");

  // Back should wrap around to position 2 with value 11
  TestElement *back = (TestElement *)VarSizeFifo_peekBack(&fifo, 0);
  TEST_ASSERT(back->value == 11, "back value should be 11");

  // Test peek with wrap-around
  TestElement *elem = (TestElement *)VarSizeFifo_peekFront(&fifo, 3);
  TEST_ASSERT(elem->value == 8, "peekFront(3) should be 8 (wrapped)");

  elem = (TestElement *)VarSizeFifo_peekBack(&fifo, 0);
  TEST_ASSERT(elem->value == 11, "peekBack(0) should be 11");

  elem = (TestElement *)VarSizeFifo_peekBack(&fifo, 3);
  TEST_ASSERT(elem->value == 8, "peekBack(3) should be 8");

  // Pop all elements to verify order is preserved
  int expected[] = {5, 6, 7, 8, 9, 10, 11};
  for (int i = 0; i < 7; ++i) {
    elem = (TestElement *)VarSizeFifo_pop(&fifo);
    TEST_ASSERT(elem->value == expected[i], "popped value should match expected");
  }

  TEST_ASSERT(VarSizeFifo_size(&fifo) == 0, "fifo should be empty");

  VarSizeFifo_done(&fifo);
}

static void test_grow_with_wrap(void) {
  VarSizeFifo fifo;
  VarSizeFifo_initCapacity(&fifo, sizeof(TestElement), 4);

  // Fill capacity
  for (int i = 0; i < 4; ++i) {
    TestElement *elem = (TestElement *)VarSizeFifo_push(&fifo);
    setElement(elem, i);
  }

  // Pop 2, head now at position 2
  for (int i = 0; i < 2; ++i) {
    VarSizeFifo_pop(&fifo);
  }

  // Push 2 more to wrap around
  for (int i = 4; i < 6; ++i) {
    TestElement *elem = (TestElement *)VarSizeFifo_push(&fifo);
    setElement(elem, i);
  }

  // Now: positions [4][5][2][3], head=2, size=4
  // Push one more to trigger growth
  TestElement *elem = (TestElement *)VarSizeFifo_push(&fifo);
  setElement(elem, 6);

  TEST_ASSERT(fifo.capacity_ == 8, "capacity should have doubled to 8");
  TEST_ASSERT(fifo.head_ == 0, "head should be reset to 0 after growth");
  TEST_ASSERT(VarSizeFifo_size(&fifo) == 5, "size should be 5");

  // Verify order: 2,3,4,5,6
  int expected[] = {2, 3, 4, 5, 6};
  for (int i = 0; i < 5; ++i) {
    elem = (TestElement *)VarSizeFifo_pop(&fifo);
    TEST_ASSERT(elementMatches(elem, expected[i]), "element should match after growth");
  }

  VarSizeFifo_done(&fifo);
}

static void test_shrink_to_fit(void) {
  VarSizeFifo fifo;
  VarSizeFifo_initCapacity(&fifo, sizeof(TestElement), 4);

  for (int i = 0; i < 20; ++i) {
    TestElement *elem = (TestElement *)VarSizeFifo_push(&fifo);
    elem->value = i;
  }

  TEST_ASSERT(fifo.capacity_ == 32, "capacity should be 32 after pushing 20");

  for (int i = 0; i < 15; ++i) {
    VarSizeFifo_pop(&fifo);
  }

  VarSizeFifo_shrinkToFit(&fifo);

  TEST_ASSERT(fifo.capacity_ == 8, "capacity should be 8 after shrinking with 5 elements");
  TEST_ASSERT(VarSizeFifo_size(&fifo) == 5, "size should remain 5 after shrinkToFit");

  TestElement *front = (TestElement *)VarSizeFifo_peekFront(&fifo, 0);
  TEST_ASSERT(front->value == 15, "front value should be 15 after shrinkToFit");

  VarSizeFifo_clear(&fifo);
  VarSizeFifo_shrinkToFit(&fifo);
  TEST_ASSERT(fifo.capacity_ == 0, "capacity should be 0 after shrinking empty fifo");
  TEST_ASSERT(fifo.data_ == NULL, "data should be NULL after shrinking empty fifo");

  VarSizeFifo_done(&fifo);
}

static void test_lazy_allocation(void) {
  VarSizeFifo fifo;
  VarSizeFifo_initCapacity(&fifo, sizeof(TestElement), 0);

  TEST_ASSERT(fifo.capacity_ == 0, "initial capacity should be 0");
  TEST_ASSERT(fifo.data_ == NULL, "data should be NULL initially");

  // First push should trigger allocation
  TestElement *elem = (TestElement *)VarSizeFifo_push(&fifo);
  elem->value = 42;

  TEST_ASSERT(fifo.capacity_ == 8, "capacity should be 8 after first push");
  TEST_ASSERT(fifo.data_ != NULL, "data should be allocated after first push");
  TEST_ASSERT(VarSizeFifo_size(&fifo) == 1, "size should be 1");

  TestElement *front = (TestElement *)VarSizeFifo_peekFront(&fifo, 0);
  TEST_ASSERT(front->value == 42, "value should be 42");

  VarSizeFifo_done(&fifo);
}

static void test_wrap_around_shrink(void) {
  VarSizeFifo fifo;
  VarSizeFifo_initCapacity(&fifo, sizeof(TestElement), 8);

  // Create a wrapped-around scenario
  for (int i = 0; i < 8; ++i) {
    TestElement *elem = (TestElement *)VarSizeFifo_push(&fifo);
    elem->value = i;
  }

  // Pop to create wrap opportunity
  for (int i = 0; i < 6; ++i) {
    VarSizeFifo_pop(&fifo);
  }

  // Push more to wrap
  for (int i = 8; i < 12; ++i) {
    TestElement *elem = (TestElement *)VarSizeFifo_push(&fifo);
    elem->value = i;
  }

  // Now we have elements at positions 6,7,0,1,2,3 with values 6,7,8,9,10,11
  TEST_ASSERT(VarSizeFifo_size(&fifo) == 6, "size should be 6");

  VarSizeFifo_shrinkToFit(&fifo);

  // After shrink, size should be preserved
  TEST_ASSERT(VarSizeFifo_size(&fifo) == 6, "size should still be 6");
  TEST_ASSERT(fifo.capacity_ == 8, "capacity should be 8 (next power of 2 for 6)");
  // Note: head position doesn't matter - the FIFO should work correctly either way

  // Verify order is preserved
  int expected[] = {6, 7, 8, 9, 10, 11};
  for (int i = 0; i < 6; ++i) {
    TestElement *elem = (TestElement *)VarSizeFifo_pop(&fifo);
    TEST_ASSERT(elem->value == expected[i], "value should match after shrink");
  }

  VarSizeFifo_done(&fifo);
}

/// Test shrinkToFit when the elements wrap around the end of the buffer and the buffer actually
/// shrinks, so they must be relocated in order.
static void test_wrap_around_shrink_relocate(void) {
  VarSizeFifo fifo;
  VarSizeFifo_initCapacity(&fifo, sizeof(TestElement), 16);

  // Advance head to 13 (pop() resets head when the fifo becomes empty, so keep one element),
  // then push 3 elements at positions 14, 15 and 0.
  for (int i = 0; i < 14; ++i)
    setElement(VarSizeFifo_push(&fifo), -1);
  for (int i = 0; i < 13; ++i)
    VarSizeFifo_pop(&fifo);
  for (int i = 0; i < 3; ++i)
    setElement(VarSizeFifo_push(&fifo), 100 + i);
  // Elements: -1 at 13, 100 at 14, 101 at 15, 102 at 0.
  TEST_ASSERT(fifo.head_ == 13, "head should be 13");
  TEST_ASSERT(VarSizeFifo_size(&fifo) == 4, "size should be 4");

  VarSizeFifo_shrinkToFit(&fifo);
  TEST_ASSERT(fifo.capacity_ == 4, "capacity should shrink to 4");
  TEST_ASSERT(fifo.head_ == 0, "head should be 0 after relocation");

  int expected[] = {-1, 100, 101, 102};
  for (int i = 0; i < 4; ++i) {
    TestElement *elem = (TestElement *)VarSizeFifo_peekFront(&fifo, i);
    TEST_ASSERT(elementMatches(elem, expected[i]), "order should be preserved by shrinkToFit");
  }
  TEST_ASSERT(((TestElement *)VarSizeFifo_peekBack(&fifo, 0))->value == 102, "back is 102");

  // The fifo is full; growing it again must also preserve the order.
  setElement(VarSizeFifo_push(&fifo), 103);
  TEST_ASSERT(fifo.capacity_ == 8, "capacity should grow to 8");
  for (int i = 0; i < 4; ++i)
    TEST_ASSERT(elementMatches(VarSizeFifo_pop(&fifo), expected[i]), "pop order");
  TEST_ASSERT(elementMatches(VarSizeFifo_pop(&fifo), 103), "last pop should be 103");

  // Shrinking an empty fifo frees the buffer.
  VarSizeFifo_shrinkToFit(&fifo);
  TEST_ASSERT(fifo.data_ == NULL && fifo.capacity_ == 0, "empty shrink should free the buffer");

  VarSizeFifo_done(&fifo);
}

/// Check that the element of width 7 at \p elem holds the bytes written by oddFill(\p elem, \p
/// seed). \param elem the element to check \param seed the seed the element was filled with \return
/// true if all 7 bytes match
static bool oddMatches(const unsigned char *elem, int seed) {
  for (int k = 0; k < 7; ++k) {
    if (elem[k] != (unsigned char)(seed * 7 + k))
      return false;
  }
  return true;
}

/// Fill the element of width 7 at \p elem with bytes derived from \p seed.
/// \param elem the element to fill
/// \param seed the seed
static void oddFill(unsigned char *elem, int seed) {
  for (int k = 0; k < 7; ++k)
    elem[k] = (unsigned char)(seed * 7 + k);
}

/// Test an odd element width (7 bytes): every byte must survive growth and shrinking while the
/// elements wrap around the end of the buffer.
static void test_odd_width_relocation(void) {
  VarSizeFifo fifo;
  VarSizeFifo_initCapacity(&fifo, 7, 4);

  // Elements 2..5 at positions 2, 3, 0, 1; pushing a fifth relocates them.
  for (int i = 0; i < 4; ++i)
    oddFill(VarSizeFifo_push(&fifo), i);
  VarSizeFifo_pop(&fifo);
  VarSizeFifo_pop(&fifo);
  oddFill(VarSizeFifo_push(&fifo), 4);
  oddFill(VarSizeFifo_push(&fifo), 5);
  oddFill(VarSizeFifo_push(&fifo), 6);
  TEST_ASSERT(VarSizeFifo_size(&fifo) == 5, "size should be 5");
  for (int i = 0; i < 5; ++i)
    TEST_ASSERT(oddMatches(VarSizeFifo_peekFront(&fifo, i), 2 + i), "growth should copy bytes");

  // Wrap again in the capacity-8 buffer, then shrink to 4.
  for (int i = 7; i < 10; ++i)
    oddFill(VarSizeFifo_push(&fifo), i);
  for (int i = 2; i < 7; ++i)
    TEST_ASSERT(oddMatches(VarSizeFifo_pop(&fifo), i), "pop should return every byte");
  for (int i = 10; i < 13; ++i)
    oddFill(VarSizeFifo_push(&fifo), i);
  VarSizeFifo_pop(&fifo);
  VarSizeFifo_pop(&fifo);
  // Elements 9..12 at positions 7, 0, 1, 2 wrap around; shrinking to 4 relocates them.
  TEST_ASSERT(fifo.head_ == 7, "head should be 7");
  VarSizeFifo_shrinkToFit(&fifo);
  TEST_ASSERT(fifo.capacity_ == 4, "capacity should shrink to 4");
  TEST_ASSERT(VarSizeFifo_size(&fifo) == 4, "size should be 4");
  for (int i = 0; i < 4; ++i)
    TEST_ASSERT(oddMatches(VarSizeFifo_peekFront(&fifo, i), 9 + i), "shrink should copy bytes");

  VarSizeFifo_done(&fifo);
}

/// Test that unrepresentable capacities abort (also with NDEBUG) instead of looping forever or
/// allocating a wrapped-around size. Nothing is allocated before the checks.
static void test_capacity_overflow(void) {
  TEST_ASSERT_ABORTS(
      {
        VarSizeFifo fifo;
        VarSizeFifo_initCapacity(&fifo, 1, SIZE_MAX);
      },
      "a capacity above the largest power of 2 should abort");
  TEST_ASSERT_ABORTS(
      {
        VarSizeFifo fifo;
        VarSizeFifo_initCapacity(&fifo, sizeof(int), SIZE_MAX / 2 + 1);
      },
      "a capacity whose size in bytes overflows should abort");
}

int test_varsize_fifo_main(void) {
  test_init_done();
  test_power_of_2_rounding();
  test_lazy_allocation();
  test_push_pop();
  test_front_back();
  test_peek();
  test_clear();
  test_wrap_around();
  test_grow_with_wrap();
  test_shrink_to_fit();
  test_wrap_around_shrink();
  test_wrap_around_shrink_relocate();
  test_odd_width_relocation();

  TEST_PASS();
  test_capacity_overflow();
  return 0;
}