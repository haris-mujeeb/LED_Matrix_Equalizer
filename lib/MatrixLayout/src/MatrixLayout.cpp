#include "MatrixLayout.h"

MatrixLayout::MatrixLayout(const MatrixLayoutConfig& cfg)
    : cfg_(cfg),
      width_(static_cast<uint16_t>(cfg.panelWidth * cfg.panelsX)),
      height_(static_cast<uint16_t>(cfg.panelHeight * cfg.panelsY)) {}

int32_t MatrixLayout::index(int x, int y) const {
  if (x < 0 || y < 0 || x >= width_ || y >= height_) return -1;
  if (cfg_.flipX) x = width_ - 1 - x;
  if (cfg_.flipY) y = height_ - 1 - y;

  const int pw = cfg_.panelWidth;
  const int ph = cfg_.panelHeight;
  const int panelRow = y / ph;
  int panelCol = x / pw;
  int lx = x % pw;
  int ly = y % ph;
  if (cfg_.panelFlipX) lx = pw - 1 - lx;
  if (cfg_.panelFlipY) ly = ph - 1 - ly;

  if (cfg_.serpentinePanels && (panelRow & 1)) panelCol = cfg_.panelsX - 1 - panelCol;
  if (cfg_.serpentineInPanel && (ly & 1)) lx = pw - 1 - lx;

  const int panelIndex = panelRow * cfg_.panelsX + panelCol;
  return panelIndex * pw * ph + ly * pw + lx;
}
