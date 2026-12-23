/* Copyright 2021 Aristocratos (jakob@qvantnet.com)

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

	   http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.

indent = tab
tab-size = 4
*/

#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace GpuPanel {

	struct Rect {
		int x = 0, y = 0, width = 0, height = 0;
	};

	enum class Mode {
		None,
		Horizontal,
		Vertical,
		Compact,
	};

	struct Layout {
		Mode mode = Mode::None;
		Rect compute, vram, list;
		std::array<int, 2> vertical_separators = { -1, -1 };
		std::array<int, 2> horizontal_separators = { -1, -1 };

		bool rich() const { return mode == Mode::Horizontal or mode == Mode::Vertical; }
	};

	// Minimum sizes for the rich layouts. The compact list only needs room for a name and a value or two.
	inline constexpr int kMinRadialWidth = 15;
	inline constexpr int kMinRadialHeight = 8; // Including the title row
	inline constexpr int kMinListWidth = 66;
	inline constexpr int kPreferredListWidth = 76;
	inline constexpr int kMinListHeight = 4; // Including the title row
	inline constexpr int kCompactMinWidth = 24;

	// Size the GPU panel wants before the window manager clamps it to the space left by the other boxes.
	inline int preferred_inner_height(int gpu_count) {
		return std::clamp(gpu_count + 1, 9, 18);
	}

	inline double radial_radius(const Rect& rect) {
		const double chart_height = std::max(1, rect.height - 1);
		//? RadialCanvas flattens the vertical axis using a 2.5:1 cell aspect ratio.
		return std::max(0.0, std::min(rect.width / 2.0 - 3.2, chart_height * 1.25 - 1.8));
	}

	inline Layout compute_layout(int width, int height, int gpu_count) {
		Layout result;
		if (width <= 0 or height <= 0 or gpu_count <= 0) return result;

		// Side by side: [compute] │ [vram] │ [list]
		Layout horizontal;
		const bool horizontal_ok = height >= kMinRadialHeight
			and width >= 2 * kMinRadialWidth + 2 + kMinListWidth;
		if (horizontal_ok) {
			const int chart_height = height - 1;
			const int ideal_width = static_cast<int>(std::ceil(2.5 * chart_height)) + 3;
			int radial_width = std::min(ideal_width, std::max(kMinRadialWidth, (width - 2 - kPreferredListWidth) / 2));
			radial_width = std::min(radial_width, (width - 2 - kMinListWidth) / 2);
			radial_width = std::max(radial_width, kMinRadialWidth);

			horizontal.mode = Mode::Horizontal;
			horizontal.compute = { 0, 0, radial_width, height };
			horizontal.vram = { radial_width + 1, 0, radial_width, height };
			horizontal.list = { 2 * radial_width + 2, 0, width - 2 - 2 * radial_width, height };
			horizontal.vertical_separators = { radial_width, 2 * radial_width + 1 };
		}

		// Narrow/tall: [compute] │ [vram] on top, with the list underneath across the full width.
		Layout vertical;
		const int left_width = (width - 1) / 2;
		const int right_width = width - 1 - left_width;
		const bool vertical_ok = left_width >= kMinRadialWidth and right_width >= kMinRadialWidth
			and height >= kMinRadialHeight + 3;
		if (vertical_ok) {
			auto chart_rows_for_width = [](int column_width) {
				if (column_width < 4) return 1;
				const double pad_x = column_width >= 18 ? 3.2 : 1.2;
				const double radius = std::max(0.0, column_width / 2.0 - pad_x);
				//? Matches RadialCanvas: vertical extent uses the 2.5:1 cell aspect ratio.
				return std::max(1, static_cast<int>(std::ceil((radius + 1.8) / 1.25)));
			};

			const int wanted_top = 1 + std::min(chart_rows_for_width(left_width), chart_rows_for_width(right_width));
			const int max_top_with_all_rows = height - gpu_count - 2;
			const int max_top = height - 3; //? Keep a separator plus at least one list entry.
			int top_height = kMinRadialHeight;
			if (max_top_with_all_rows >= kMinRadialHeight)
				top_height = std::clamp(wanted_top, kMinRadialHeight, std::min(max_top_with_all_rows, max_top));
			else
				top_height = std::clamp(wanted_top, kMinRadialHeight, max_top);

			const int separator_y = top_height;
			const int list_y = separator_y + 1;
			vertical.mode = Mode::Vertical;
			vertical.compute = { 0, 0, left_width, top_height };
			vertical.vram = { left_width + 1, 0, right_width, top_height };
			vertical.list = { 0, list_y, width, height - list_y };
			vertical.vertical_separators = { left_width, -1 };
			vertical.horizontal_separators = { separator_y, -1 };
		}

		//? Preserve the three-column layout whenever it fits; narrow/tall terminals use the two-row layout.
		if (horizontal_ok) result = horizontal;
		else if (vertical_ok) result = vertical;

		if (result.mode == Mode::None) {
			result.mode = Mode::Compact;
			result.list = { 0, 0, width, height };
		}
		return result;
	}

}
