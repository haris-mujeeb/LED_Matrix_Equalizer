#include <unity.h>

#include "MatrixLayout.h"

void setUp() {}
void tearDown() {}

static MatrixLayoutConfig rowOf4() { return MatrixLayoutConfig(); }  // 4x1 panels, 8x8

void test_dimensions_4x1() {
  MatrixLayout l(rowOf4());
  TEST_ASSERT_EQUAL(32, l.width());
  TEST_ASSERT_EQUAL(8, l.height());
  TEST_ASSERT_EQUAL(256, l.count());
}

void test_out_of_bounds_returns_minus_one() {
  MatrixLayout l(rowOf4());
  TEST_ASSERT_EQUAL(-1, l.index(-1, 0));
  TEST_ASSERT_EQUAL(-1, l.index(0, -1));
  TEST_ASSERT_EQUAL(-1, l.index(32, 0));
  TEST_ASSERT_EQUAL(-1, l.index(0, 8));
}

void test_progressive_panels_in_a_row() {
  MatrixLayout l(rowOf4());
  TEST_ASSERT_EQUAL(0, l.index(0, 0));
  TEST_ASSERT_EQUAL(7, l.index(7, 0));
  TEST_ASSERT_EQUAL(8, l.index(0, 1));     // next row of panel 0
  TEST_ASSERT_EQUAL(64, l.index(8, 0));    // first LED of panel 1
  TEST_ASSERT_EQUAL(255, l.index(31, 7));  // last LED of panel 3
}

void test_serpentine_inside_panel() {
  MatrixLayoutConfig c = rowOf4();
  c.serpentineInPanel = true;
  MatrixLayout l(c);
  TEST_ASSERT_EQUAL(0, l.index(0, 0));
  TEST_ASSERT_EQUAL(15, l.index(0, 1));  // odd row runs right-to-left
  TEST_ASSERT_EQUAL(8, l.index(7, 1));
  TEST_ASSERT_EQUAL(16, l.index(0, 2));
}

void test_2x2_square_with_serpentine_chain() {
  MatrixLayoutConfig c;
  c.panelsX = 2;
  c.panelsY = 2;
  c.serpentinePanels = true;
  MatrixLayout l(c);
  TEST_ASSERT_EQUAL(16, l.width());
  TEST_ASSERT_EQUAL(16, l.height());
  TEST_ASSERT_EQUAL(64, l.index(8, 0));    // panel 1 = top-right
  TEST_ASSERT_EQUAL(128, l.index(8, 8));   // panel 2 = bottom-right (chain snakes back)
  TEST_ASSERT_EQUAL(192, l.index(0, 8));   // panel 3 = bottom-left
}

void test_flip_x() {
  MatrixLayoutConfig c = rowOf4();
  c.flipX = true;
  MatrixLayout l(c);
  TEST_ASSERT_EQUAL(0, l.index(31, 0));
  TEST_ASSERT_EQUAL(199, l.index(0, 0));  // panel 3, row 0, col 7
}

void test_mapping_is_a_bijection() {
  MatrixLayoutConfig configs[3];
  configs[1].serpentineInPanel = true;
  configs[2].panelsX = 2; configs[2].panelsY = 2; configs[2].serpentinePanels = true;
  configs[2].flipY = true;
  for (auto& c : configs) {
    MatrixLayout l(c);
    bool seen[256] = {false};
    for (int y = 0; y < l.height(); ++y)
      for (int x = 0; x < l.width(); ++x) {
        int32_t i = l.index(x, y);
        TEST_ASSERT_TRUE(i >= 0 && i < l.count());
        TEST_ASSERT_FALSE(seen[i]);
        seen[i] = true;
      }
  }
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_dimensions_4x1);
  RUN_TEST(test_out_of_bounds_returns_minus_one);
  RUN_TEST(test_progressive_panels_in_a_row);
  RUN_TEST(test_serpentine_inside_panel);
  RUN_TEST(test_2x2_square_with_serpentine_chain);
  RUN_TEST(test_flip_x);
  RUN_TEST(test_mapping_is_a_bijection);
  return UNITY_END();
}
