// SPDX-License-Identifier: Apache-2.0

#include <gtest/gtest.h>

#include "btop_gpu_panel.hpp"

namespace {

	using GpuPanel::Mode;

	void expect_inside(const GpuPanel::Rect& rect, int width, int height) {
		EXPECT_GE(rect.x, 0);
		EXPECT_GE(rect.y, 0);
		EXPECT_GT(rect.width, 0);
		EXPECT_GT(rect.height, 0);
		EXPECT_LE(rect.x + rect.width, width);
		EXPECT_LE(rect.y + rect.height, height);
	}

	void expect_disjoint(const GpuPanel::Rect& a, const GpuPanel::Rect& b) {
		const bool separate = a.x + a.width <= b.x or b.x + b.width <= a.x
			or a.y + a.height <= b.y or b.y + b.height <= a.y;
		EXPECT_TRUE(separate);
	}

}

TEST(GpuPanelLayout, PreferredHeightTracksGpuCount) {
	EXPECT_EQ(GpuPanel::preferred_inner_height(1), 9);
	EXPECT_EQ(GpuPanel::preferred_inner_height(3), 9);
	EXPECT_EQ(GpuPanel::preferred_inner_height(12), 13);
	EXPECT_EQ(GpuPanel::preferred_inner_height(64), 18);
}

TEST(GpuPanelLayout, UsesHorizontalLayoutWhenWideEnough) {
	for (int gpu_count = 1; gpu_count <= 12; gpu_count++) {
		const int width = 138, height = 10;
		const auto layout = GpuPanel::compute_layout(width, height, gpu_count);
		ASSERT_EQ(layout.mode, Mode::Horizontal) << "gpu_count=" << gpu_count;
		expect_inside(layout.compute, width, height);
		expect_inside(layout.vram, width, height);
		expect_inside(layout.list, width, height);
		expect_disjoint(layout.compute, layout.list);
		expect_disjoint(layout.vram, layout.list);
		EXPECT_EQ(layout.compute.width, layout.vram.width);
		EXPECT_GE(layout.list.width, GpuPanel::kMinListWidth);
		EXPECT_EQ(layout.vertical_separators.at(0), layout.compute.width);
		EXPECT_EQ(layout.vertical_separators.at(1), layout.compute.width + 1 + layout.vram.width);
		EXPECT_EQ(layout.horizontal_separators.at(0), -1);
	}
}

TEST(GpuPanelLayout, UsesVerticalLayoutWhenTallAndNarrow) {
	for (int gpu_count = 1; gpu_count <= 12; gpu_count++) {
		const int width = 78, height = 40;
		const auto layout = GpuPanel::compute_layout(width, height, gpu_count);
		ASSERT_EQ(layout.mode, Mode::Vertical) << "gpu_count=" << gpu_count;
		expect_inside(layout.compute, width, height);
		expect_inside(layout.vram, width, height);
		expect_inside(layout.list, width, height);
		//? The radial charts sit next to each other on the top row, with the list below them.
		EXPECT_EQ(layout.compute.y, layout.vram.y);
		EXPECT_EQ(layout.compute.height, layout.vram.height);
		EXPECT_LT(layout.compute.x + layout.compute.width, layout.vram.x);
		EXPECT_GE(layout.list.y, layout.compute.y + layout.compute.height);
		EXPECT_EQ(layout.list.width, width);
		expect_disjoint(layout.compute, layout.list);
		expect_disjoint(layout.vram, layout.list);
		EXPECT_GT(layout.compute.height - 1, 0);
		EXPECT_GT(layout.vram.height - 1, 0);
		EXPECT_GT(layout.list.height - 1, 0);
		EXPECT_GE(layout.list.height - 1, gpu_count);
		EXPECT_EQ(layout.vertical_separators.at(0), layout.compute.width);
		EXPECT_EQ(layout.horizontal_separators.at(0), layout.compute.height);
	}
}

TEST(GpuPanelLayout, FallsBackToCompactListWhenNeitherRichLayoutFits) {
	for (int gpu_count = 1; gpu_count <= 12; gpu_count++) {
		const int width = 78, height = 10;
		const auto layout = GpuPanel::compute_layout(width, height, gpu_count);
		ASSERT_EQ(layout.mode, Mode::Compact) << "gpu_count=" << gpu_count;
		EXPECT_EQ(layout.list.x, 0);
		EXPECT_EQ(layout.list.y, 0);
		EXPECT_EQ(layout.list.width, width);
		EXPECT_EQ(layout.list.height, height);
	}
}

TEST(GpuPanelLayout, RespectsMinimumHorizontalWidth) {
	EXPECT_NE(GpuPanel::compute_layout(97, 12, 4).mode, Mode::Horizontal);
	EXPECT_EQ(GpuPanel::compute_layout(98, 12, 4).mode, Mode::Horizontal);
	EXPECT_EQ(GpuPanel::compute_layout(120, 7, 4).mode, Mode::Compact);
	EXPECT_EQ(GpuPanel::compute_layout(120, 8, 4).mode, Mode::Horizontal);
	EXPECT_EQ(GpuPanel::compute_layout(31, 11, 4).mode, Mode::Vertical);
	EXPECT_EQ(GpuPanel::compute_layout(30, 11, 4).mode, Mode::Compact);
}

TEST(GpuPanelLayout, GivesLongListsMoreWidthWhenPossible) {
	const auto narrow = GpuPanel::compute_layout(120, 14, 12);
	const auto wide = GpuPanel::compute_layout(200, 14, 12);
	ASSERT_EQ(narrow.mode, Mode::Horizontal);
	ASSERT_EQ(wide.mode, Mode::Horizontal);
	EXPECT_GE(wide.list.width - narrow.list.width, 20);
	EXPECT_GE(wide.list.width, 100);
}

TEST(GpuPanelLayout, HandlesNoSpace) {
	EXPECT_EQ(GpuPanel::compute_layout(0, 10, 4).mode, Mode::None);
	EXPECT_EQ(GpuPanel::compute_layout(80, 0, 4).mode, Mode::None);
	EXPECT_EQ(GpuPanel::compute_layout(80, 20, 0).mode, Mode::None);
}
