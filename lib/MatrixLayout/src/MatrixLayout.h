#pragma once
#include <stdint.h>

// Maps logical (x, y) display coordinates to the physical LED index along the
// data chain. (0,0) is the top-left of the whole display.
struct MatrixLayoutConfig {
  uint8_t panelWidth = 8;
  uint8_t panelHeight = 8;
  uint8_t panelsX = 4;
  uint8_t panelsY = 1;
  bool serpentineInPanel = false;  // rows inside a panel zig-zag
  bool serpentinePanels = false;   // panel chain zig-zags row by row
  bool flipX = false;              // mirror the whole display
  bool flipY = false;
  // Mirror inside every panel (the panel chain is unchanged). Both true = each
  // panel's first LED is at its bottom-right corner (panel rotated 180 deg).
  bool panelFlipX = false;
  bool panelFlipY = false;
};

class MatrixLayout {
 public:
  explicit MatrixLayout(const MatrixLayoutConfig& cfg = MatrixLayoutConfig());

  uint16_t width() const { return width_; }
  uint16_t height() const { return height_; }
  uint16_t count() const { return width_ * height_; }

  // Returns the LED index, or -1 when (x, y) is outside the display.
  int32_t index(int x, int y) const;

 private:
  MatrixLayoutConfig cfg_;
  uint16_t width_;
  uint16_t height_;
};
