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

		// Stacked: [compute] / [vram] / [list]
		Layout vertical;
		const int overhead = 5; // Three title rows and two separator rows
		const int max_list_rows = height - overhead - 2 * (kMinRadialHeight - 1);
		const bool vertical_ok = width >= kCompactMinWidth and max_list_rows >= 1;
		if (vertical_ok) {
			const int wanted_rows = std::min(gpu_count, std::max(1, height / 3));
			const int list_rows = std::clamp(wanted_rows, 1, std::min(gpu_count, max_list_rows));
			const int chart_total = height - overhead - list_rows;
			const int chart_rows = chart_total / 2;
			const int remainder = chart_total % 2;

			const int compute_height = 1 + chart_rows + remainder;
			const int sep1 = compute_height;
			const int vram_y = sep1 + 1;
			const int vram_height = 1 + chart_rows;
			const int sep2 = vram_y + vram_height;
			const int list_y = sep2 + 1;

			vertical.mode = Mode::Vertical;
			vertical.compute = { 0, 0, width, compute_height };
			vertical.vram = { 0, vram_y, width, vram_height };
			vertical.list = { 0, list_y, width, height - list_y };
			vertical.horizontal_separators = { sep1, sep2 };
		}

		if (horizontal_ok and vertical_ok) {
			const double h_radius = std::min(radial_radius(horizontal.compute), radial_radius(horizontal.vram));
			const int h_rows = std::min(gpu_count, horizontal.list.height - 1);
			const double v_radius = std::min(radial_radius(vertical.compute), radial_radius(vertical.vram));
			const int v_rows = std::min(gpu_count, vertical.list.height - 1);
			const double h_score = 2.0 * h_radius + 6.0 * static_cast<double>(h_rows) / gpu_count;
			const double v_score = 2.0 * v_radius + 6.0 * static_cast<double>(v_rows) / gpu_count;
			if (v_score > h_score) result = vertical;
			else result = horizontal;
		}
		else if (horizontal_ok) result = horizontal;
		else if (vertical_ok) result = vertical;

		if (result.mode == Mode::None) {
			result.mode = Mode::Compact;
			result.list = { 0, 0, width, height };
		}
		return result;
	}

}
