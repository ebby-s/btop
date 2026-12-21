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

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <map>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

#include <fmt/format.h>

#include "btop_config.hpp"
#include "btop_draw.hpp"
#include "btop_gpu_panel.hpp"
#include "btop_input.hpp"
#include "btop_log.hpp"
#include "btop_menu.hpp"
#include "btop_shared.hpp"
#include "btop_theme.hpp"
#include "btop_tools.hpp"

using std::array;
using std::clamp;
using std::cmp_equal;
using std::cmp_greater;
using std::cmp_less;
using std::cmp_less_equal;
using std::floor;
using std::max;
using std::min;
using std::round;
using std::to_string;
using std::views::iota;

using namespace Tools;
using namespace std::literals; // for operator""s
namespace rng = std::ranges;

const string Symbols::h_line			= "─";
const string Symbols::v_line			= "│";
const string Symbols::dotted_v_line		= "╎";
const string Symbols::left_up			= "┌";
const string Symbols::right_up			= "┐";
const string Symbols::left_down			= "└";
const string Symbols::right_down		= "┘";
const string Symbols::round_left_up		= "╭";
const string Symbols::round_right_up	= "╮";
const string Symbols::round_left_down	= "╰";
const string Symbols::round_right_down	= "╯";
const string Symbols::title_left_down	= "┘";
const string Symbols::title_right_down	= "└";
const string Symbols::title_left		= "┐";
const string Symbols::title_right		= "┌";
const string Symbols::div_right			= "┤";
const string Symbols::div_left			= "├";
const string Symbols::div_up			= "┬";
const string Symbols::div_down			= "┴";


const string Symbols::up = "↑";
const string Symbols::down = "↓";
const string Symbols::left = "←";
const string Symbols::right = "→";
const string Symbols::enter = "↵";

namespace Symbols {
	const string meter = "■";

	const array<string, 10> superscript = { "⁰", "¹", "²", "³", "⁴", "⁵", "⁶", "⁷", "⁸", "⁹" };

	const std::unordered_map<string, vector<string>> graph_symbols = {
		{ "braille_up", {
			" ", "⢀", "⢠", "⢰", "⢸",
			"⡀", "⣀", "⣠", "⣰", "⣸",
			"⡄", "⣄", "⣤", "⣴", "⣼",
			"⡆", "⣆", "⣦", "⣶", "⣾",
			"⡇", "⣇", "⣧", "⣷", "⣿"
		}},
		{"braille_down", {
			" ", "⠈", "⠘", "⠸", "⢸",
			"⠁", "⠉", "⠙", "⠹", "⢹",
			"⠃", "⠋", "⠛", "⠻", "⢻",
			"⠇", "⠏", "⠟", "⠿", "⢿",
			"⡇", "⡏", "⡟", "⡿", "⣿"
		}},
		{"block_up", {
			" ", "▗", "▗", "▐", "▐",
			"▖", "▄", "▄", "▟", "▟",
			"▖", "▄", "▄", "▟", "▟",
			"▌", "▙", "▙", "█", "█",
			"▌", "▙", "▙", "█", "█"
		}},
		{"block_down", {
			" ", "▝", "▝", "▐", "▐",
			"▘", "▀", "▀", "▜", "▜",
			"▘", "▀", "▀", "▜", "▜",
			"▌", "▛", "▛", "█", "█",
			"▌", "▛", "▛", "█", "█"
		}},
		{"tty_up", {
			" ", "░", "░", "▒", "▒",
			"░", "░", "▒", "▒", "█",
			"░", "▒", "▒", "▒", "█",
			"▒", "▒", "▒", "█", "█",
			"▒", "█", "█", "█", "█"
		}},
		{"tty_down", {
			" ", "░", "░", "▒", "▒",
			"░", "░", "▒", "▒", "█",
			"░", "▒", "▒", "▒", "█",
			"▒", "▒", "▒", "█", "█",
			"▒", "█", "█", "█", "█"
		}}
	};

}

namespace Draw {

	string banner_gen(int y, int x, bool centered, bool redraw) {
		static string banner;
		static size_t width = 0;
		if (redraw) banner.clear();
		if (banner.empty()) {
			string b_color, bg, fg, oc, letter;
			auto lowcolor = Config::getB("lowcolor");
			auto tty_mode = Config::getB("tty_mode");
			for (size_t z = 0; const auto& line : Global::Banner_src) {
				if (const auto w = ulen(line[1]); w > width) width = w;
				if (tty_mode) {
					fg = (z > 2) ? "\x1b[31m" : "\x1b[91m";
					bg = (z > 2) ? "\x1b[90m" : "\x1b[37m";
				}
				else {
					fg = Theme::hex_to_color(line[0], lowcolor);
					int bg_i = 120 - z * 12;
					bg = Theme::dec_to_color(bg_i, bg_i, bg_i, lowcolor);
				}
				for (size_t i = 0; i < line[1].size(); i += 3) {
					if (line[1][i] == ' ') {
						letter = Mv::r(1);
						i -= 2;
					}
					else
						letter = line[1].substr(i, 3);

					b_color = (letter == "█") ? fg : bg;
					if (b_color != oc) banner += b_color;
					banner += letter;
					oc = b_color;
				}
				if (++z < Global::Banner_src.size()) banner += Mv::l(ulen(line[1])) + Mv::d(1);
			}
			banner += Mv::r(18 - Global::Version.size())
					+ Theme::c("main_fg") + Fx::b + Fx::i + "v" + Global::Version + Fx::reset;
		}
		if (redraw) return "";
		return (centered ? Mv::to(y, Term::width / 2 - width / 2) : Mv::to(y, x)) + banner;
	}

	TextEdit::TextEdit() {}
	TextEdit::TextEdit(string text, bool numeric) : numeric(numeric), text(std::move(text)) {
		pos = this->text.size();
		upos = ulen(this->text);
	}

	bool TextEdit::command(const std::string_view key) {
		if (key == "left" and upos > 0) {
			upos--;
			pos = uresize(text, upos).size();
		}
		else if (key == "right" and pos < text.size()) {
			upos++;
			pos = uresize(text, upos).size();
		}
		else if (key == "home" and not text.empty() and pos > 0) {
			pos = upos = 0;
		}
		else if (key == "end" and not text.empty() and pos < text.size()) {
			pos = text.size();
			upos = ulen(text);
		}
		else if (key == "backspace" and pos > 0) {
			if (pos == text.size()) {
				text = uresize(text, --upos);
				pos = text.size();
			}
			else {
				const string first = uresize(text, --upos);
				pos = first.size();
				text = first + luresize(text.substr(pos), ulen(text) - upos - 1);
			}
		}
		else if (key == "delete" and pos < text.size()) {
			const string first = uresize(text, upos + 1);
			text = uresize(first, ulen(first) - 1) + text.substr(first.size());
		}
		else if (key == "space" and not numeric) {
			text.insert(pos++, 1, ' ');
			upos++;
		}
		else if (ulen(key) == 1 and text.size() < text.max_size() - 20) {
			if (numeric and not isint(key)) return false;
			if (key.size() == 1) {
				text.insert(pos++, 1, key.at(0));
				upos++;
			}
			else {
				const auto first = fmt::format("{}{}", uresize(text, upos), key);
				text = first + text.substr(pos);
				upos++;
				pos = first.size();
			}
		}
		else
			return false;

		return true;
	}

	string TextEdit::operator()(const size_t limit) {
		string out;
		size_t c_upos = upos;
		if (text.empty())
			return Fx::ul + " " + Fx::uul;
		if (limit > 0 and ulen(text) + 1 > limit) {
			try {
				const size_t half = (size_t)round((double)limit / 2);
				string first;

				if (upos + half > ulen(text))
					first = luresize(text.substr(0, pos), limit - (ulen(text) - upos));
				else if (upos - half < 1)
					first = text.substr(0, pos);
				else
					first = luresize(text.substr(0, pos), half);

				out = first + uresize(text.substr(pos), limit - ulen(first));
				c_upos = ulen(first);
			}
			catch (const std::exception& e) {
				Logger::error("In TextEdit::operator() : {}", e.what());
				return "";
			}
		}
		else
			out = text;

		if (c_upos == 0)
			return Fx::ul + uresize(out, 1) + Fx::uul + luresize(out, ulen(out) - 1);
		else if (c_upos == ulen(out))
			return out + Fx::ul + " " + Fx::uul;
		else
			return uresize(out, c_upos) + Fx::ul + luresize(uresize(out, c_upos + 1), 1) + Fx::uul + luresize(out, ulen(out) - c_upos - 1);
	}

	void TextEdit::clear() {
		this->text.clear();
	}

	string createBox(
			const int x, const int y, const int width, const int height, string line_color, bool fill, const std::string_view title,
			const std::string_view title2, const int num
	) {
		string out;

		if (line_color.empty())
			line_color = Theme::c("div_line");

		auto tty_mode = Config::getB("tty_mode");
		auto rounded = Config::getB("rounded_corners");
		const string numbering = (num == 0) ? "" : Theme::c("hi_fg") + (tty_mode ? std::to_string(num) : Symbols::superscript.at(clamp(num, 0, 9)));
		const auto& right_up = (tty_mode or not rounded ? Symbols::right_up : Symbols::round_right_up);
		const auto& left_up = (tty_mode or not rounded ? Symbols::left_up : Symbols::round_left_up);
		const auto& right_down = (tty_mode or not rounded ? Symbols::right_down : Symbols::round_right_down);
		const auto& left_down = (tty_mode or not rounded ? Symbols::left_down : Symbols::round_left_down);

		out = Fx::reset + line_color;

		//? Draw horizontal lines
		for (const int& hpos : {y, y + height - 1}) {
			out += Mv::to(hpos, x) + Symbols::h_line * (width - 1);
		}

		//? Draw vertical lines and fill if enabled
		for (const int& hpos : iota(y + 1, y + height - 1)) {
			out += Mv::to(hpos, x) + Symbols::v_line
				+  ((fill) ? string(width - 2, ' ') : Mv::r(width - 2))
				+  Symbols::v_line;
		}

		//? Draw corners
		out += 	Mv::to(y, x) + left_up
			+	Mv::to(y, x + width - 1) + right_up
			+	Mv::to(y + height - 1, x) +left_down
			+	Mv::to(y + height - 1, x + width - 1) + right_down;

		//? Draw titles if defined
		if (not title.empty()) {
			out += fmt::format(
				"{}{}{}{}{}{}{}{}{}", Mv::to(y, x + 2), Symbols::title_left, Fx::b, numbering, Theme::c("title"), title, Fx::ub,
				line_color, Symbols::title_right
			);
		}
		if (not title2.empty()) {
			out += fmt::format(
				"{}{}{}{}{}{}{}{}{}", Mv::to(y + height - 1, x + 2), Symbols::title_left_down, Fx::b, numbering, Theme::c("title"), title2, Fx::ub,
				line_color, Symbols::title_right_down
			);
		}

		return out + Fx::reset + Mv::to(y + 1, x + 1);
	}

	bool update_clock(bool force) {
		const auto& clock_format = Config::getS("clock_format");
		if (not Cpu::shown or clock_format.empty()) {
			if (clock_format.empty() and not Global::clock.empty()) Global::clock.clear();
			return false;
		}

		static const std::unordered_map<string, string> clock_custom_format = {
			{"/user", Tools::username()},
			{"/host", Tools::hostname()},
			{"/uptime", ""}
		};

		static time_t c_time{};
		static size_t clock_len{};
		static string clock_str;

		if (auto n_time = time(nullptr); not force and n_time == c_time)
			return false;
		else {
			c_time = n_time;
			const auto new_clock = Tools::strf_time(clock_format);
			if (not force and new_clock == clock_str) return false;
			clock_str = new_clock;
		}

		auto& out = Global::clock;
		auto cpu_bottom = Config::getB("cpu_bottom");
		const auto& x = Cpu::x;
		const auto y = (cpu_bottom ? Cpu::y + Cpu::height - 1 : Cpu::y);
		const auto& width = Cpu::width;
		const auto& title_left = (cpu_bottom ? Symbols::title_left_down : Symbols::title_left);
		const auto& title_right = (cpu_bottom ? Symbols::title_right_down : Symbols::title_right);


		for (const auto& [c_format, replacement] : clock_custom_format) {
			if (clock_str.contains(c_format)) {
				if (c_format == "/uptime") {
					string upstr = sec_to_dhms(system_uptime());
					if (upstr.size() > 8) upstr.resize(upstr.size() - 3);
					clock_str = s_replace(clock_str, c_format, upstr);
				}
				else {
					clock_str = s_replace(clock_str, c_format, replacement);
				}
			}

		}

		clock_str = uresize(clock_str, std::max(10, width - 66 - (Term::width >= 100 and Config::getB("show_battery") and Cpu::has_battery ? 22 : 0)));
		out.clear();

		if (clock_str.size() != clock_len) {
			if (not Global::resized and clock_len > 0)
				out = Mv::to(y, x+(width / 2)-(clock_len / 2)) + Fx::ub + Theme::c("cpu_box") + Symbols::h_line * clock_len;
			clock_len = clock_str.size();
		}

		out += Mv::to(y, x+(width / 2)-(clock_len / 2)) + Fx::ub + Theme::c("cpu_box") + title_left
			+ Theme::c("title") + Fx::b + clock_str + Theme::c("cpu_box") + Fx::ub + title_right;

		return true;
	}

	//* Meter class ------------------------------------------------------------------------------------------------------------>
	Meter::Meter() {}

	Meter::Meter(const int width, string color_gradient, bool invert)
		: width(width), color_gradient(std::move(color_gradient)), invert(invert) {}

	string Meter::operator()(int value) {
		if (width < 1) return "";
		value = clamp(value, 0, 100);
		if (not cache.at(value).empty()) return cache.at(value);
		auto& out = cache.at(value);
		for (const int& i : iota(1, width + 1)) {
			int y = round((double)i * 100.0 / width);
			if (value >= y)
				out += Theme::g(color_gradient).at(invert ? 100 - y : y) + Symbols::meter;
			else {
				out += Theme::c("meter_bg") + Symbols::meter * (width + 1 - i);
				break;
			}
		}
		out += Fx::reset;
		return out;
	}

	//* Graph class ------------------------------------------------------------------------------------------------------------>
	void Graph::_create(const deque<long long>& data, int data_offset) {
		bool mult = (data.size() - data_offset > 1);
		const auto& graph_symbol = Symbols::graph_symbols.at(symbol + '_' + (invert ? "down" : "up"));
		array<int, 2> result;
		const float mod = (height == 1) ? 0.3 : 0.1;
		long long data_value = 0;
		if (mult and data_offset > 0) {
			last = data.at(data_offset - 1);
			if (max_value > 0) last = clamp((last + offset) * 100 / max_value, 0ll, 100ll);
		}

		//? Horizontal iteration over values in <data>
		for (const int& i : iota(data_offset, (int)data.size())) {
			// if (tty_mode and mult and i % 2 != 0) continue;
			if (not tty_mode and mult) current = not current;
			if (i < 0) {
				data_value = 0;
				last = 0;
			}
			else {
				data_value = data.at(i);
				if (max_value > 0) data_value = clamp((data_value + offset) * 100 / max_value, 0ll, 100ll);
			}

			//? Vertical iteration over height of graph
			for (const int& horizon : iota(0, height)) {
				const int cur_high = (height > 1) ? round(100.0 * (height - horizon) / height) : 100;
				const int cur_low = (height > 1) ? round(100.0 * (height - (horizon + 1)) / height) : 0;
				//? Calculate previous + current value to fit two values in 1 braille character
				for (int ai = 0; const auto& value : {last, data_value}) {
					const int clamp_min = (no_zero and horizon == height - 1 and not (mult and i == data_offset and ai == 0)) ? 1 : 0;
					if (value >= cur_high)
						result[ai++] = 4;
					else if (value <= cur_low)
						result[ai++] = clamp_min;
					else {
						result[ai++] = clamp((int)round((float)(value - cur_low) * 4 / (cur_high - cur_low) + mod), clamp_min, 4);
					}
				}
				//? Generate graph symbol from 5x5 2D vector
				if (height == 1) {
					if (result.at(0) + result.at(1) == 0) graphs.at(current).at(horizon) += Mv::r(1);
					else {
						if (not color_gradient.empty()) graphs.at(current).at(horizon) += Theme::g(color_gradient).at(clamp(max(last, data_value), 0ll, 100ll));
						graphs.at(current).at(horizon) += graph_symbol.at((result.at(0) * 5 + result.at(1)));
					}
				}
				else graphs.at(current).at(horizon) += graph_symbol.at((result.at(0) * 5 + result.at(1)));
			}
			if (mult and i >= 0) last = data_value;
		}
		last = data_value;
		out.clear();
		if (height == 1) {
			//if (not color_gradient.empty())
			//	out += (last < 1 ? Theme::c("inactive_fg") : Theme::g(color_gradient).at(clamp(last, 0ll, 100ll)));
			out += graphs.at(current).at(0);
		}
		else {
			for (const int& i : iota(1, height + 1)) {
				if (i > 1) out += Mv::d(1) + Mv::l(width);
				if (not color_gradient.empty())
					out += (invert) ? Theme::g(color_gradient).at(i * 100 / height) : Theme::g(color_gradient).at(100 - ((i - 1) * 100 / height));
				out += (invert) ? graphs.at(current).at(height - i) : graphs.at(current).at(i-1);
			}
		}
		if (not color_gradient.empty()) out += Fx::reset;
	}

	Graph::Graph() {}

	Graph::Graph(int width, int height, const string& color_gradient,
				 const deque<long long>& data, const string& symbol,
				 bool invert, bool no_zero, long long max_value, long long offset)
	: width(width), height(height), color_gradient(color_gradient),
	  invert(invert), no_zero(no_zero), offset(offset) {
		if (Config::getB("tty_mode") or symbol == "tty") this->symbol = "tty";
		else if (symbol != "default") this->symbol = symbol;
		else this->symbol = Config::getS("graph_symbol");
		if (this->symbol == "tty") tty_mode = true;

		if (max_value == 0 and offset > 0) max_value = 100;
		this->max_value = max_value;
		const int value_width = (tty_mode ? data.size() : ceil((double)data.size() / 2));
		int data_offset = (value_width > width) ? data.size() - width * (tty_mode ? 1 : 2) : 0;

		if (not tty_mode and (data.size() - data_offset) % 2 != 0) {
			data_offset--;
		}

		//? Populate the two switching graph vectors and fill empty space if data size < width
		for (const int& i : iota(0, height * 2)) {
			if (tty_mode and i % 2 != current) continue;
			graphs[(i % 2 != 0)].push_back((value_width < width) ? ((height == 1) ? Mv::r(1) : " "s) * (width - value_width) : "");
		}
		if (data.size() == 0) return;
		this->_create(data, data_offset);
	}

	string& Graph::operator()(const deque<long long>& data, bool data_same) {
		if (data_same) return out;

		//? Make room for new characters on graph
		if (not tty_mode) current = not current;
		for (const int& i : iota(0, height)) {
			if (height == 1 and graphs.at(current).at(i).at(1) == '[') {
				if (graphs.at(current).at(i).at(3) == 'C') graphs.at(current).at(i).erase(0, 4);
				else graphs.at(current).at(i).erase(0, graphs.at(current).at(i).find_first_of('m') + 4);
			}
			else if (graphs.at(current).at(i).at(0) == ' ') graphs.at(current).at(i).erase(0, 1);
			else graphs.at(current).at(i).erase(0, 3);
		}
		this->_create(data, (int)data.size() - 1);
		return out;
	}

	string& Graph::operator()() {
		return out;
	}
	//*------------------------------------------------------------------------------------------------------------------------->

}

namespace Cpu {
	int width_p = 100, height_p = 32;
	int min_width = 60, min_height = 8;
	int x = 1, y = 1, width = 20, height;
	int b_width, b_height;
	int b_x, b_y;
	float max_observed_pwr = 1.0f;

	int graph_up_height, graph_low_height;
	int graph_up_width, graph_low_width;
	int gpu_meter_width;
	bool shown = true, redraw = true, mid_line = false;
	string box;
	vector<Draw::Graph> graphs_upper;
	vector<Draw::Graph> graphs_lower;
	Draw::Meter cpu_meter;
	vector<Draw::Meter> gpu_meters;

	//* Dot-grid layout of the per-thread utilization display
	vector<vector<int>> pkg_threads;              //? Thread ids per socket, SMT siblings adjacent, ordered by core id
	vector<std::array<int, 3>> dot_cells;         //? {thread id, grid row, grid column} of every visible dot
	int grid_rows = 1, threads_per_core = 1;
	int per_socket_width = 1;                     //? Character width of one socket's dot grid
	vector<Draw::Graph> gpu_temp_graphs;
	vector<Draw::Graph> gpu_mem_graphs;

    string draw(
		const cpu_info& cpu,
#if defined(GPU_SUPPORT)
		const vector<Gpu::gpu_info>& gpus,
#endif // GPU_SUPPORT
		bool force_redraw,
		bool data_same
	) {
		if (Runner::stopping) return "";
		if (force_redraw) redraw = true;
		bool show_temps = (Config::getB("check_temp") and got_sensors);
		bool show_watts = (Config::getB("show_cpu_watts") and supports_watts);
		auto single_graph = Config::getB("cpu_single_graph");
		[[maybe_unused]] const bool b_wide = b_width >= 26; //? Enough room for meters and extra columns in the summary box
#if defined(GPU_SUPPORT)
		const auto& show_gpu_info = Config::getS("show_gpu_info");
		const bool gpu_always = show_gpu_info == "On";
		const bool gpu_auto = show_gpu_info == "Auto";
		const bool show_gpu = (gpus.size() > 0 and (gpu_always or (gpu_auto and not Gpu::shown)));
#endif // GPU_SUPPORT
		//? Mirror per-socket graphs when the system has 2+ physical CPU packages
		const bool two_pkgs = (not single_graph)
			and v_contains(Cpu::available_fields, "pkg-0")
			and v_contains(Cpu::available_fields, "pkg-1");
		auto graph_up_field = Config::getS("cpu_graph_upper");
		if (graph_up_field == "Auto" or not v_contains(Cpu::available_fields, graph_up_field))
			graph_up_field = two_pkgs ? "pkg-0" : "total";
		auto graph_lo_field = Config::getS("cpu_graph_lower");
		if (graph_lo_field == "Auto" or not v_contains(Cpu::available_fields, graph_lo_field)) {
		#ifdef GPU_SUPPORT
			graph_lo_field = two_pkgs ? "pkg-1" : (show_gpu ? "gpu-totals" : graph_up_field);
		#else
			graph_lo_field = two_pkgs ? "pkg-1" : graph_up_field;
		#endif
		}
		auto tty_mode = Config::getB("tty_mode");
		auto& graph_symbol = (tty_mode ? "tty" : Config::getS("graph_symbol_cpu"));
		[[maybe_unused]] auto& graph_bg = Symbols::graph_symbols.at((graph_symbol == "default" ? Config::getS("graph_symbol") + "_up" : graph_symbol + "_up")).at(6);
		//? Single-dot glyph from the same graph symbol set (one braille dot at the baseline,
		//? one quarter block) so each thread is exactly one dot, not the 2-dot graph baseline cell
		auto& thread_dot = Symbols::graph_symbols.at((graph_symbol == "default" ? Config::getS("graph_symbol") + "_up" : graph_symbol + "_up")).at(1);
		auto& temp_scale = Config::getS("temp_scale");
		auto cpu_bottom = Config::getB("cpu_bottom");
		const auto safe_cpu_temp_max = cpu.temp_max <= 0 ? 90 : cpu.temp_max;

		const string& title_left = Theme::c("cpu_box") + (cpu_bottom ? Symbols::title_left_down : Symbols::title_left);
		const string& title_right = Theme::c("cpu_box") + (cpu_bottom ? Symbols::title_right_down : Symbols::title_right);
		static int bat_pos = 0, bat_len = 0;
		if (safeVal(cpu.cpu_percent, "total"s).empty()
			or safeVal(cpu.core_percent, 0).empty()
			or (show_temps and safeVal(cpu.temp, 0).empty())) return "";

		string out;
		out.reserve(width * height);

		//* Redraw elements not needed to be updated every cycle
		if (redraw) {
			mid_line = (not single_graph and graph_up_field != graph_lo_field);
			graph_up_height = (single_graph ? height - 2 : ceil((double)(height - 2) / 2) - (mid_line and height % 2 != 0));
			graph_low_height = height - 2 - graph_up_height - mid_line;
			const int button_y = cpu_bottom ? y + height - 1 : y;
			const bool is_proc_focused = (Config::getB("follow_process") and Config::getI("followed_pid") == Config::getI("detailed_pid")) or Config::getI("proc_selected") > 0;
			const bool is_proc_focused_and_in_tree = is_proc_focused and Config::getB("proc_tree");
			out += box;

			//? Buttons on title
			out += Mv::to(button_y, x + 10) + title_left + Theme::c("hi_fg") + Fx::b + 'm' + Theme::c("title") + "enu" + Fx::ub + title_right;
			Input::mouse_mappings["m"] = {button_y, x + 11, 1, 4};
			out += Mv::to(button_y, x + 16) + title_left + Theme::c("hi_fg") + Fx::b + 'p' + Theme::c("title") + "reset "
				+ (!Config::current_preset.has_value() ? "*" : to_string(Config::current_preset.value())) + Fx::ub + title_right;
			Input::mouse_mappings["p"] = {button_y, x + 17, 1, 8};
			const string update = to_string(Config::getI("update_ms")) + "ms";
			fmt::format_to(std::back_inserter(out), "{}{}{}{}{}{}{}{}{}{}{}",
				Mv::to(button_y, x + width - update.size() - 8), title_left, Fx::b, Theme::c(is_proc_focused_and_in_tree ? "inactive_fg" : "hi_fg"), "- ",
				Theme::c(is_proc_focused_and_in_tree ? "inactive_fg" : "title"), update,
				Theme::c(is_proc_focused_and_in_tree ? "inactive_fg" : "hi_fg"), " +", Fx::ub, title_right);
			Input::mouse_mappings["-"] = {button_y, x + width - (int)update.size() - 7, 1, 2};
			Input::mouse_mappings["+"] = {button_y, x + width - 5, 1, 2};

			// Draw container engine name
			if (Cpu::container_engine.has_value()) {
				fmt::format_to(std::back_inserter(out), "{}{}{}{}{}", Mv::to(button_y, x + 28), title_left, Theme::c("title"), Cpu::container_engine.value(), title_right);
			}

			//? Graphs & meters
			const int graph_default_width = x + width - b_width - 3;

			auto init_graphs = [&](vector<Draw::Graph>& graphs, const int graph_height, int& graph_width, const string& graph_field, bool invert) {
			#ifdef GPU_SUPPORT
				if (graph_field.starts_with("gpu")) {
					if (graph_field.find("totals") != string::npos) {
						graphs.resize(gpus.size());
						gpu_temp_graphs.resize(gpus.size());
						gpu_mem_graphs.resize(gpus.size());
						gpu_meters.resize(gpus.size());
						const int gpu_draw_count = static_cast<int>(gpus.size());
                                                // Fairly distribute graph_default_width across gpu_draw_count GPUs, leaving 1 col per separator.
                                                // Clamp to >=1 to avoid degenerate/negative widths reaching Draw::Graph::_create (#1118, #1017).
                                                const int gpu_drawable_width = graph_default_width - max(0, gpu_draw_count - 1);
                                                graph_width = gpu_draw_count <= 0 ? graph_default_width : max(1, gpu_drawable_width / gpu_draw_count);
						for (size_t i = 0; i < gpus.size(); i++) {
							auto& gpu = gpus[i]; auto& graph = graphs[i];

							//? GPU graphs
							if (gpu.supported_functions.gpu_utilization) {
								if (i + 1 < gpus.size()) {
									graph = Draw::Graph{graph_width, graph_height, "cpu", safeVal(gpu.gpu_percent, graph_field), graph_symbol, invert, true};
								}
								else {
									graph = Draw::Graph{
                                                                                max(1, graph_width + (gpu_draw_count > 0 ? gpu_drawable_width % gpu_draw_count : 0)),
										graph_height, "cpu", safeVal(gpu.gpu_percent, graph_field), graph_symbol, invert, true
									};
								}
							}
						}
					} else {
						graphs.resize(1);
						graph_width = graph_default_width;
						graphs[0] = Draw::Graph{ graph_width, graph_height, "cpu", safeVal(Gpu::shared_gpu_percent, graph_field), graph_symbol, invert, true };
					}
				}
				else {
			#endif
					graphs.resize(1);
					graph_width = graph_default_width;
					graphs[0] = Draw::Graph{ graph_width, graph_height, "cpu", safeVal(cpu.cpu_percent, graph_field), graph_symbol, invert, true };
			#ifdef GPU_SUPPORT
				}
			#endif
			};

			init_graphs(graphs_upper, graph_up_height, graph_up_width, graph_up_field, false);
			if (not single_graph)
				init_graphs(graphs_lower, graph_low_height, graph_low_width, graph_lo_field,
					Config::getB("cpu_invert_lower") or graph_lo_field.starts_with("pkg-"));

			#ifdef GPU_SUPPORT
			if (show_gpu and b_wide) {
				gpu_temp_graphs.resize(gpus.size());
				gpu_mem_graphs.resize(gpus.size());
				gpu_meters.resize(gpus.size());

				// Shrink gpu graph width in small boxes to prevent line width extending past box border
				auto gpu_graph_width = b_width < 42 ? 4 : 5;

				for (size_t i = 0; i < gpus.size(); i++) {
					auto& gpu = gpus[i];

					//? GPU graphs/meters
					auto width_left = b_width - 10 - (gpus.size() > 9 ? 2 : gpus.size() > 1 ? 1 : 0);
					if (gpu.supported_functions.temp_info and show_temps) {
						gpu_temp_graphs[i] = Draw::Graph{ gpu_graph_width, 1, "temp", gpu.temp, graph_symbol, false, false, gpu.temp_max, -23 };
						width_left -= 11;
					}
					if (gpu.supported_functions.mem_used and gpu.supported_functions.mem_total and b_wide) {
						gpu_mem_graphs[i] = Draw::Graph{ gpu_graph_width, 1, "used", safeVal(gpu.gpu_percent, "gpu-vram-totals"s), graph_symbol };
						width_left -= 5;
					}
					width_left -= (gpu.supported_functions.mem_used ? 5 : 0);
					width_left -= (gpu.supported_functions.mem_total ? 6 : 0);
					width_left -= (gpu.supported_functions.pwr_usage ? 6 : 0);
					if (gpu.supported_functions.gpu_utilization) {
						gpu_meters[i] = Draw::Meter{width_left, "cpu" };
					}
				}
			}
			#endif

			//? Total utilization meter, frequency/temperature/power are shown per socket below the dot grid
			cpu_meter = Draw::Meter{max(4, b_width - 11), "cpu"};

			if (mid_line) {
				out += Mv::to(y + graph_up_height + 1, x) + Fx::ub + Theme::c("cpu_box") + Symbols::div_left + Theme::c("div_line")
					+ Symbols::h_line * (width - b_width - 2) + Symbols::div_right
					+ Mv::to(y + graph_up_height + 1, x + ((width - b_width) / 2) - ((graph_up_field.size() + graph_lo_field.size()) / 2) - 4)
					+ Theme::c("main_fg") + graph_up_field + Mv::r(1) + "▲▼" + Mv::r(1) + graph_lo_field;
			}
		}

		//? Draw battery if enabled and present
		if (Config::getB("show_battery") and has_battery) {
			static int old_percent{};   // defaults to = 0
			static long old_seconds{};  // defaults to = 0
			static float old_watts{};	// defaults to = 0
			static string old_status;
			static Draw::Meter bat_meter {10, "cpu", true};
			static const std::unordered_map<string, string> bat_symbols = {
				{"charging", "▲"},
				{"discharging", "▼"},
				{"full", "■"},
				{"unknown", "○"}
			};

			const auto& [percent, watts, seconds, status] = current_bat;

			if (redraw or percent != old_percent or (watts != old_watts and Config::getB("show_battery_watts")) or seconds != old_seconds or status != old_status) {
				old_percent = percent;
				old_watts = watts;
				old_seconds = seconds;
				old_status = status;
				const string str_time = (seconds > 0 ? sec_to_dhms(seconds, false, true) : "");
				const string str_percent = to_string(percent) + '%';
				const string str_watts = (watts != -1 and Config::getB("show_battery_watts") ? fmt::format("{:.2f}", watts) + 'W' : "");
				const auto& bat_symbol = bat_symbols.at((bat_symbols.contains(status) ? status : "unknown"));
				const int current_len = (Term::width >= 100 ? 11 : 0) + str_time.size() + str_percent.size() + str_watts.size() + to_string(Config::getI("update_ms")).size();
				const int current_pos = Term::width - current_len - 17;

				if ((bat_pos != current_pos or bat_len != current_len) and bat_pos > 0 and not redraw)
					out += Mv::to(y, bat_pos) + Fx::ub + Theme::c("cpu_box") + Symbols::h_line * (bat_len + 4);
				bat_pos = current_pos;
				bat_len = current_len;

				out += Mv::to(y, bat_pos) + title_left + Theme::c("title") + Fx::b + "BAT" + bat_symbol + ' ' + str_percent
					+ (Term::width >= 100 ? Fx::ub + ' ' + bat_meter(percent) + Fx::b : "")
					+ (not str_time.empty() ? ' ' + Theme::c("title") + str_time : "") + (not str_watts.empty() ? " " + Theme::c("title") + Fx::b + str_watts : "") + Fx::ub + title_right;
			}
		}
		else if (bat_pos > 0) {
			out += Mv::to(y, bat_pos) + Fx::ub + Theme::c("cpu_box") + Symbols::h_line * (bat_len + 4);
			bat_pos = bat_len = 0;
		}

		try {
			//? Cpu/Gpu graphs
			out += Fx::ub + Mv::to(y + 1, x + 1);
			auto draw_graphs = [&](vector<Draw::Graph>& graphs, const int graph_height, const int graph_width, const string& graph_field) {
			#ifdef GPU_SUPPORT
				if (graph_field.starts_with("gpu"))
					if (graph_field.ends_with("totals")) {
						int gpu_drawn = 0;
						for (size_t i = 0; i < gpus.size(); i++) {
							try {
								const auto& gpu_percent = gpus[i].gpu_percent;
								out += graphs[i](safeVal(gpu_percent, graph_field), (data_same or redraw));
							} catch (std::out_of_range& /* unused */) {
								continue;
							}
							if (gpus.size() > 1) {
								auto i_str = to_string(i);
								out += Mv::l(max(0, graph_width-1)) + Mv::u(graph_height/2) + (graph_width > 5 ? "GPU" : "") + i_str
									+ Mv::d(graph_height/2) + Mv::r(max(0, (int)(graph_width - 1 - (graph_width > 5)*3 - i_str.size())));
							}

							if (gpu_drawn + 1 < static_cast<int>(gpus.size()))
								out += Theme::c("div_line") + (Symbols::v_line + Mv::l(1) + Mv::u(1))*graph_height + Mv::r(1) + Mv::d(1);
							gpu_drawn++;
						}
					}
					else
						out += graphs[0](safeVal(Gpu::shared_gpu_percent, graph_field), (data_same or redraw));
				else
			#else
				(void)graph_height;
				(void)graph_width;
			#endif
					out += graphs[0](safeVal(cpu.cpu_percent, graph_field), (data_same or redraw));
			};

			draw_graphs(graphs_upper, graph_up_height, graph_up_width, graph_up_field);
			if (not single_graph) {
				out += Mv::to(y + graph_up_height + 1 + mid_line, x + 1);
				draw_graphs(graphs_lower, graph_low_height, graph_low_width, graph_lo_field);
			}

			//? Uptime
			if (Config::getB("show_uptime")) {
				string upstr = sec_to_dhms(system_uptime());
				if (upstr.size() > 8) {
					upstr.resize(upstr.size() - 3);
					upstr = trans(upstr);
				}
				out += Mv::to(y + (single_graph or not Config::getB("cpu_invert_lower") ? 1 : height - 2), x + 2)
					+ Theme::c("graph_text") + "up" + Mv::r(1) + upstr;
			}

			//? Total utilization meter
			out += Mv::to(b_y + 1, b_x + 1) + Theme::c("main_fg") + Fx::b + "CPU " + cpu_meter(safeVal(cpu.cpu_percent, "total"s).back())
				+ Theme::g("cpu").at(clamp(safeVal(cpu.cpu_percent, "total"s).back(), 0ll, 100ll)) + rjust(to_string(safeVal(cpu.cpu_percent, "total"s).back()), 4) + Theme::c("main_fg") + '%';
		} catch (const std::exception& e) {
			throw std::runtime_error("graphs, clock, meter : " + string{e.what()});
		}

		int n_gpus_to_show = 0;
	#ifdef GPU_SUPPORT
		n_gpus_to_show = show_gpu ? gpus.size() : 0;
	#endif

		auto is_cpu_enabled = [&cpu](const std::int32_t num) -> bool {
			return !cpu.active_cpus.has_value() || std::ranges::find(cpu.active_cpus.value(), num) != cpu.active_cpus.value().end();
		};

		const int n_pkg = max(1, (int)pkg_threads.size());
		//? Vertical layout: meter, per-socket summaries, optional load average and gpu rows, a divider,
		//? then the dot grid anchored to the bottom of the box (aux rows drop out when space is tight)
		const int content_rows = b_height - 2;
		const bool show_aux = (1 + n_pkg + 1 + n_gpus_to_show + grid_rows <= content_rows);
		const int aux_rows = show_aux ? 1 + n_gpus_to_show : 0;
		const bool grid_div = (1 + n_pkg + aux_rows + 1 + grid_rows <= content_rows);
		const int y_grid = b_y + 2 + n_pkg + aux_rows + (grid_div ? 1 : 0);
		const int grid_rows_drawn = max(0, min(grid_rows, b_y + b_height - 2 - y_grid + 1));

		//? Per-socket frequency, temperature and power draw (directly under the total meter)
		try {
			const int avail = b_width - 2;
			for (const int& p : iota(0, n_pkg)) {
				const int row_y = b_y + 2 + p;
				if (row_y > b_y + b_height - 2) break;
				out += Mv::to(row_y, b_x + 1) + Theme::c("main_fg") + Fx::b + "P" + to_string(p) + Fx::ub;
				int used = 2 + (int)to_string(p).size();

				//? Frequency
				string freq;
				if (Config::getB("show_cpu_freq")) {
					if (cmp_less(p, pkg_cpuHz.size()) and not pkg_cpuHz.at(p).empty())
						freq = pkg_cpuHz.at(p);
					else if (n_pkg == 1 and not cpuHz.empty())
						freq = cpuHz;
				}
				if (not freq.empty() and used + 1 + (int)freq.size() <= avail) {
					out += ' ' + Theme::c("main_fg") + freq;
					used += 1 + (int)freq.size();
				}

				//? Temperature: highest of the core sensors belonging to this socket
				if (show_temps) {
					long long pkg_temp = -1;
					if (Config::getB("show_coretemp") and not cpu_temp_only and not thread_to_pkg.empty() and cmp_less(p, (int)pkg_threads.size())) {
						for (const auto& t : pkg_threads.at(p)) {
							if (not safeVal(cpu.temp, t + 1).empty())
								pkg_temp = max(pkg_temp, safeVal(cpu.temp, t + 1).back());
						}
					}
					if (pkg_temp < 0 and p == 0) {
						if (not safeVal(cpu.temp, 0).empty())
							pkg_temp = safeVal(cpu.temp, 0).back();
					}
					if (pkg_temp >= 0 and used + 5 <= avail) {
						const auto [temp, unit] = celsius_to(pkg_temp, temp_scale);
						out += ' ' + Theme::g("temp").at(clamp(pkg_temp * 100 / safe_cpu_temp_max, 0ll, 100ll))
							+ rjust(to_string(temp), 4) + Theme::c("main_fg") + unit;
						used += 5;
					}
				}

				//? Power draw
				if (show_watts) {
					float pkg_w = -1.0f;
					if (cmp_less(p, pkg_watts.size()))
						pkg_w = pkg_watts.at(p);
					else if (n_pkg == 1)
						pkg_w = cpu.usage_watts;
					if (pkg_w >= 0.0f and used + 6 <= avail) {
						const auto clamped_watts = clamp(pkg_w, 0.0f, 999.0f);
						max_observed_pwr = max(max_observed_pwr, clamped_watts);
						out += Theme::g("cached").at(clamp(clamped_watts / max_observed_pwr * 100.0f, 0.0f, 100.0f))
							+ fmt::format(" {:>4.{}f}", clamped_watts, clamped_watts < 9.995f ? 2 : clamped_watts < 99.95f ? 1 : 0)
							+ Theme::c("main_fg") + 'W';
						used += 6;
					}
				}

				if (used < avail)
					out += Fx::ub + string(avail - used, ' ');
			}
		} catch (const std::exception& e) {
			throw std::runtime_error("socket summary : " + string{e.what()});
		}

		//? Per-thread utilization as a grid of graph dots: threads sharing a physical core are adjacent,
		//? ordered by core id, with a separate grid for each socket divided by a vertical line
		try {
			const int grid_avail = b_width - 2;
			std::map<int, vector<std::array<int, 2>>> grid_rows_cells; //? {row, {thread, column}}
			for (const auto& cell : dot_cells)
				grid_rows_cells[cell[1]].push_back({cell[0], cell[2]});

			for (const auto& [gy, cells] : grid_rows_cells) {
				if (gy >= grid_rows_drawn) continue;
				out += Mv::to(y_grid + gy, b_x + 1);
				int cur_col = 0;
				for (const auto& [thread, gc] : cells) {
					if (gc > cur_col)
						out += string(gc - cur_col, ' ');
					const long long util = safeVal(cpu.core_percent, thread).empty() ? 0 : safeVal(cpu.core_percent, thread).back();
					out += (is_cpu_enabled(thread) ? Theme::g("cpu").at(clamp(util, 0ll, 100ll)) : Theme::c("inactive_fg")) + thread_dot;
					cur_col = gc + 1;
				}
				if (cur_col < grid_avail)
					out += Fx::ub + string(grid_avail - cur_col, ' ');
			}

			//? Draw the vertical line separating socket grids
			if (n_pkg > 1) {
				for (const int& gy : iota(0, grid_rows_drawn)) {
					for (int p = 1; p < n_pkg; p++) {
						const int sep_col = p * (per_socket_width + 1) - 1;
						if (sep_col < grid_avail)
							out += Mv::to(y_grid + gy, b_x + 1 + sep_col) + Theme::c("div_line") + Symbols::v_line;
					}
				}
			}

			//? Horizontal divider above the grid (skipped when space is tight)
			if (grid_div)
				out += Mv::to(y_grid - 1, b_x + 1) + Theme::c("div_line") + Symbols::h_line * grid_avail;
		} catch (const std::exception& e) {
			throw std::runtime_error("core dot grid : " + string{e.what()});
		}

		//? Load average
		{
			const int cy = b_y + 2 + n_pkg;
			if (show_aux) {
				string load_avg_pre = "Load avg:";
				string load_avg;

				for (const auto& val : cpu.load_avg) {
					load_avg += fmt::format(" {:.2f}", val);
				}

				int len = load_avg_pre.size() + load_avg.size();
				out += Mv::to(cy, b_x + 1) + string(max(b_width - len - 2, 0), ' ') + Theme::c("main_fg") + Fx::b + load_avg_pre + Fx::ub + load_avg;
			}
		}

	#ifdef GPU_SUPPORT
		//? Gpu brief info
		if (show_gpu and show_aux) {
			unsigned long gpu_row = 0;
			for (unsigned long i = 0; i < gpus.size(); ++i) {
				const int gpu_y = b_y + 3 + n_pkg + (int)gpu_row;
				if (gpu_y > b_y + b_height - 2 - grid_rows_drawn - (grid_div ? 1 : 0)) break;
				out += Mv::to(gpu_y, b_x + 1) + Theme::c("main_fg") + Fx::b + "GPU";
				if (gpus.size() > 1) out += rjust(to_string(i), 1 + (gpus.size() > 9));
				if (gpus[i].supported_functions.gpu_utilization) {
					out += ' ';
					if (b_wide) {
					out += gpu_meters[i](safeVal(gpus[i].gpu_percent, "gpu-totals"s).back())
						+ Theme::g("cpu").at(clamp(safeVal(gpus[i].gpu_percent, "gpu-totals"s).back(), 0ll, 100ll));
					}
					out += rjust(to_string(safeVal(gpus[i].gpu_percent, "gpu-totals"s).back()), 3) + Theme::c("main_fg") + '%';
					if (not b_wide)
						out += ' ';
				}
				if (gpus[i].supported_functions.mem_used and gpus[i].supported_functions.mem_total and b_wide) {
					out += ' ' + Theme::c("inactive_fg") + graph_bg * 5 + Mv::l(5) + Theme::g("used").at(safeVal(gpus[i].gpu_percent, "gpu-vram-totals"s).back())
						+ gpu_mem_graphs[i](safeVal(gpus[i].gpu_percent, "gpu-vram-totals"s), data_same or redraw);
				}
				if (gpus[i].supported_functions.mem_used) {
						out += Theme::c("main_fg")
						+ rjust(floating_humanizer(gpus[i].mem_used, true), 5);
				}
				if (gpus[i].supported_functions.mem_total) {
						out += Theme::c("inactive_fg") + '/' + Theme::c("main_fg") + ljust(floating_humanizer(gpus[i].mem_total, true), 4);
				}
				if (show_temps and gpus[i].supported_functions.temp_info) {
					const auto [temp, unit] = celsius_to(gpus[i].temp.back(), temp_scale);
					out += ' ';
					if (b_wide)
						out += Theme::c("inactive_fg") + graph_bg * 5 + Mv::l(5) + Theme::g("temp").at(clamp(gpus[i].temp.back() * 100 / gpus[i].temp_max, 0ll, 100ll))
							+ gpu_temp_graphs[i](gpus[i].temp, data_same or redraw);
					else out += Theme::g("temp").at(clamp(gpus[i].temp.back() * 100 / gpus[i].temp_max, 0ll, 100ll));
					out += rjust(to_string(temp), 3) + Theme::c("main_fg") + unit;
				}
				if (gpus[i].supported_functions.pwr_usage) {
					out += ' ' + Theme::g("cached").at(clamp(safeVal(gpus[i].gpu_percent, "gpu-pwr-totals"s).back(), 0ll, 100ll))
						+ fmt::format("{:>4.{}f}", gpus[i].pwr_usage / 1000.0, gpus[i].pwr_usage < 10'000 ? 2 : gpus[i].pwr_usage < 100'000 ? 1 : 0) + Theme::c("main_fg") + 'W';
				}

				++gpu_row;
				if (static_cast<int>(gpu_row) >= n_gpus_to_show) break;
			}
		}
	#endif

		redraw = false;
		return out + Fx::reset;
	}

}

#ifdef GPU_SUPPORT
namespace Gpu {
	int min_width = 44, min_height = 7;
	int x = 1, y = 1, width = 44, height = 7, total_height = 0;
	bool shown = false, redraw = true;
	int count = 0;
	string box;

	namespace {

		constexpr double pi = 3.14159265358979323846;

		enum class SymbolStyle { Braille, Block, Tty };

		struct Cell {
			unsigned short bits = 0;
			string glyph;
			int level = -1;
			bool rim = false;
			bool label = false;
			string text_color;
		};

		auto glyph_utf8(char32_t codepoint) -> string {
			string out;
			if (codepoint < 0x80) out += static_cast<char>(codepoint);
			else if (codepoint < 0x800) {
				out += static_cast<char>(0xC0 | (codepoint >> 6));
				out += static_cast<char>(0x80 | (codepoint & 0x3F));
			}
			else {
				out += static_cast<char>(0xE0 | (codepoint >> 12));
				out += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
				out += static_cast<char>(0x80 | (codepoint & 0x3F));
			}
			return out;
		}

		auto display_width(const string& text) -> int {
			return static_cast<int>(ulen(text, true));
		}

		auto pad_left(const string& text, int wanted) -> string {
			const int len = display_width(text);
			if (len >= wanted) return uresize(text, wanted, true);
			return string(wanted - len, ' ') + text;
		}

		auto pad_right(const string& text, int wanted) -> string {
			const int len = display_width(text);
			if (len >= wanted) return uresize(text, wanted, true);
			return text + string(wanted - len, ' ');
		}

		auto trim_copy(string text) -> string {
			return string(trim(text));
		}

		//* One comma-separated list of custom names, indexed by GPU number.
		auto custom_names() -> vector<string> {
			vector<string> names;
			for (const auto& part : ssplit(Config::getS("custom_gpu_names"), ','))
				names.push_back(trim_copy(part));
			return names;
		}

		auto gpu_display_name(const vector<string>& custom, size_t index) -> string {
			if (index < custom.size() and not custom[index].empty()) return custom[index];
			if (index < gpu_names.size()) return gpu_names[index];
			return "GPU " + to_string(index);
		}

		auto short_uuid(const string& uuid) -> string {
			if (uuid.empty() or uuid == "N/A") return "";
			string value = uuid;
			if (value.starts_with("GPU-")) value.erase(0, 4);
			else if (value.starts_with("gpu-")) value.erase(0, 4);
			value = uresize(value, 8, true);
			if (display_width(value) < 4) return "";
			return value;
		}

		//* Compact PCIe rates, keeping the same value in KiB/s units the collectors report.
		auto compact_rate(long long value) -> string {
			if (value <= 0) return "0K";
			static constexpr array<const char*, 4> units = { "K", "M", "G", "T" };
			double scaled = static_cast<double>(value);
			int unit = 0;
			while (scaled >= 1023.5 and unit < 3) {
				scaled /= 1024.0;
				unit++;
			}
			if (scaled >= 9.95) return fmt::format("{:.0f}{}", scaled, units.at(unit));
			return fmt::format("{:.1f}{}", scaled, units.at(unit));
		}

		auto history_peak(const deque<long long>& first, const deque<long long>& second, size_t samples = 64) -> long long {
			long long peak = 0;
			auto scan = [&](const deque<long long>& values) {
				const size_t start = values.size() > samples ? values.size() - samples : 0;
				for (size_t i = start; i < values.size(); i++) peak = max(peak, values[i]);
			};
			scan(first);
			scan(second);
			return max(1LL, peak);
		}

		auto make_sparkline(const deque<long long>& history, int graph_width, const string& gradient,
				const string& symbol, long long max_value) -> string {
			if (graph_width < 1) return "";
			deque<long long> data = history.empty() ? deque<long long>{0} : history;
			Draw::Graph graph(graph_width, 1, gradient, data, symbol, false, false, max_value, 0);
			auto line = graph(data, true);
			//? Draw::Graph pads blank cells with cursor-forward moves. Turn them into real spaces so
			//? overwriting an existing panel row erases old glyphs instead of leaving ghosts behind.
			const auto forward = Mv::r(1);
			for (size_t pos = line.find(forward); pos != string::npos; pos = line.find(forward, pos + 1))
				line.replace(pos, forward.size(), " ");
			return line;
		}

		auto gradient_color(const string& gradient, int level) -> const string& {
			return Theme::g(gradient).at(clamp(level, 0, 100));
		}

		auto parse_style(const string& config_symbol, string& resolved) -> SymbolStyle {
			resolved = Config::getB("tty_mode") ? "tty"s : config_symbol;
			if (resolved == "default") resolved = Config::getS("graph_symbol");
			if (resolved == "tty") return SymbolStyle::Tty;
			if (resolved == "block") return SymbolStyle::Block;
			resolved = "braille";
			return SymbolStyle::Braille;
		}

		class RadialCanvas {
			static constexpr array<array<int, 2>, 4> braille_bits = {{
				{{ 0x01, 0x08 }}, {{ 0x02, 0x10 }}, {{ 0x04, 0x20 }}, {{ 0x40, 0x80 }}
			}};
			static constexpr array<const char*, 16> block_glyphs = {
				" ", "▘", "▝", "▀", "▖", "▌", "▞", "▛",
				"▗", "▚", "▐", "▜", "▄", "▙", "▟", "█"
			};
			//? Vertical size of a terminal cell relative to its width. Using a value above 2 keeps
			//? the same horizontal radius while flattening the circle to match typical cell shapes.
			static constexpr double cell_aspect = 2.5;

			int columns, rows;
			SymbolStyle style;
			string gradient;
			vector<Cell> cells;

			auto at(int column, int row) -> Cell& { return cells.at(static_cast<size_t>(row) * columns + column); }

			void set_dot(int column, int row, unsigned short bit, int kind, int level) {
				if (column < 0 or column >= columns or row < 0 or row >= rows) return;
				auto& cell = at(column, row);
				if (kind == 2) {
					if (style != SymbolStyle::Tty) cell.bits |= bit;
					else cell.glyph = "█";
					cell.level = max(cell.level, level);
					cell.rim = false;
					cell.label = false;
					cell.text_color.clear();
				}
				else if (kind == 1 and cell.level < 0 and not cell.label) {
					if (style != SymbolStyle::Tty) cell.bits |= bit;
					else cell.glyph = "░";
					cell.rim = true;
				}
			}

			void place_labels(int gpu_count, double center_x, double center_y, double radius) {
				if (gpu_count <= 0 or radius < 3.0) return;
				const double slot = 2.0 * pi / gpu_count;
				const double label_radius = radius + 1.4;
				for (int i = 0; i < gpu_count; i++) {
					const double angle = slot * (i + 0.5);
					const double px = center_x + std::sin(angle) * label_radius;
					const double py = center_y - std::cos(angle) * label_radius;
					const auto label = to_string(i);
					const int label_len = static_cast<int>(label.size());
					const int row = static_cast<int>(std::floor(py / cell_aspect));
					const int center_col = static_cast<int>(std::floor(px));
					const int start = center_col - (label_len - 1) / 2;
					if (row < 0 or row >= rows or start < 0 or start + label_len > columns) continue;

					bool free = true;
					for (int j = 0; j < label_len; j++) {
						const auto& cell = cells.at(static_cast<size_t>(row) * columns + start + j);
						if (cell.level >= 0 or cell.label) {
							free = false;
							break;
						}
					}
					if (not free) continue;

					for (int j = 0; j < label_len; j++) {
						auto& cell = at(start + j, row);
						cell.bits = 0;
						cell.rim = false;
						cell.level = -1;
						cell.label = true;
						cell.glyph = string(1, label.at(j));
						cell.text_color = Theme::c("inactive_fg");
					}
				}
			}

		public:
			RadialCanvas(int w, int h, SymbolStyle style, string gradient)
				: columns(max(1, w)), rows(max(1, h)), style(style), gradient(std::move(gradient)),
				  cells(static_cast<size_t>(max(1, w)) * max(1, h)) {}

			void render(const vector<const deque<long long>*>& histories, bool draw_labels) {
				const int gpu_count = static_cast<int>(histories.size());
				if (gpu_count <= 0) return;

				const double center_x = columns / 2.0;
				const double center_y = rows * cell_aspect / 2.0;
				const double pad_x = columns >= 18 ? 3.2 : 1.2;
				const double pad_y = rows >= 8 ? 1.8 : 0.6;
				const double radius = min(columns / 2.0 - pad_x, rows - pad_y);
				if (radius < 1.0) return;

				const double slot = 2.0 * pi / gpu_count;
				//? Leave a constant gap between GPU sectors; the remaining slot width represents 100%.
				const double usable_half_slot = slot * 0.5 * (gpu_count > 1 ? 0.86 : 0.95);
				//? Number of distinct time rings that fit along the radius for this dot resolution.
				const double ring_step = style == SymbolStyle::Braille ? 0.5
					: (style == SymbolStyle::Block ? 0.75 : 1.5);
				const int max_rings = max(2, min(256, static_cast<int>(radius / ring_step)));

				auto classify = [&](double px, double py, int& level) -> int {
					const double dx = px - center_x;
					const double dy = py - center_y;
					const double dist = std::hypot(dx, dy);
					if (dist > radius + 0.2) return 0;

					if (dist <= radius) {
						double angle = std::atan2(dx, -dy);
						if (angle < 0) angle += 2.0 * pi;
						if (angle >= 2.0 * pi) angle = 0;
						const int index = clamp(static_cast<int>(angle / slot), 0, gpu_count - 1);
						const auto* history = histories.at(index);
						if (history != nullptr and not history->empty()) {
							const int visible = min(static_cast<int>(history->size()), max_rings);
							//? The outer edge is the newest sample; moving toward the center walks back in time.
							const double radial = clamp(dist / radius, 0.0, 1.0);
							const int age = clamp(static_cast<int>((1.0 - radial) * visible), 0, visible - 1);
							const long long value = clamp(history->at(history->size() - 1 - age), 0LL, 100LL);
							if (value > 0) {
								const double center_angle = slot * (index + 0.5);
								double delta = angle - center_angle;
								while (delta > pi) delta -= 2.0 * pi;
								while (delta < -pi) delta += 2.0 * pi;
								const double arc_half_width = usable_half_slot * static_cast<double>(value) / 100.0;
								if (std::abs(delta) <= arc_half_width) {
									level = static_cast<int>(value);
									return 2;
								}
							}
						}
						//? A thin radial spoke separates adjacent devices without competing with their arcs.
						if (gpu_count > 1 and dist >= 0.45) {
							const double fraction = angle / slot - static_cast<int>(angle / slot);
							const double boundary_angle = min(fraction, 1.0 - fraction) * slot;
							const double half_width = style == SymbolStyle::Tty ? 0.65
								: (style == SymbolStyle::Block ? 0.48 : 0.36);
							if (boundary_angle * dist <= half_width) return 1;
						}
					}
					if (dist >= radius - 0.45 and dist <= radius + 0.2) return 1;
					return 0;
				};

				if (style == SymbolStyle::Braille) {
					for (int gy = 0; gy < rows * 4; gy++) {
						for (int gx = 0; gx < columns * 2; gx++) {
							const double px = (gx + 0.5) / 2.0;
							const double py = (gy + 0.5) / 4.0 * cell_aspect;
							int level = 0;
							const int kind = classify(px, py, level);
							if (kind != 0)
								set_dot(gx / 2, gy / 4, static_cast<unsigned short>(braille_bits.at(gy % 4).at(gx % 2)), kind, level);
						}
					}
				}
				else if (style == SymbolStyle::Block) {
					for (int gy = 0; gy < rows * 2; gy++) {
						for (int gx = 0; gx < columns * 2; gx++) {
							const double px = (gx + 0.5) / 2.0;
							const double py = (gy + 0.5) / 2.0 * cell_aspect;
							int level = 0;
							const int kind = classify(px, py, level);
							if (kind != 0)
								set_dot(gx / 2, gy / 2, static_cast<unsigned short>(1u << ((gy % 2) * 2 + (gx % 2))), kind, level);
						}
					}
				}
				else {
					for (int gy = 0; gy < rows; gy++) {
						for (int gx = 0; gx < columns; gx++) {
							int level = 0;
							const int kind = classify(gx + 0.5, (gy + 0.5) * cell_aspect, level);
							if (kind != 0) set_dot(gx, gy, 0, kind, level);
						}
					}
				}

				if (draw_labels) place_labels(gpu_count, center_x, center_y, radius);
			}

			auto lines() const -> vector<string> {
				vector<string> result;
				result.reserve(rows);
				for (int row = 0; row < rows; row++) {
					string line = Fx::reset;
					string last_color;
					for (int column = 0; column < columns; column++) {
						const auto& cell = cells.at(static_cast<size_t>(row) * columns + column);
						string glyph;
						string color;
						if (cell.label) {
							glyph = cell.glyph;
							color = cell.text_color;
						}
						else if (style == SymbolStyle::Tty) {
							glyph = cell.glyph.empty() ? " "s : cell.glyph;
							if (cell.level >= 0) color = gradient_color(gradient, cell.level);
							else if (cell.rim) color = Theme::c("inactive_fg");
						}
						else {
							if (style == SymbolStyle::Braille)
								glyph = cell.bits == 0 ? " "s : glyph_utf8(static_cast<char32_t>(0x2800 + cell.bits));
							else
								glyph = block_glyphs.at(cell.bits & 0x0F);
							if (cell.level >= 0) color = gradient_color(gradient, cell.level);
							else if (cell.rim) color = Theme::c("inactive_fg");
						}
						if (not color.empty() and color != last_color) {
							line += color;
							last_color = color;
						}
						else if (color.empty() and not last_color.empty()) {
							line += Fx::reset;
							last_color.clear();
						}
						line += glyph;
					}
					line += Fx::reset;
					result.push_back(std::move(line));
				}
				return result;
			}
		};

		struct RowFields {
			string name, uuid, temp, power, clock_core, clock_mem;
			string tx, rx, bus;
			int temp_level = 0, power_level = 0;
			bool has_uuid = false, has_temp = false, has_power = false, has_core = false, has_mem_clock = false;
			bool has_txrx = false, has_bus = false;
			long long tx_raw = 0, rx_raw = 0;
			int bus_level = 0;
		};

		auto collect_row_fields(const vector<gpu_info>& gpus, const vector<string>& custom,
				const string& temp_scale, bool show_temps) -> vector<RowFields> {
			vector<RowFields> rows;
			rows.reserve(gpus.size());
			for (size_t i = 0; i < gpus.size(); i++) {
				const auto& gpu = gpus[i];
				RowFields row;
				row.name = gpu_display_name(custom, i);
				row.uuid = short_uuid(gpu.uuid);
				row.has_uuid = not row.uuid.empty();

				if (show_temps and gpu.supported_functions.temp_info and not gpu.temp.empty()) {
					const auto [temp, unit] = celsius_to(gpu.temp.back(), temp_scale);
					row.temp = to_string(temp) + unit;
					row.temp_level = clamp(static_cast<int>(gpu.temp.back() * 100 / max(1LL, gpu.temp_max)), 0, 100);
					row.has_temp = true;
				}
				if (gpu.supported_functions.pwr_usage) {
					row.power = fmt::format("{:.0f}W", gpu.pwr_usage / 1000.0);
					row.power_level = clamp(static_cast<int>(gpu.pwr_usage * 100 / max(1LL, gpu.pwr_max_usage)), 0, 100);
					row.has_power = true;
				}
				if (gpu.supported_functions.gpu_clock) {
					row.clock_core = to_string(gpu.gpu_clock_speed) + "M";
					row.has_core = true;
				}
				if (gpu.supported_functions.mem_clock and gpu.mem_clock_speed > 0) {
					row.clock_mem = to_string(gpu.mem_clock_speed) + "M";
					row.has_mem_clock = true;
				}
				if (not row.has_core and row.has_mem_clock) {
					row.clock_core = row.clock_mem;
					row.has_core = true;
					row.has_mem_clock = false;
					row.clock_mem.clear();
				}
				if (gpu.supported_functions.pcie_txrx and gpu.pcie_tx >= 0 and gpu.pcie_rx >= 0
					and not gpu.pcie_tx_history.empty() and not gpu.pcie_rx_history.empty()) {
					row.tx = compact_rate(gpu.pcie_tx);
					row.rx = compact_rate(gpu.pcie_rx);
					row.tx_raw = gpu.pcie_tx;
					row.rx_raw = gpu.pcie_rx;
					row.has_txrx = true;
				}
				if (gpu.supported_functions.mem_utilization and not gpu.mem_utilization_percent.empty()) {
					row.bus_level = clamp(static_cast<int>(gpu.mem_utilization_percent.back()), 0, 100);
					row.bus = to_string(row.bus_level) + "%";
					row.has_bus = true;
				}
				rows.push_back(std::move(row));
			}
			return rows;
		}

		struct ListWidths {
			int index = 1, name = 8, temp = 0, power = 0, clock = 0, clock_mem = 0;
			int uuid = 0, tx_val = 0, rx_val = 0, bus_val = 0;
			int tx_graph = 0, rx_graph = 0, bus_graph = 0;
			bool any_uuid = false, any_temp = false, any_power = false, any_core = false, any_mem_clock = false;
			bool any_txrx = false, any_bus = false;
			bool show_uuid = false, show_dual_clock = false;
		};

		auto rich_list_widths(const vector<RowFields>& rows, int available) -> ListWidths {
			ListWidths w;
			const int gpu_count = static_cast<int>(rows.size());
			w.index = max(1, static_cast<int>(to_string(max(0, gpu_count - 1)).size()));
			int longest_name = 8;
			for (const auto& row : rows) {
				longest_name = max(longest_name, display_width(row.name));
				w.any_uuid = w.any_uuid or row.has_uuid;
				w.any_temp = w.any_temp or row.has_temp;
				w.any_power = w.any_power or row.has_power;
				w.any_core = w.any_core or row.has_core;
				w.any_mem_clock = w.any_mem_clock or row.has_mem_clock;
				w.any_txrx = w.any_txrx or row.has_txrx;
				w.any_bus = w.any_bus or row.has_bus;
				if (row.has_temp) w.temp = max(w.temp, display_width(row.temp));
				if (row.has_power) w.power = max(w.power, display_width(row.power));
				if (row.has_core) w.clock = max(w.clock, display_width(row.clock_core));
				if (row.has_mem_clock) w.clock_mem = max(w.clock_mem, display_width(row.clock_mem));
				if (row.has_txrx) {
					w.tx_val = max(w.tx_val, display_width(row.tx));
					w.rx_val = max(w.rx_val, display_width(row.rx));
				}
				if (row.has_bus) w.bus_val = max(w.bus_val, display_width(row.bus));
			}
			w.index = max(1, static_cast<int>(to_string(max(0, gpu_count - 1)).size()));
			w.name = clamp(longest_name, 8, 28);

			auto plot_cost = [&](int graph) {
				int cost = 0;
				if (w.any_txrx) cost += 2 + 1 + graph + 1 + w.tx_val + 1 + 2 + 1 + graph + 1 + w.rx_val;
				if (w.any_bus) {
					if (w.any_txrx) cost += 1;
					cost += 3 + 1 + graph + 1 + w.bus_val;
				}
				return cost;
			};
			auto total = [&](int name, int graph, bool uuid, bool dual) {
				int cost = w.index + 1 + name;
				if (w.any_temp) cost += 1 + w.temp;
				if (w.any_power) cost += 1 + w.power;
				if (w.any_core) cost += 1 + w.clock + (dual ? 1 + w.clock_mem : 0);
				if (uuid) cost += 1 + 8;
				if (w.any_txrx or w.any_bus) cost += 1 + plot_cost(graph);
				return cost;
			};

			w.tx_graph = w.rx_graph = w.bus_graph = 3;
			int name_width = 8;
			int extra = available - total(name_width, 3, false, false);
			while (extra < 0 and w.tx_graph > 2) {
				w.tx_graph--;
				w.rx_graph--;
				w.bus_graph--;
				extra = available - total(name_width, w.tx_graph, false, false);
			}
			while (extra < 0 and name_width > 4) {
				name_width--;
				extra = available - total(name_width, w.tx_graph, false, false);
			}

			// Optional columns are added in order of importance: UUID, memory clock, name, plot width.
			if (w.any_uuid and extra >= 9) {
				w.show_uuid = true;
				extra -= 9;
			}
			if (w.any_mem_clock and extra >= 1 + w.clock_mem) {
				w.show_dual_clock = true;
				extra -= 1 + w.clock_mem;
			}
			while (extra > 0 and name_width < min(longest_name, 32)) {
				name_width++;
				extra--;
			}
			while (extra > 0) {
				bool grew = false;
				if (w.any_txrx and w.tx_graph < 12 and extra >= 2) {
					w.tx_graph++;
					w.rx_graph++;
					extra -= 2;
					grew = true;
				}
				if (w.any_bus and w.bus_graph < 12 and extra > 0) {
					w.bus_graph++;
					extra--;
					grew = true;
				}
				if (extra == 1 and w.any_txrx and w.tx_graph < 12) {
					w.tx_graph++;
					extra--;
					grew = true;
				}
				if (not grew) break;
				if (w.tx_graph >= 12 and w.bus_graph >= 12) break;
			}
			if (extra > 0 and name_width < 36) {
				const int add = min(extra, 36 - name_width);
				name_width += add;
				extra -= add;
			}
			w.name = name_width;
			return w;
		}

		auto draw_rich_list(const vector<gpu_info>& gpus, const vector<RowFields>& rows, const ListWidths& w,
				const GpuPanel::Rect& rect, int inner_x, int inner_y, const string& graph_symbol) -> string {
			if (rect.width < 4 or rect.height < 2) return "";
			const int text_x = inner_x + rect.x + 1;
			const int available = rect.width - 2;
			const int first_row_y = inner_y + rect.y + 1;
			const int visible_rows = rect.height - 1;

			// Region title
			string out = Mv::to(inner_y + rect.y, inner_x + rect.x + 1) + Theme::c("title") + Fx::b + "GPUs" + Fx::ub + Fx::reset;

			const int clock_width = w.clock + (w.show_dual_clock ? 1 + w.clock_mem : 0);
			const int tx_zero_width = 2 + 1 + w.tx_graph + 1 + w.tx_val;
			const int bus_zero_width = 3 + 1 + w.bus_graph + 1 + w.bus_val;
			const bool any_plots = w.any_txrx or w.any_bus;

			for (int i = 0; i < visible_rows and i < static_cast<int>(gpus.size()); i++) {
				const auto& gpu = gpus[i];
				const auto& row = rows[i];
				string line = Mv::to(first_row_y + i, text_x);
				int used = 0;
				auto append_plain = [&](const string& text) {
					line += text;
					used += display_width(text);
				};
				auto append_text = [&](const string& text, int wanted, const string& color, bool right = true, bool bold = false) {
					const auto fitted = right ? pad_left(text, wanted) : pad_right(text, wanted);
					if (not color.empty()) line += color;
					if (bold) line += Fx::b;
					line += fitted;
					if (bold) line += Fx::ub;
					line += Fx::reset;
					used += wanted;
				};

				append_text(to_string(i), w.index, Theme::c("inactive_fg"));
				append_plain(" ");
				append_text(row.name, w.name, Theme::c("main_fg"), false, true);
				if (w.show_uuid) {
					append_plain(" ");
					append_text(row.has_uuid ? row.uuid : "", 8, Theme::c("inactive_fg"), false);
				}
				if (w.any_temp) {
					append_plain(" ");
					append_text(row.has_temp ? row.temp : "-", w.temp, row.has_temp ? gradient_color("temp", row.temp_level) : Theme::c("inactive_fg"));
				}
				if (w.any_power) {
					append_plain(" ");
					append_text(row.has_power ? row.power : "-", w.power, row.has_power ? gradient_color("cached", row.power_level) : Theme::c("inactive_fg"));
				}
				if (w.any_core) {
					append_plain(" ");
					string clock;
					if (row.has_core) {
						clock = row.clock_core;
						if (w.show_dual_clock and row.has_mem_clock) clock += "/" + row.clock_mem;
					}
					append_text(clock, clock_width, row.has_core ? Theme::c("title") : Theme::c("inactive_fg"));
				}

				if (any_plots) {
					append_plain(" ");
					if (w.any_txrx) {
						if (row.has_txrx) {
							const long long peak = history_peak(gpu.pcie_tx_history, gpu.pcie_rx_history);
							const int tx_level = clamp(static_cast<int>(row.tx_raw * 100 / peak), 0, 100);
							const int rx_level = clamp(static_cast<int>(row.rx_raw * 100 / peak), 0, 100);
							line += Theme::c("inactive_fg") + "TX "s;
							line += make_sparkline(gpu.pcie_tx_history, w.tx_graph, "upload", graph_symbol, peak);
							line += " " + gradient_color("upload", tx_level) + pad_left(row.tx, w.tx_val) + Fx::reset;
							line += " " + Theme::c("inactive_fg") + "RX "s;
							line += make_sparkline(gpu.pcie_rx_history, w.rx_graph, "download", graph_symbol, peak);
							line += " " + gradient_color("download", rx_level) + pad_left(row.rx, w.rx_val) + Fx::reset;
						}
						else append_plain(string(tx_zero_width * 2 + 1, ' '));
						used += tx_zero_width * 2 + 1;
					}
					if (w.any_bus) {
						if (w.any_txrx) append_plain(" ");
						if (row.has_bus) {
							line += Theme::c("inactive_fg") + "BUS "s;
							line += make_sparkline(gpu.mem_utilization_percent, w.bus_graph, "free", graph_symbol, 100);
							line += " " + gradient_color("free", row.bus_level) + pad_left(row.bus, w.bus_val) + Fx::reset;
						}
						else append_plain(string(bus_zero_width, ' '));
						used += bus_zero_width;
					}
				}
				if (used < available) append_plain(string(available - used, ' '));
				out += line + Fx::reset;
			}
			// Clear any remaining rows in the list region (keeps resizes and shrinking GPU counts clean).
			for (int i = max(0, static_cast<int>(gpus.size())); i < visible_rows; i++)
				out += Mv::to(first_row_y + i, text_x) + string(available, ' ');
			return out;
		}

		auto draw_compact_list(const vector<gpu_info>& gpus, const vector<RowFields>& rows,
				const GpuPanel::Rect& rect, int inner_x, int inner_y) -> string {
			if (rect.width < 4 or rect.height < 1) return "";
			const int text_x = inner_x + rect.x + 1;
			const int available = rect.width - 2;
			const int gpu_count = static_cast<int>(gpus.size());

			int index_width = max(1, static_cast<int>(to_string(max(0, gpu_count - 1)).size()));
			int name_longest = 8;
			int temp_width = 0;
			bool any_uuid = false, any_temp = false, any_compute = false, any_vram = false, any_bus = false;
			vector<long long> compute(gpus.size(), 0), vram(gpus.size(), 0), bus(gpus.size(), 0);
			vector<bool> has_compute(gpus.size(), false), has_vram(gpus.size(), false), has_bus(gpus.size(), false);
			for (size_t i = 0; i < gpus.size(); i++) {
				const auto& gpu = gpus[i];
				name_longest = max(name_longest, display_width(rows[i].name));
				any_uuid = any_uuid or rows[i].has_uuid;
				any_temp = any_temp or rows[i].has_temp;
				if (rows[i].has_temp) temp_width = max(temp_width, display_width(rows[i].temp));
				if (gpu.supported_functions.gpu_utilization and not gpu.gpu_percent.at("gpu-totals").empty()) {
					compute[i] = gpu.gpu_percent.at("gpu-totals").back();
					has_compute[i] = true;
					any_compute = true;
				}
				if (gpu.supported_functions.mem_used and gpu.supported_functions.mem_total
					and not gpu.gpu_percent.at("gpu-vram-totals").empty()) {
					vram[i] = gpu.gpu_percent.at("gpu-vram-totals").back();
					has_vram[i] = true;
					any_vram = true;
				}
				if (gpu.supported_functions.mem_utilization and not gpu.mem_utilization_percent.empty()) {
					bus[i] = gpu.mem_utilization_percent.back();
					has_bus[i] = true;
					any_bus = true;
				}
			}

			const int compute_width = 4, vram_width = 4, bus_width = 4;
			bool show_bus = any_bus, show_uuid = any_uuid, show_vram = any_vram, show_temp = any_temp, show_compute = any_compute;
			int name_width = clamp(name_longest, 8, 28);
			auto total_width = [&]() {
				int cost = index_width + 1 + name_width;
				if (show_uuid) cost += 1 + 8;
				if (show_temp) cost += 1 + temp_width;
				if (show_compute) cost += 1 + compute_width;
				if (show_vram) cost += 1 + vram_width;
				if (show_bus) cost += 1 + bus_width;
				return cost;
			};
			// Prioritize the requested fallback fields: name, temp, compute, memory. Optional columns go last.
			while (total_width() > available and show_uuid) show_uuid = false;
			while (total_width() > available and show_bus) show_bus = false;
			while (total_width() > available and name_width > 4) name_width--;
			int extra = available - total_width();
			if (not show_bus and any_bus and extra >= 1 + bus_width) { show_bus = true; extra -= 1 + bus_width; }
			if (not show_uuid and any_uuid and extra >= 1 + 8) { show_uuid = true; extra -= 1 + 8; }
			while (extra > 0 and name_width < min(name_longest, 36)) { name_width++; extra--; }
			extra = available - total_width();

			auto label_cell = [&](const string& text, int width, bool right = false) {
				return Theme::c("inactive_fg") + (right ? pad_left(text, width) : pad_right(text, width)) + Fx::reset;
			};
			string out = Mv::to(inner_y + rect.y, text_x);
			int used = 0;
			auto add = [&](const string& text) { out += text; used += display_width(text); };
			add(label_cell("#", index_width, true));
			add(" ");
			add(label_cell("NAME", name_width));
			if (show_uuid) { add(" "); add(label_cell("UUID", 8)); }
			if (show_temp) { add(" "); add(label_cell("TEMP", temp_width, true)); }
			if (show_compute) { add(" "); add(label_cell("COMP", compute_width, true)); }
			if (show_vram) { add(" "); add(label_cell("VRAM", vram_width, true)); }
			if (show_bus) { add(" "); add(label_cell("BUS", bus_width, true)); }
			if (used < available) add(string(available - used, ' '));
			out += Fx::reset;

			const int visible_rows = rect.height - 1;
			for (int i = 0; i < visible_rows and i < gpu_count; i++) {
				string line = Mv::to(inner_y + rect.y + 1 + i, text_x);
				used = 0;
				auto append_plain = [&](const string& text) { line += text; used += display_width(text); };
				auto append_text = [&](const string& text, int wanted, const string& color, bool right = true, bool bold = false) {
					if (not color.empty()) line += color;
					if (bold) line += Fx::b;
					line += right ? pad_left(text, wanted) : pad_right(text, wanted);
					if (bold) line += Fx::ub;
					line += Fx::reset;
					used += wanted;
				};
				append_text(to_string(i), index_width, Theme::c("inactive_fg"));
				append_plain(" ");
				append_text(rows[i].name, name_width, Theme::c("main_fg"), false, true);
				if (show_uuid) {
					append_plain(" ");
					append_text(rows[i].has_uuid ? rows[i].uuid : "-", 8, Theme::c("inactive_fg"), false);
				}
				if (show_temp) {
					append_plain(" ");
					append_text(rows[i].has_temp ? rows[i].temp : "-", temp_width,
						rows[i].has_temp ? gradient_color("temp", rows[i].temp_level) : Theme::c("inactive_fg"));
				}
				if (show_compute) {
					append_plain(" ");
					append_text(has_compute[i] ? to_string(compute[i]) + "%" : "-", compute_width,
						has_compute[i] ? gradient_color("cpu", static_cast<int>(compute[i])) : Theme::c("inactive_fg"));
				}
				if (show_vram) {
					append_plain(" ");
					append_text(has_vram[i] ? to_string(vram[i]) + "%" : "-", vram_width,
						has_vram[i] ? gradient_color("used", static_cast<int>(vram[i])) : Theme::c("inactive_fg"));
				}
				if (show_bus) {
					append_plain(" ");
					append_text(has_bus[i] ? to_string(bus[i]) + "%" : "-", bus_width,
						has_bus[i] ? gradient_color("free", static_cast<int>(bus[i])) : Theme::c("inactive_fg"));
				}
				if (used < available) append_plain(string(available - used, ' '));
				out += line + Fx::reset;
			}
			// Clear unused rows inside the region.
			for (int i = max(0, gpu_count); i < visible_rows; i++)
				out += Mv::to(inner_y + rect.y + 1 + i, text_x) + string(available, ' ') + Fx::reset;
			return out;
		}

	} // namespace

	string draw(const vector<gpu_info>& gpus, bool force_redraw, bool data_same) {
		(void) data_same;
		if (Runner::stopping) return "";
		if (width < 4 or height < 3) return "";
		if (gpus.empty()) return "";
		if (force_redraw) redraw = true;

		//* Paint the cleared box only when the layout changed. Re-blanking the whole panel every
		//* update makes terminals flash before the dynamic content is drawn on top.
		string out;
		if (redraw) {
			if (box.empty())
				box = Draw::createBox(x, y, width, height, Theme::c("cpu_box"), true, "gpu", "", 5);
			out += box;
		}
		const int inner_x = x + 1, inner_y = y + 1;
		const int inner_w = width - 2, inner_h = height - 2;
		const auto panel = GpuPanel::compute_layout(inner_w, inner_h, static_cast<int>(gpus.size()));
		if (panel.mode == GpuPanel::Mode::None) {
			redraw = false;
			return out + Fx::reset;
		}

		string graph_symbol;
		const auto style = parse_style(Config::getS("graph_symbol_gpu"), graph_symbol);
		const bool show_temps = Config::getB("check_temp");
		const auto custom = custom_names();
		const auto rows = collect_row_fields(gpus, custom, Config::getS("temp_scale"), show_temps);

		if (panel.mode == GpuPanel::Mode::Compact) {
			out += draw_compact_list(gpus, rows, panel.list, inner_x, inner_y);
			redraw = false;
			return out + Fx::reset;
		}

		auto render_radial = [&](const GpuPanel::Rect& rect, const string& title,
				const vector<const deque<long long>*>& histories, const string& gradient) {
			if (rect.height < 2 or rect.width < 4) return;
			string part;
			const int title_len = static_cast<int>(title.size());
			const int title_x = inner_x + rect.x + max(0, (rect.width - title_len) / 2);
			part += Mv::to(inner_y + rect.y, title_x) + Theme::c("title") + Fx::b + title + Fx::ub + Fx::reset;

			RadialCanvas canvas(rect.width, rect.height - 1, style, gradient);
			canvas.render(histories, true);
			const auto lines = canvas.lines();
			for (int row = 0; row < rect.height - 1; row++)
				part += Mv::to(inner_y + rect.y + 1 + row, inner_x + rect.x) + lines.at(row);
			out += part;
		};

		vector<const deque<long long>*> compute_histories, vram_histories;
		compute_histories.reserve(gpus.size());
		vram_histories.reserve(gpus.size());
		for (const auto& gpu : gpus) {
			const auto& compute_history = gpu.gpu_percent.at("gpu-totals");
			const auto& vram_history = gpu.gpu_percent.at("gpu-vram-totals");
			const bool has_compute = gpu.supported_functions.gpu_utilization and not compute_history.empty();
			const bool has_vram = gpu.supported_functions.mem_used and gpu.supported_functions.mem_total and not vram_history.empty();
			compute_histories.push_back(has_compute ? &compute_history : nullptr);
			vram_histories.push_back(has_vram ? &vram_history : nullptr);
		}
		render_radial(panel.compute, "COMPUTE", compute_histories, "cpu");
		render_radial(panel.vram, "VRAM", vram_histories, "used");

		if (panel.mode == GpuPanel::Mode::Horizontal) {
			for (const int sep : panel.vertical_separators) {
				if (sep < 0) continue;
				for (int row = 0; row < inner_h; row++)
					out += Mv::to(inner_y + row, inner_x + sep) + Theme::c("div_line") + Symbols::v_line;
			}
		}
		else if (panel.mode == GpuPanel::Mode::Vertical) {
			for (const int sep : panel.horizontal_separators) {
				if (sep < 0) continue;
				out += Mv::to(inner_y + sep, inner_x) + Theme::c("div_line") + Symbols::h_line * inner_w;
			}
		}

		if (panel.list.width >= 4 and panel.list.height >= 2) {
			const int available = panel.list.width - 2;
			const auto widths = rich_list_widths(rows, available);
			out += draw_rich_list(gpus, rows, widths, panel.list, inner_x, inner_y, graph_symbol);
		}

		redraw = false;
		return out + Fx::reset;
	}

}
#endif


namespace Mem {
	int width_p = 45, height_p = 40;
	int min_width = 36, min_height = 10;
	int x = 1, y, width = 20, height;
	int mem_width, disks_width, divider, item_height, mem_size, mem_meter, graph_height, disk_meter;
	int disks_io_h = 0;
	int disks_io_half = 0;
	bool shown = true, redraw = true;
	string box;
	std::unordered_map<string, Draw::Meter> mem_meters;
	std::unordered_map<string, Draw::Graph> mem_graphs;
	std::unordered_map<string, Draw::Meter> disk_meters_used;
	std::unordered_map<string, Draw::Meter> disk_meters_free;
	std::unordered_map<string, Draw::Graph> io_graphs;

	string draw(const mem_info& mem, bool force_redraw, bool data_same) {
		if (Runner::stopping) return "";
		if (force_redraw) redraw = true;
		auto show_swap = Config::getB("show_swap");
		auto swap_disk = Config::getB("swap_disk");
		auto show_disks = Config::getB("show_disks");
		auto show_io_stat = Config::getB("show_io_stat");
		auto io_mode = Config::getB("io_mode");
		auto io_graph_combined = Config::getB("io_graph_combined");
		auto use_graphs = Config::getB("mem_graphs");
		auto tty_mode = Config::getB("tty_mode");
		auto& graph_symbol = (tty_mode ? "tty" : Config::getS("graph_symbol_mem"));
		auto& graph_bg = Symbols::graph_symbols.at((graph_symbol == "default" ? Config::getS("graph_symbol") + "_up" : graph_symbol + "_up")).at(6);
		auto totalMem = Mem::get_totalMem();
		string out;
		out.reserve(height * width);

		//* Redraw elements not needed to be updated every cycle
		if (redraw) {
			out += box;
			mem_meters.clear();
			mem_graphs.clear();
			disk_meters_free.clear();
			disk_meters_used.clear();
			io_graphs.clear();

			//? Mem graphs and meters
			for (const auto& name : mem_names) {

				if (use_graphs)
					mem_graphs[name] = Draw::Graph{mem_meter, graph_height, name, safeVal(mem.percent, name), graph_symbol};
				else
					mem_meters[name] = Draw::Meter{mem_meter, name};
			}
			if (show_swap and has_swap) {
				for (const auto& name : swap_names) {
					if (use_graphs)
						mem_graphs[name] = Draw::Graph{mem_meter, graph_height, name.substr(5), safeVal(mem.percent, name), graph_symbol};
					else
						mem_meters[name] = Draw::Meter{mem_meter, name.substr(5)};
				}
			}

			//? Disk meters and io graphs
			if (show_disks) {
				if (show_io_stat or io_mode) {
					std::unordered_map<string, int> custom_speeds;
					int half_height = 0;
					if (io_mode) {
						disks_io_h = max((int)floor((double)(height - 2 - (disk_ios * 2)) / max(1, disk_ios)), (io_graph_combined ? 1 : 2));
						half_height = ceil((double)disks_io_h / 2);

						if (not Config::getS("io_graph_speeds").empty()) {
							auto split = ssplit(Config::getS("io_graph_speeds"));
							for (const auto& entry : split) {
								auto vals = ssplit(entry, ':');
								if (vals.size() == 2 and mem.disks.contains(vals.at(0)) and isint(vals.at(1)))
									try {
										custom_speeds[vals.at(0)] = std::stoi(vals.at(1));
									}
									catch (const std::out_of_range&) { continue; }
							}
						}
					}

					for (const auto& [name, disk] : mem.disks) {
						if (disk.io_read.empty()) continue;

						io_graphs[name + "_activity"] = Draw::Graph{disks_width - 6, 1, "available", disk.io_activity, graph_symbol};

						if (io_mode) {
							//? Create one combined graph for IO read/write if enabled
							long long speed = static_cast<long long>(custom_speeds.contains(name) ? custom_speeds.at(name) : 100) << 20;
							if (io_graph_combined) {
								deque<long long> combined(disk.io_read.size(), 0);
								rng::transform(disk.io_read, disk.io_write, combined.begin(), std::plus<long long>());
								io_graphs[name] = Draw::Graph{
									disks_width, disks_io_h, "available", combined,
									graph_symbol, false, true, speed};
							}
							else {
								io_graphs[name + "_read"] = Draw::Graph{
									disks_width, half_height, "free",
									disk.io_read, graph_symbol, false,
									true, speed};
								io_graphs[name + "_write"] = Draw::Graph{
									disks_width, disks_io_h - half_height,
									"used", disk.io_write, graph_symbol,
									true, true, speed};
							}
						}
					}
				}

				for (int i = 0; const auto& [name, ignored] : mem.disks) {
					if (i * 2 > height - 2) break;
					disk_meters_used[name] = Draw::Meter{disk_meter, "used"};
					if (cmp_less_equal(mem.disks.size() * 3, height - 1))
						disk_meters_free[name] = Draw::Meter{disk_meter, "free"};
				}

				out += Mv::to(y, x + width - 6) + Fx::ub + Theme::c("mem_box") + Symbols::title_left + (io_mode ? Fx::b : "") + Theme::c("hi_fg")
				+ 'i' + Theme::c("title") + 'o' + Fx::ub + Theme::c("mem_box") + Symbols::title_right;
				Input::mouse_mappings["i"] = {y, x + width - 5, 1, 2};
			}

		}

		//? Mem and swap
		int cx = 1, cy = 1;
		string divider = (graph_height > 0 ? Mv::l(2) + Theme::c("mem_box") + Symbols::div_left + Theme::c("div_line") + Symbols::h_line * (mem_width - 1)
						+ (show_disks ? "" : Theme::c("mem_box")) + Symbols::div_right + Mv::l(mem_width - 1) + Theme::c("main_fg") : "");
		string up = (graph_height >= 2 ? Mv::l(mem_width - 2) + Mv::u(graph_height - 1) : "");
		bool big_mem = mem_width > 21;

		out += Mv::to(y + 1, x + 2) + Theme::c("title") + Fx::b + "Total:" + rjust(floating_humanizer(totalMem), mem_width - 9) + Fx::ub + Theme::c("main_fg");
		vector<string> comb_names (mem_names.begin(), mem_names.end());
		if (show_swap and has_swap and not swap_disk) comb_names.insert(comb_names.end(), swap_names.begin(), swap_names.end());
		for (const auto& name : comb_names) {
			if (cy > height - 4) break;
			string title;
			if (name == "swap_used") {
				if (cy > height - 5) break;
				if (height - cy > 6) {
					if (graph_height > 0) out += Mv::to(y+1+cy, x+1+cx) + divider;
					cy += 1;
				}
				out += Mv::to(y+1+cy, x+1+cx) + Theme::c("title") + Fx::b + "Swap:" + rjust(floating_humanizer(safeVal(mem.stats, "swap_total"s)), mem_width - 8)
					+ Theme::c("main_fg") + Fx::ub;
				cy += 1;
				title = "Used";
			}
			else if (name == "swap_free")
				title = "Free";

			if (title.empty()) title = capitalize(name);
			const string humanized = floating_humanizer(safeVal(mem.stats, name));
			const int offset = max(0, divider.empty() ? 9 - (int)humanized.size() : 0);
			const string graphics = (
				use_graphs and mem_graphs.contains(name) ? mem_graphs.at(name)(safeVal(mem.percent, name), redraw or data_same)
				: mem_meters.contains(name) ? mem_meters.at(name)(safeVal(mem.percent, name).back())
				: "");
			if (mem_size > 2) {
				out += Mv::to(y+1+cy, x+1+cx) + divider + title.substr(0, big_mem ? 10 : 5) + ":"
					+ Mv::to(y+1+cy, x+cx + mem_width - 2 - humanized.size()) + (divider.empty() ? Mv::l(offset) + string(" ") * offset + humanized : trans(humanized))
					+ Mv::to(y+2+cy, x+cx + (graph_height >= 2 ? 0 : 1)) + graphics + up + rjust(to_string(safeVal(mem.percent, name).back()) + "%", 4);
				cy += (graph_height == 0 ? 2 : graph_height + 1);
			}
			else {
				out += Mv::to(y+1+cy, x+1+cx) + ljust(title, (mem_size > 1 ? 5 : 1)) + (graph_height >= 2 ? "" : " ")
					+ graphics + Theme::c("title") + rjust(humanized, (mem_size > 1 ? 9 : 7));
				cy += (graph_height == 0 ? 1 : graph_height);
			}
		}
		if (graph_height > 0 and cy < height - 2)
			out += Mv::to(y+1+cy, x+1+cx) + divider;

		//? Disks
		if (show_disks) {
			const auto& disks = mem.disks;
			cx = mem_width; cy = 0;
			bool big_disk = disks_width >= 25;
			divider = Mv::l(1) + Theme::c("div_line") + Symbols::div_left + Symbols::h_line * disks_width + Theme::c("mem_box") + Fx::ub + Symbols::div_right + Mv::l(disks_width);
			const string hu_div = Theme::c("div_line") + Symbols::h_line + Theme::c("main_fg");
			if (io_mode) {
				for (const auto& mount : mem.disks_order) {
					if (not disks.contains(mount)) continue;
					if (cy > height - 3) break;
					const auto disk = safeVal(disks, mount);
					if (disk.io_read.empty()) continue;
					const string total = floating_humanizer(disk.total, not big_disk);
					out += Mv::to(y+1+cy, x+1+cx) + divider + Theme::c("title") + Fx::b + uresize(disk.name, disks_width - 8) + Mv::to(y+1+cy, x+cx + disks_width - total.size())
						+ trans(total) + Fx::ub;
					if (big_disk) {
						const string used_percent = to_string(disk.used_percent);
						out += Mv::to(y+1+cy, x+1+cx + round((double)disks_width / 2) - round((double)used_percent.size() / 2) - 1) + hu_div + used_percent + '%' + hu_div;
					}
					if (io_graphs.contains(mount + "_activity")) {
					out += Mv::to(y+2+cy++, x+1+cx) + (big_disk ? " IO% " : " IO   " + Mv::l(2)) + Theme::c("inactive_fg") + graph_bg * (disks_width - 6)
						+ Mv::l(disks_width - 6) + io_graphs.at(mount + "_activity")(disk.io_activity, redraw or data_same) + Theme::c("main_fg");
					}
					if (++cy > height - 3) break;
					if (io_graph_combined) {
						if (not io_graphs.contains(mount)) continue;
						auto comb_val = disk.io_read.back() + disk.io_write.back();
						const string humanized = (disk.io_write.back() > 0 ? "▼"s : ""s) + (disk.io_read.back() > 0 ? "▲"s : ""s)
												+ (comb_val > 0 ? Mv::r(1) + floating_humanizer(comb_val, true) : "RW");
						if (disks_io_h == 1) out += Mv::to(y+1+cy, x+1+cx) + string(5, ' ');
						out += Mv::to(y+1+cy, x+1+cx) + io_graphs.at(mount)({comb_val}, redraw or data_same)
							+ Mv::to(y+1+cy, x+1+cx) + Theme::c("main_fg") + humanized;
						cy += disks_io_h;
					}
					else {
						if (not io_graphs.contains(mount + "_read") or not io_graphs.contains(mount + "_write")) continue;
						const string human_read = (disk.io_read.back() > 0 ? "▲" + floating_humanizer(disk.io_read.back(), true) : "R");
						const string human_write = (disk.io_write.back() > 0 ? "▼" + floating_humanizer(disk.io_write.back(), true) : "W");
						if (disks_io_h <= 3) out += Mv::to(y+1+cy, x+1+cx) + string(5, ' ') + Mv::to(y+cy + disks_io_h, x+1+cx) + string(5, ' ');
						out += Mv::to(y+1+cy, x+1+cx) + io_graphs.at(mount + "_read")(disk.io_read, redraw or data_same) + Mv::l(disks_width)
							+ Mv::d(1) + io_graphs.at(mount + "_write")(disk.io_write, redraw or data_same)
							+ Mv::to(y+1+cy, x+1+cx) + human_read + Mv::to(y+cy + disks_io_h, x+1+cx) + human_write;
						cy += disks_io_h;
					}
				}
			}
			else {
				for (const auto& mount : mem.disks_order) {
					if (not disks.contains(mount)) continue;
					if (cy > height - 3) break;
					const auto disk = safeVal(disks, mount);
					if (disk.name.empty() or not disk_meters_used.contains(mount)) continue;
					auto comb_val = (not disk.io_read.empty() ? disk.io_read.back() + disk.io_write.back() : 0ll);
					const string human_io = (comb_val > 0 ? (disk.io_write.back() > 0 and big_disk ? "▼"s : ""s) + (disk.io_read.back() > 0 and big_disk ? "▲"s : ""s)
											+ floating_humanizer(comb_val, true) : "");
					const string human_total = floating_humanizer(disk.total, not big_disk);
					const string human_used = floating_humanizer(disk.used, not big_disk);
					const string human_free = floating_humanizer(disk.free, not big_disk);

					out += Mv::to(y+1+cy, x+1+cx) + divider + Theme::c("title") + Fx::b + uresize(disk.name, disks_width - 8) + Mv::to(y+1+cy, x+cx + disks_width - human_total.size())
						+ trans(human_total) + Fx::ub + Theme::c("main_fg");
					if (big_disk and not human_io.empty())
						out += Mv::to(y+1+cy, x+1+cx + round((double)disks_width / 2) - round((double)human_io.size() / 2) - 1) + hu_div + human_io + hu_div;
					if (++cy > height - 3) break;
					if (show_io_stat and io_graphs.contains(mount + "_activity")) {
						out += Mv::to(y+1+cy, x+1+cx) + (big_disk ? " IO% " : " IO   " + Mv::l(2)) + Theme::c("inactive_fg") + graph_bg * (disks_width - 6) + Theme::g("available").at(clamp(disk.io_activity.back(), 50ll, 100ll))
							+ Mv::l(disks_width - 6) + io_graphs.at(mount + "_activity")(disk.io_activity, redraw or data_same) + Theme::c("main_fg");
						if (not big_disk) out += Mv::to(y+1+cy, x+cx+1) + Theme::c("main_fg") + human_io;
						if (++cy > height - 3) break;
					}

					out += Mv::to(y+1+cy, x+1+cx) + (big_disk ? " Used:" + rjust(to_string(disk.used_percent) + '%', 4) : "U") + ' '
						+ disk_meters_used.at(mount)(disk.used_percent) + rjust(human_used, (big_disk ? 9 : 5));
					if (++cy > height - 3) break;

					if (disk_meters_free.contains(mount) and cmp_less_equal(disks.size() * 3 + (show_io_stat ? disk_ios : 0), height - 1)) {
						out += Mv::to(y+1+cy, x+1+cx) + (big_disk ? " Free:" + rjust(to_string(disk.free_percent) + '%', 4) : "F") + ' '
						+ disk_meters_free.at(mount)(disk.free_percent) + rjust(human_free, (big_disk ? 9 : 5));
						cy++;
						if (cmp_less_equal(disks.size() * 4 + (show_io_stat ? disk_ios : 0), height - 1)) cy++;
					}

				}
			}
			if (cy < height - 2) out += Mv::to(y+1+cy, x+1+cx) + divider;
		}

		redraw = false;
		return out + Fx::reset;
	}

}

namespace Net {
	int width_p = 45, height_p = 28;
	int min_width = 36, min_height = 6;
	int x = 1, y, width = 20, height;
	int b_x, b_y, b_width, b_height, d_graph_height, u_graph_height;
	bool shown = true, redraw = true;
	const int MAX_IFNAMSIZ = 15;
	string old_ip;
	std::unordered_map<string, Draw::Graph> graphs;
	string box;

	string draw(const net_info& net, bool force_redraw, bool data_same) {
		if (Runner::stopping) return "";
		if (force_redraw) redraw = true;
		auto net_sync = Config::getB("net_sync");
		auto net_auto = Config::getB("net_auto");
		auto tty_mode = Config::getB("tty_mode");
		auto swap_upload_download = Config::getB("swap_upload_download");
		auto& graph_symbol = (tty_mode ? "tty" : Config::getS("graph_symbol_net"));
		string ip_addr = (net.ipv4.empty() ? net.ipv6 : net.ipv4);
		if (old_ip != ip_addr) {
			old_ip = ip_addr;
			redraw = true;
		}
		string out;
		out.reserve(width * height);
		const string title_left = Theme::c("net_box") + Fx::ub + Symbols::title_left;
		const string title_right = Theme::c("net_box") + Fx::ub + Symbols::title_right;
		const int i_size = min((int)selected_iface.size(), MAX_IFNAMSIZ);
		const long long down_max = (net_auto ? safeVal(graph_max, "download"s) : ((long long)(Config::getI("net_download")) << 20) / 8);
		const long long up_max = (net_auto ? safeVal(graph_max, "upload"s) : ((long long)(Config::getI("net_upload")) << 20) / 8);

		//* Redraw elements not needed to be updated every cycle
		if (redraw) {
			out = box;
			//? Graphs
			graphs.clear();
			if (safeVal(net.bandwidth, "download"s).empty() or safeVal(net.bandwidth, "upload"s).empty())
				return out + Fx::reset;

			graphs["download"] = Draw::Graph{
				width - b_width - 2, u_graph_height, "download",
				net.bandwidth.at("download"), graph_symbol,
				swap_upload_download, true, down_max};
			graphs["upload"] = Draw::Graph{
				width - b_width - 2, d_graph_height, "upload",
				net.bandwidth.at("upload"), graph_symbol, !swap_upload_download, true, up_max};

			//? Interface selector and buttons

			out += Mv::to(y, x+width - i_size - 9) + title_left + Fx::b + Theme::c("hi_fg") + Symbols::left + "b " + Theme::c("title")
				+ uresize(selected_iface, MAX_IFNAMSIZ) + Theme::c("hi_fg") + " n" + Symbols::right + title_right
				+ Mv::to(y, x+width - i_size - 15) + title_left + Theme::c("hi_fg") + (safeVal(net.stat, "download"s).offset + safeVal(net.stat, "upload"s).offset > 0 ? Fx::b : "") + 'z'
				+ Theme::c("title") + "ero" + title_right;
			Input::mouse_mappings["b"] = {y, x+width - i_size - 8, 1, 3};
			Input::mouse_mappings["n"] = {y, x+width - 6, 1, 3};
			Input::mouse_mappings["z"] = {y, x+width - i_size - 14, 1, 4};
			if (width - i_size - 20 > 6) {
				out += Mv::to(y, x+width - i_size - 21) + title_left + Theme::c("hi_fg") + (net_auto ? Fx::b : "") + 'a' + Theme::c("title") + "uto" + title_right;
				Input::mouse_mappings["a"] = {y, x+width - i_size - 20, 1, 4};
			}
			if (width - i_size - 20 > 13) {
				out += Mv::to(y, x+width - i_size - 27) + title_left + Theme::c("title") + (net_sync ? Fx::b : "") + 's' + Theme::c("hi_fg")
					+ 'y' + Theme::c("title") + "nc" + title_right;
				Input::mouse_mappings["y"] = {y, x+width - i_size - 26, 1, 4};
			}
		}

		//? IP or device address
		if (not ip_addr.empty() and cmp_greater(width - i_size - 36, ip_addr.size())) {
			out += Mv::to(y, x + 8) + title_left + Theme::c("title") + Fx::b + ip_addr + title_right;
		}

		//? Graphs and stats
		for (const string dir : {"download", "upload"}) {
			//         |  upload  |  download  |
			// no swap |  bottom  |     top    |
			//  swap   |    top   |   bottom   |
			// XNOR operation (==)
			if ((not swap_upload_download and dir == "download") or (swap_upload_download and dir == "upload")) {
				out += Mv::to(y+1, x + 1);
			} else {
				out += Mv::to(y + u_graph_height + 1 + ((height * swap_upload_download) % 2), x + 1);
			}
			out += graphs.at(dir)(safeVal(net.bandwidth, dir), redraw or data_same or not net.connected)
				+ Mv::to(y+1 + (((dir == "upload") == (!swap_upload_download)) * (height - 3)), x + 1) + Fx::ub + Theme::c("graph_text")
				+ floating_humanizer((dir == "upload" ? up_max : down_max), true);
			const string speed = floating_humanizer(safeVal(net.stat, dir).speed, false, 0, false, true);
			const string speed_bits = (b_width >= 20 ? floating_humanizer(safeVal(net.stat, dir).speed, false, 0, true, true) : "");
			const string top = floating_humanizer(safeVal(net.stat, dir).top, false, 0, true, true);
			const string total = floating_humanizer(safeVal(net.stat, dir).total);
			const string symbol = (dir == "upload" ? "▲" : "▼");
			if ((swap_upload_download and dir == "upload") or (not swap_upload_download and dir == "download")) {
				// Top graph
				out += Mv::to(b_y+1, b_x+1) + Fx::ub + Theme::c("main_fg") + symbol + ' ' + ljust(speed, 10) + (b_width >= 20 ? rjust('(' + speed_bits + ')', 13) : "");
				if (b_height >= 8)
					out += Mv::to(b_y+2, b_x+1) + symbol + ' ' + "Top: " + rjust('(' + top, (b_width >= 20 ? 17 : 9)) + ')';
				if (b_height >= 6)
					out += Mv::to(b_y+2 + (b_height >= 8), b_x+1) + symbol + ' ' + "Total: " + rjust(total, (b_width >= 20 ? 16 : 8));
			} else {
				// Bottom graph
				out += Mv::to(b_y + b_height - (b_height / 2), b_x + 1) + Fx::ub + Theme::c("main_fg") + symbol + ' ' + ljust(speed, 10) + (b_width >= 20 ? rjust('(' + speed_bits + ')', 13) : "");
				if (b_height >= 8)
					out += Mv::to(b_y + b_height - (b_height / 2) + 1, b_x + 1) + symbol + ' ' + "Top: " + rjust('(' + top, (b_width >= 20 ? 17 : 9)) + ')';
				if (b_height >= 6)
					out += Mv::to(b_y + b_height - (b_height / 2) + 1 + (b_height >= 8), b_x + 1) + symbol + ' ' + "Total: " + rjust(total, (b_width >= 20 ? 16 : 8));
			}
		}

		redraw = false;
		return out + Fx::reset;
	}

}

namespace Proc {
	int width_p = 55, height_p = 68;
	int min_width = 44, min_height = 8;
	int x, y, width = 20, height;
	int start, selected, select_max;
	bool shown = true, redraw = true;
	bool is_last_process_in_list = false;
	int selected_pid = 0, selected_depth = 0;
	int scroll_pos;
	string selected_name;
	std::unordered_map<size_t, Draw::Graph> p_graphs;
	std::unordered_map<size_t, bool> p_wide_cmd;
	std::unordered_map<size_t, int> p_counters;
	int counter = 0;
	Draw::TextEdit filter;
	Draw::Graph detailed_cpu_graph;
	Draw::Graph detailed_mem_graph;
	int user_size, thread_size, prog_size, cmd_size, tree_size, field_gap;
	int dgraph_x, dgraph_width, d_width, d_x, d_y;
	bool previous_proc_banner_state = false;
	atomic<bool> resized (false);

	string box;

	int selection(const std::string_view cmd_key) {
		auto start = Config::getI("proc_start");
		auto selected = Config::getI("proc_selected");
		auto last_selected = Config::getI("proc_last_selected");
		bool changed = false;
		int select_max = (Config::getB("show_detailed") ? (Config::getB("proc_banner_shown") ? Proc::select_max - 9 : Proc::select_max - 8) :
																(Config::getB("proc_banner_shown") ? Proc::select_max - 1 : Proc::select_max));

		// Return the selection from the detailed view to the followed process before moving the selection
		// Disengage following mode when moving the selection unless paused
		if (Config::getB("follow_process")) {
			if (Config::getB("show_detailed") and selected == 0 and Config::getB("should_selection_return_to_followed")
			and Config::getI("detailed_pid") == Config::getI("followed_pid")) {
				selected = Config::getI("proc_followed");
				Config::set("should_selection_return_to_followed", false);
				changed = true;
			}
			if (not Config::getB("pause_proc_list")) {
				Config::flip("follow_process");
				Config::set("followed_pid", 0);
				Config::set("proc_followed", 0);
				select_max++;
			}
			redraw = true;
		}

		auto vim_keys = Config::getB("vim_keys");

		int numpids = Proc::numpids;
		if ((cmd_key == "up" or (vim_keys and cmd_key == "k")) and selected > 0) {
			if (start > 0 and selected == 1) start--;
			else selected--;
			if (Config::getI("proc_last_selected") > 0) Config::set("proc_last_selected", 0);
		}
		else if (cmd_key == "mouse_scroll_up" and start > 0) {
			start = max(0, start - 3);
		}
		else if (cmd_key == "mouse_scroll_down" and start < numpids - select_max) {
			start = min(numpids - select_max, start + 3);
		}
		else if (cmd_key == "down" or (vim_keys and cmd_key == "j")) {
			if (start < numpids - select_max and selected == select_max) start++;
			else if (selected == 0 and last_selected > 0) {
				selected = last_selected;
				Config::set("proc_last_selected", 0);
			}
			else selected++;
		}
		else if (cmd_key == "page_up") {
			if (selected > 0 and start == 0) selected = 0;
			else start = max(0, start - select_max);
		}
		else if (cmd_key == "page_down") {
			if (selected > 0 and start >= numpids - select_max) selected = select_max;
			else start = clamp(start + select_max, 0, max(0, numpids - select_max));
		}
		else if (cmd_key == "home" or (vim_keys and cmd_key == "g")) {
			start = 0;
			if (selected > 0) selected = 1;
		}
		else if (cmd_key == "end" or (vim_keys and cmd_key == "G")) {
			start = max(0, numpids - select_max);
			if (selected > 0) selected = select_max;
		}
		else if (cmd_key.starts_with("mousey")) {
			int mouse_y = std::atoi(cmd_key.substr(6).data());
			start = clamp((int)round((double)mouse_y * (numpids - select_max - 2) / (select_max - 2)), 0, max(0, numpids - select_max));
		}

		if (start != Config::getI("proc_start")) {
			Config::set("proc_start", start);
			changed = true;
		}
		if (selected != Config::getI("proc_selected")) {
			Config::set("proc_selected", selected);
			changed = true;
		}
		return (not changed ? -1 : selected);
	}

	string draw(const vector<proc_info>& plist, bool force_redraw, bool data_same) {
		if (Runner::stopping) return "";
		auto proc_tree = Config::getB("proc_tree");
		bool show_detailed = (Config::getB("show_detailed") and cmp_equal(Proc::detailed.last_pid, Config::getI("detailed_pid")));
		bool proc_gradient = (Config::getB("proc_gradient") and not Config::getB("lowcolor") and Theme::gradients.contains("proc"));
		auto proc_colors = Config::getB("proc_colors");
		auto tty_mode = Config::getB("tty_mode");
		auto& graph_symbol = (tty_mode ? "tty" : Config::getS("graph_symbol_proc"));
		auto& graph_bg = Symbols::graph_symbols.at((graph_symbol == "default" ? Config::getS("graph_symbol") + "_up" : graph_symbol + "_up")).at(6);
		auto mem_bytes = Config::getB("proc_mem_bytes");
		auto vim_keys = Config::getB("vim_keys");
		auto show_graphs = Config::getB("proc_cpu_graphs");
		const auto pause_proc_list = Config::getB("pause_proc_list");
		auto follow_process = Config::getB("follow_process");
		int followed_pid = Config::getI("followed_pid");
		int followed = Config::getI("proc_followed");
		bool should_selection_return_to_followed = Config::getB("should_selection_return_to_followed");
		auto proc_banner_shown = pause_proc_list or follow_process;
		Config::set("proc_banner_shown", proc_banner_shown);
		start = Config::getI("proc_start");
		selected = Config::getI("proc_selected");
		const int y = show_detailed ? Proc::y + 8 : Proc::y;
		const int height = show_detailed ? Proc::height - 8 : Proc::height;
		int select_max = show_detailed ? (proc_banner_shown ? Proc::select_max - 9 : Proc::select_max - 8) :
												(proc_banner_shown ? Proc::select_max - 1 : Proc::select_max);
		auto totalMem = Mem::get_totalMem();
		int numpids = Proc::numpids;
		if (force_redraw) redraw = true;
		string out;
		out.reserve(width * height);

		//? Move current selection/view to the selected process when a process should be followed
		//? Restore view and selection to the detailed view process when detailed view is closed
		const int restore_detailed_pid = Config::getI("restore_detailed_pid");
		if ((follow_process and (not pause_proc_list or Config::getB("update_following"))) or restore_detailed_pid > 0) {
			Config::set("update_following", false);
			int loc = 1;
			bool can_follow = false;
			for (auto& p : plist) {
				if (p.filtered or (proc_tree and p.tree_index == plist.size())) continue;
				if (p.pid == (size_t)(restore_detailed_pid > 0 ? restore_detailed_pid : followed_pid)) {
					can_follow = true;
					break;
				}
				loc++;
			}

			if (can_follow) {
				const int list_middle = select_max % 2 == 0 ? select_max / 2 : select_max / 2 + 1;
				start = max(0, loc - list_middle);
				followed = loc < list_middle ? loc : start > numpids - select_max ? select_max - numpids + loc : list_middle;
				if (restore_detailed_pid == 0) {
					Config::set("proc_followed", followed);
					Config::set("should_selection_return_to_followed", should_selection_return_to_followed = true);
				}
				selected = (followed_pid != Config::getI("detailed_pid") or restore_detailed_pid > 0) ? followed : 0;
			}
			else if (restore_detailed_pid == 0) {
				Config::set("followed_pid", followed_pid = 0);
				Config::set("follow_process", follow_process = false);
				Config::set("proc_banner_shown", proc_banner_shown = pause_proc_list);
				Config::set("proc_followed", 0);
				if (not proc_banner_shown) select_max++;
			}
			if (restore_detailed_pid > 0) Config::set("restore_detailed_pid", 0);
		}

		//? Handle selection edge cases when list view is showing bottom of list
		//? for Pause and Following modes
		const bool proc_banner_changed = proc_banner_shown != previous_proc_banner_state;
		previous_proc_banner_state = proc_banner_shown;
		if (proc_banner_changed and not proc_banner_shown
		and start + select_max - 1 == numpids)
			selected++;
		else if (pause_proc_list and selected > select_max)
			start++;

		//? redraw if selection reaches or leaves the end of the list
		if (selected != Config::getI("proc_last_selected")) {
			if (selected >= select_max and start >= numpids - select_max) {
				redraw = true;
				is_last_process_in_list = true;
			}
			else if (is_last_process_in_list) {
				redraw = true;
				is_last_process_in_list = false;
			}
		}

		//* Redraw elements not needed to be updated every cycle
		if (redraw) {
			out = box;
			const string title_left = Theme::c("proc_box") + Symbols::title_left;
			const string title_right = Theme::c("proc_box") + Symbols::title_right;
			const string title_left_down = Theme::c("proc_box") + Symbols::title_left_down;
			const string title_right_down = Theme::c("proc_box") + Symbols::title_right_down;
			for (const auto& key : {"t", "K", "k", "s", "N", "F", "enter", "info_enter"})
				if (Input::mouse_mappings.contains(key)) Input::mouse_mappings.erase(key);

			//? Adapt sizes of text fields. The command column is deliberately capped
			//? so the processes panel stays readable when it shares the lower row.
			const int graph_extra = show_graphs ? 0 : 5;
			user_size = (width < 75 ? 5 : 10);
			thread_size = (width < 75 ? - 1 : 4);
			const int field_budget = width - user_size - thread_size - 33 + graph_extra;
			field_gap = 0;
			if (field_budget >= 6) {
				constexpr int max_command_width = 14;
				constexpr int max_program_width = 18;
				int command_width = clamp(field_budget / 2, 2, max_command_width);
				if (field_budget - command_width < 4)
					command_width = max(2, field_budget - 4);
				cmd_size = command_width;
				prog_size = clamp(field_budget - command_width, 2, max_program_width);
				//? Any leftover width becomes a gap between command and the right-hand columns.
				field_gap = max(0, field_budget - cmd_size - prog_size);
			}
			else {
				cmd_size = -1;
				prog_size = max(3, field_budget);
			}
			tree_size = width - user_size - thread_size - 23 + graph_extra;

			//? Detailed box
			if (show_detailed) {
				bool alive = detailed.status != "Dead";
				dgraph_x = x;
				dgraph_width = max(width / 3, width - 121);
				d_width = width - dgraph_width - 1;
				d_x = x + dgraph_width + 1;
				d_y = Proc::y;

				//? Create cpu and mem graphs if process is alive
				if (alive or pause_proc_list) {
					detailed_cpu_graph = Draw::Graph{dgraph_width - 1, 7, "cpu", detailed.cpu_percent, graph_symbol, false, true};
					detailed_mem_graph = Draw::Graph{d_width / 3, 1, "", detailed.mem_bytes, graph_symbol, false, false, detailed.first_mem};
				}

				//? Draw structure of details box
				const string pid_str = to_string(detailed.entry.pid);
				out += Mv::to(y, x) + Theme::c("proc_box") + Symbols::div_left + Symbols::h_line + title_left + Theme::c("hi_fg") + Fx::b
				+ (tty_mode ? "4" : Symbols::superscript.at(4)) + Theme::c("title") + "proc"
					+ Fx::ub + title_right + Symbols::h_line * (width - 10) + Symbols::div_right
					+ Mv::to(d_y, dgraph_x + 2) + title_left + Fx::b + Theme::c("title") + pid_str + Fx::ub + title_right
					+ title_left + Fx::b + Theme::c("title") + uresize(detailed.entry.name, dgraph_width - pid_str.size() - 7, true) + Fx::ub + title_right;

				out += Mv::to(d_y, d_x - 1) + Theme::c("proc_box") + Symbols::div_up + Mv::to(y, d_x - 1) + Symbols::div_down + Theme::c("div_line");
				for (const int& i : iota(1, 8)) out += Mv::to(d_y + i, d_x - 1) + Symbols::v_line;

				const string t_color = (not alive or selected > 0 ? Theme::c("inactive_fg") : Theme::c("title"));
				const string hi_color = (not alive or selected > 0 ? t_color : Theme::c("hi_fg"));
				int mouse_x = d_x + 2;
				out += Mv::to(d_y, d_x + 1);
				if (width > 55) {
					out += Fx::ub + title_left + hi_color + Fx::b + 't' + t_color + "erminate" + Fx::ub + title_right;
					if (alive and selected == 0) Input::mouse_mappings["t"] = {d_y, mouse_x, 1, 9};
					mouse_x += 11;
				}
				out += title_left + hi_color + Fx::b + (vim_keys ? 'K' : 'k') + t_color + "ill" + Fx::ub + title_right
					+ title_left + hi_color + Fx::b + 's' + t_color + "ignals" + Fx::ub + title_right
					+ title_left + hi_color + Fx::b + 'N' + t_color + "ice" + Fx::ub + title_right;
				if (alive and selected == 0) {
					Input::mouse_mappings[vim_keys ? "K" : "k"] = {d_y, mouse_x, 1, 4};
					mouse_x += 6;
					Input::mouse_mappings["s"] = {d_y, mouse_x, 1, 7};
				    mouse_x += 9;
					Input::mouse_mappings["N"] = {d_y, mouse_x, 1, 5};
				    mouse_x += 7;
				}
				if (width > 77) {
				    fmt::format_to(std::back_inserter(out), "{}{}{}{}{}{}{}{}",
				    	title_left, follow_process ? Fx::b : "",
				    	hi_color, 'F', t_color, "ollow",
				    	Fx::ub, title_right);
				    if (selected == 0) Input::mouse_mappings["F"] = {d_y, mouse_x, 1, 6};
				}

				//? Labels
				const int item_fit = floor((double)(d_width - 2) / 10);
				const int item_width = floor((double)(d_width - 2) / min(item_fit, 8));
				out += Mv::to(d_y + 1, d_x + 1) + Fx::b + Theme::c("title")
										+ cjust("Status:", item_width)
										+ cjust("Elapsed:", item_width);
				if (item_fit >= 3) out += cjust("IO/R:", item_width);
				if (item_fit >= 4) out += cjust("IO/W:", item_width);
				if (item_fit >= 5) out += cjust("Parent:", item_width);
				if (item_fit >= 6) out += cjust("User:", item_width);
				if (item_fit >= 7) out += cjust("Threads:", item_width);
				if (item_fit >= 8) out += cjust("Nice:", item_width);


				//? Command line
				for (int i = 0; const auto& l : {'C', 'M', 'D'})
				out += Mv::to(d_y + 5 + i++, d_x + 1) + l;

				out += Theme::c("main_fg") + Fx::ub;
				const auto san_cmd = replace_ascii_control(detailed.entry.cmd);
				const int cmd_size = ulen(san_cmd, true);
				for (int num_lines = min(3, (int)ceil((double)cmd_size / (d_width - 5))), i = 0; i < num_lines; i++) {
					out += Mv::to(d_y + 5 + (num_lines == 1 ? 1 : i), d_x + 3)
						+ cjust(luresize(san_cmd, cmd_size - (d_width - 5) * i, true), d_width - 5, true, true);
				}

			}

			//? Filter
			auto filtering = Config::getB("proc_filtering"); // ? filter(20) : Config::getS("proc_filter"))
			const auto filter_text = (filtering) ? filter(max(6, width - 66)) : uresize(Config::getS("proc_filter"), max(6, width - 66));
			out += Mv::to(y, x+9) + title_left + (not filter_text.empty() ? Fx::b : "") + Theme::c("hi_fg") + 'f'
				+ Theme::c("title") + (not filter_text.empty() ? ' ' + filter_text : "ilter")
				+ (not filtering and not filter_text.empty() ? Theme::c("hi_fg") + " del" : "")
				+ (filtering ? Theme::c("hi_fg") + ' ' + Symbols::enter : "") + Fx::ub + title_right;
			if (not filtering) {
				int f_len = (filter_text.empty() ? 6 : ulen(filter_text) + 2);
				Input::mouse_mappings["f"] = {y, x + 10, 1, f_len};
				if (filter_text.empty() and Input::mouse_mappings.contains("delete"))
					Input::mouse_mappings.erase("delete");
				else if (not filter_text.empty())
					Input::mouse_mappings["delete"] = {y, x + 11 + f_len, 1, 3};
			}

			//? pause, per-core, reverse, tree and sorting
			const auto& sorting = Config::getS("proc_sorting");
			const int sort_len = sorting.size();
			const int sort_pos = x + width - sort_len - 8;

			if (width > 60 + sort_len) {
			    fmt::format_to(std::back_inserter(out), "{}{}{}{}{}{}{}{}{}{}{}",
					Mv::to(y, sort_pos - 32), title_left, pause_proc_list ? Fx::b : "",
					Theme::c("title"), "pa", Theme::c("hi_fg"), 'u', Theme::c("title"), "se",
			    	Fx::ub, title_right);
			    Input::mouse_mappings["u"] = {y, sort_pos - 31, 1, 5};
			}
			if (width > 55 + sort_len) {
				out += Mv::to(y, sort_pos - 25) + title_left + (Config::getB("proc_per_core") ? Fx::b : "") + Theme::c("title")
					+ "per-" + Theme::c("hi_fg") + 'c' + Theme::c("title") + "ore" + Fx::ub + title_right;
				Input::mouse_mappings["c"] = {y, sort_pos - 24, 1, 8};
			}
			if (width > 45 + sort_len) {
				out += Mv::to(y, sort_pos - 15) + title_left + (Config::getB("proc_reversed") ? Fx::b : "") + Theme::c("hi_fg")
					+ 'r' + Theme::c("title") + "everse" + Fx::ub + title_right;
				Input::mouse_mappings["r"] = {y, sort_pos - 14, 1, 7};
			}
			if (width > 35 + sort_len) {
				out += Mv::to(y, sort_pos - 6) + title_left + (Config::getB("proc_tree") ? Fx::b : "") + Theme::c("title") + "tre"
					+ Theme::c("hi_fg") + 'e' + Fx::ub + title_right;
				Input::mouse_mappings["e"] = {y, sort_pos - 5, 1, 4};
			}
			out += Mv::to(y, sort_pos) + title_left + Fx::b + Theme::c("hi_fg") + Symbols::left + " " + Theme::c("title") + sorting + " " + Theme::c("hi_fg")
				+ Symbols::right + Fx::ub + title_right;
				Input::mouse_mappings["left"] = {y, sort_pos + 1, 1, 2};
				Input::mouse_mappings["right"] = {y, sort_pos + sort_len + 3, 1, 2};

			//? select, info, signal, and follow buttons
			const string down_button = (is_last_process_in_list ? Theme::c("inactive_fg") : Theme::c("hi_fg")) + Symbols::down;
			const bool is_up_button_highlighted = selected != 0 or (follow_process and followed_pid == Config::getI("detailed_pid") and should_selection_return_to_followed);
			const string up_button = (is_up_button_highlighted ? Theme::c("hi_fg") : Theme::c("inactive_fg")) + Symbols::up;
			const string t_color = (selected == 0 ? Theme::c("inactive_fg") : Theme::c("title"));
			const string hi_color = (selected == 0 ? Theme::c("inactive_fg") : Theme::c("hi_fg"));
			int mouse_x = x + 14;
			out += Mv::to(y + height - 1, x + 1) + title_left_down + Fx::b + hi_color + up_button + Theme::c("title") + " select " + down_button + Fx::ub + title_right_down
				+ title_left_down + Fx::b + t_color + "info " + hi_color + Symbols::enter + Fx::ub + title_right_down;
				if (selected > 0) Input::mouse_mappings["info_enter"] = {y + height - 1, mouse_x, 1, 6};
				mouse_x += 8;
			if (width > 60) {
				out += title_left_down + Fx::b + hi_color + 't' + t_color + "erminate" + Fx::ub + title_right_down;
				if (selected > 0) Input::mouse_mappings["t"] = {y + height - 1, mouse_x, 1, 9};
				mouse_x += 11;
			}
			if (width > 55) {
				out += title_left_down + Fx::b + hi_color + (vim_keys ? 'K' : 'k') + t_color + "ill" + Fx::ub + title_right_down;
				if (selected > 0) Input::mouse_mappings[vim_keys ? "K" : "k"] = {y + height - 1, mouse_x, 1, 4};
				mouse_x += 6;
			}
			out += title_left_down + Fx::b + hi_color + 's' + t_color + "ignals" + Fx::ub + title_right_down;
			if (selected > 0) Input::mouse_mappings["s"] = {y + height - 1, mouse_x, 1, 7};
		    mouse_x += 9;
		    out += title_left_down + Fx::b + hi_color + 'N' + t_color + "ice" + Fx::ub + title_right_down;
		    if (selected > 0) Input::mouse_mappings["N"] = {y + height -1, mouse_x, 1, 5};
			mouse_x += 6;
			if (width > 72) {
			    fmt::format_to(std::back_inserter(out), "{}{}{}{}{}{}{}{}",
			    	title_left_down, follow_process ? Fx::b : "",
			    	hi_color, 'F', t_color, "ollow",
			    	Fx::ub, title_right_down);
			    if (selected > 0) Input::mouse_mappings["F"] = {y + height - 1, mouse_x, 1, 6};
			}

			//? Labels for fields in list
			if (not proc_tree)
				out += Mv::to(y+1, x+1) + Theme::c("title") + Fx::b
					+ rjust("Pid:", 8) + ' '
					+ ljust("Program:", prog_size) + ' '
					+ (cmd_size > 0 ? ljust("Command:", cmd_size) + ' ' + string(field_gap, ' ') : string(1, ' '));
			else
				out += Mv::to(y+1, x+1) + Theme::c("title") + Fx::b
					+ ljust("Tree:", tree_size) + ' ';

			out += (thread_size > 0 ? Mv::l(4) + "Threads: " : "")
					+ ljust("User:", user_size) + ' '
					+ rjust((mem_bytes ? "MemB" : "Mem%"), 5) + ' '
					+ rjust("Cpu%", (show_graphs ? 10 : 5)) + Fx::ub;
		}
		//* End of redraw block

		//? Draw details box if shown
		if (show_detailed) {
			bool alive = detailed.status != "Dead";
			const int item_fit = floor((double)(d_width - 2) / 10);
			const int item_width = floor((double)(d_width - 2) / min(item_fit, 8));

			//? Graph part of box
			fmt::format_to(std::back_inserter(out), "{move}{unbold}{graph}{move}{fg_color}{bold}{cpu_str}%",
				"move"_a = Mv::to(d_y + 1, dgraph_x + 1), "bold"_a = Fx::b, "unbold"_a = Fx::ub, "fg_color"_a = Theme::c("title"),
				"graph"_a = detailed_cpu_graph(detailed.cpu_percent, (redraw or data_same or not alive)),
				"cpu_str"_a = (alive or pause_proc_list) ? fmt::format("{:>4.{}f}", detailed.entry.cpu_p, detailed.entry.cpu_p < 9.995f ? 2 : detailed.entry.cpu_p < 99.95f ? 1 : 0) : "");
			for (int i = 0; const auto& l : {'C', 'P', 'U'})
				fmt::format_to(std::back_inserter(out), "{}{}", Mv::to(d_y + 3 + i++, dgraph_x + 1), l);

			//? Info part of box
			const string stat_color = (not alive ? Theme::c("inactive_fg") : (detailed.status == "Running" ? Theme::c("proc_misc") : Theme::c("main_fg")));
			out += Mv::to(d_y + 2, d_x + 1) + stat_color + Fx::ub
									+ cjust(detailed.status, item_width) + Theme::c("main_fg")
									+ cjust(detailed.elapsed, item_width);
			if (item_fit >= 3) out += cjust(detailed.io_read, item_width);
			if (item_fit >= 4) out += cjust(detailed.io_write, item_width);
			if (item_fit >= 5) out += cjust(detailed.parent, item_width, true);
			if (item_fit >= 6) out += cjust(detailed.entry.user, item_width, true);
			if (item_fit >= 7) out += cjust(to_string(detailed.entry.threads), item_width);
			if (item_fit >= 8) out += cjust(to_string(detailed.entry.p_nice), item_width);


			const double mem_p = detailed.mem_bytes.back() * 100.0 / totalMem;
			string mem_str = fmt::format("{:.2f}", mem_p);
			mem_str.resize(4);
			if (mem_str.ends_with('.')) mem_str.pop_back();
			out += Mv::to(d_y + 4, d_x + 1) + Theme::c("title") + Fx::b + rjust((item_fit > 4 ? "Memory: " : "M:") + rjust(mem_str, 4) + "% ", (d_width / 3) - 2)
				+ Theme::c("inactive_fg") + Fx::ub + graph_bg * (d_width / 3) + Mv::l(d_width / 3)
				+ Theme::c("proc_misc") + detailed_mem_graph(detailed.mem_bytes, (redraw or data_same or not alive)) + ' '
				+ Theme::c("title") + Fx::b + detailed.memory;
		}

		//? Check bounds of current selection and view
		if (start > 0 and numpids <= select_max)
			start = 0;
		if (start > numpids - select_max)
			start = max(0, numpids - select_max);
		if (selected > select_max)
			selected = select_max;
		if (selected > numpids)
			selected = numpids;

		//* Iteration over processes
		int lc = 0;
		for (int n=0; auto& p : plist) {
			if (p.filtered or (proc_tree and p.tree_index == plist.size()) or n++ < start) continue;
			bool is_selected = (lc + 1 == selected);
			bool is_followed = followed_pid == (int)p.pid;
			if (is_selected) {
				selected_pid = (int)p.pid;
				selected_name = p.name;
				selected_depth = p.depth;
			}

			//? Update graphs for processes with above 0.0% cpu usage, delete if below 0.1% 10x times
			bool has_graph = show_graphs ? p_counters.contains(p.pid) : false;
			if (show_graphs and ((p.cpu_p > 0 and not has_graph) or (not data_same and has_graph))) {
				if (not has_graph) {
					p_graphs[p.pid] = Draw::Graph{5, 1, "", {}, graph_symbol};
					p_counters[p.pid] = 0;
				}
				else if (p.cpu_p < 0.1 and ++p_counters[p.pid] >= 10) {
					if (p_graphs.contains(p.pid)) p_graphs.erase(p.pid);
					p_counters.erase(p.pid);
				}
				else
					p_counters[p.pid] = 0;
			}

			out += Fx::reset;

			//? Set correct gradient colors if enabled
			string c_color, m_color, t_color, g_color, end;
			if (is_selected or is_followed) {
				c_color = m_color = t_color = g_color = Fx::b;
				end = Fx::ub;
				const string highlight = is_followed ? Theme::c("followed_bg") + Theme::c("followed_fg") : Theme::c("selected_bg") + Theme::c("selected_fg");
				fmt::format_to(std::back_inserter(out), "{}{}", highlight, Fx::b);
			}
			else {
				int calc = (selected > lc) ? selected - lc : lc - selected;
				if (proc_colors) {
					end = Theme::c("main_fg") + Fx::ub;
					array<string, 3> colors;
					for (int i = 0; int v : {(int)round(p.cpu_p), (int)round(p.mem * 100 / totalMem), (int)p.threads / 3}) {
						if (proc_gradient) {
							int val = (min(v, 100) + 100) - calc * 100 / select_max;
							if (val < 100) colors[i++] = Theme::g("proc_color").at(max(0, val));
							else colors[i++] = Theme::g("process").at(clamp(val - 100, 0, 100));
						}
						else
							colors[i++] = Theme::g("process").at(clamp(v, 0, 100));
					}
					c_color = colors.at(0); m_color = colors.at(1); t_color = colors.at(2);
				}
				else {
					c_color = m_color = t_color = Fx::b;
					end = Fx::ub;
				}
				if (proc_gradient) {
					g_color = Theme::g("proc").at(clamp(calc * 100 / select_max, 0, 100));
				}
			}

			const auto san_cmd = replace_ascii_control(p.cmd);

			if (not p_wide_cmd.contains(p.pid)) p_wide_cmd[p.pid] = ulen(san_cmd) != ulen(san_cmd, true);

			//? Normal view line
			if (not proc_tree) {
				out += Mv::to(y+2+lc, x+1)
					+ g_color + rjust(to_string(p.pid), 8) + ' '
					+ c_color + ljust(p.name, prog_size, true) + ' ' + end
					+ (cmd_size > 0 ? g_color + ljust(san_cmd, cmd_size, true, p_wide_cmd[p.pid]) + Mv::to(y+2+lc, x+11+prog_size+cmd_size+field_gap) + ' ' : "");
			}
			//? Tree view line
			else {
				const string prefix_pid = p.prefix + to_string(p.pid);
				int width_left = tree_size;
				out += Mv::to(y+2+lc, x+1) + g_color + uresize(prefix_pid, width_left) + ' ';
				width_left -= ulen(prefix_pid);
				if (width_left > 0) {
					out += c_color + uresize(p.name, width_left - 1) + end + ' ';
					width_left -= (ulen(p.name) + 1);
				}
				if (width_left > 7) {
					const string_view cmd = width_left > 40 ? rtrim(san_cmd) : p.short_cmd;
					if (not cmd.empty() and cmd != p.name) {
						out += g_color + '(' + uresize(string{cmd}, width_left - 3, p_wide_cmd[p.pid]) + ") ";
						width_left -= (ulen(string{cmd}, true) + 3);
					}
				}
				out += string(max(0, width_left), ' ') + Mv::to(y+2+lc, x+2+tree_size);
			}
			//? Common end of line
			string cpu_str = fmt::format("{:.2f}", p.cpu_p);
			if (p.cpu_p < 10 or (p.cpu_p >= 100 and p.cpu_p < 1000)) cpu_str.resize(3);
			else if (p.cpu_p >= 10'000) {
				cpu_str = fmt::format("{:.2f}", p.cpu_p / 1000);
				cpu_str.resize(3);
				if (cpu_str.ends_with('.')) cpu_str.pop_back();
				cpu_str += "k";
			}
			string mem_str = (mem_bytes ? floating_humanizer(p.mem, true) : "");
			if (not mem_bytes) {
				double mem_p = clamp((double)p.mem * 100 / totalMem, 0.0, 100.0);
				mem_str = mem_p < 0.01 ? "0" : fmt::format("{:.1f}", mem_p);
				if (mem_str.size() > 3) mem_str.resize(3);
				if (mem_str.ends_with('.')) mem_str.pop_back();
				mem_str += '%';
			}

			// Shorten process thread representation when larger than 5 digits: 10000 -> 10K ...
			const std::string proc_threads_string = [&] {
				if (p.threads > 9999) {
					return std::to_string(p.threads / 1000) + 'K';
				} else {
					return std::to_string(p.threads);
				}
			}();

			out += (thread_size > 0 ? t_color + rjust(proc_threads_string, thread_size) + ' ' + end : "" )
				+ g_color + ljust((cmp_greater(p.user.size(), user_size) ? p.user.substr(0, user_size - 1) + '+' : p.user), user_size) + ' '
				+ m_color + rjust(mem_str, 5) + end + ' '
				+ (is_selected or is_followed ? "" : Theme::c("inactive_fg")) + (show_graphs ? graph_bg * 5: "")
				+ (p_graphs.contains(p.pid) ? Mv::l(5) + c_color + p_graphs.at(p.pid)({(p.cpu_p >= 0.1 and p.cpu_p < 5 ? 5ll : (long long)round(p.cpu_p))}, data_same) : "") + end + ' '
				+ c_color + rjust(cpu_str, 4) + "  " + end;
			if (lc++ > height - 5) break;
			else if (lc > height - 5 and proc_banner_shown) break;
		}

		out += Fx::reset;
		while (lc++ < height - 3) out += Mv::to(y+lc+1, x+1) + string(width - 2, ' ');
		if (proc_banner_shown) {
			fmt::format_to(std::back_inserter(out), "{}{}{}{}{:^{}}{}",
				Mv::to(y + height - 2, x + 1),
				(pause_proc_list and follow_process) ? Theme::c("proc_banner_bg")
					: pause_proc_list ? Theme::c("proc_pause_bg")
					: Theme::c("proc_follow_bg"),
				Theme::c("proc_banner_fg"), Fx::b,
				(pause_proc_list and follow_process) ? "Paused list and Following process"
					: pause_proc_list ? "Process list paused"
					: "Following process", width - 2,
				Fx::reset);
		}

		//? Draw scrollbar if needed
		if (numpids > select_max) {
			scroll_pos = clamp((int)round((double)start * select_max / (numpids - select_max)), 0, height - 5);
			out += Mv::to(y + 1, x + width - 2) + Fx::b + Theme::c("main_fg") + Symbols::up
				+ Mv::to(y + height - 2, x + width - 2) + Symbols::down;

			for (int i = y + 2; i < y + height - 2; i++) {
				out += Mv::to(i, x + width - 2) + ((i == y + 2 + scroll_pos) ? "█" : " ");
			}
		}

		//? Current selection and number of processes
		string location = to_string(start + (follow_process ? followed : selected)) + '/' + to_string(numpids);
		string loc_clear = Symbols::h_line * max((size_t)0, 9 - location.size());
		out += Mv::to(y + height - 1, x+width - 3 - max(9, (int)location.size())) + Fx::ub + Theme::c("proc_box") + loc_clear
			+ Symbols::title_left_down + Theme::c("title") + Fx::b + location + Fx::ub + Theme::c("proc_box") + Symbols::title_right_down;

		//? Clear out left over graphs from dead processes at a regular interval
		if (not data_same and ++counter >= 100) {
			counter = 0;

			std::erase_if(p_graphs, [&](const auto& pair) {
				return rng::find(plist, pair.first, &proc_info::pid) == plist.end();
			});

			std::erase_if(p_counters, [&](const auto& pair) {
				return rng::find(plist, pair.first, &proc_info::pid) == plist.end();
			});

			std::erase_if(p_wide_cmd, [&](const auto& pair) {
				return rng::find(plist, pair.first, &proc_info::pid) == plist.end();
			});
		}

		//? Draw hide button if detailed view is shown
		if (show_detailed) {
			const bool greyed_out = selected_pid != Config::getI("detailed_pid") && selected > 0;
			fmt::format_to(std::back_inserter(out), "{}{}{}{}{}{}{}{}{}{}{}",
				Mv::to(d_y, d_x + d_width - 10),
				Theme::c("proc_box"), Symbols::title_left, Fx::b,
				greyed_out ? Theme::c("inactive_fg") : Theme::c("title"), "hide ",
				greyed_out ? "" : Theme::c("hi_fg"), Symbols::enter,
				Fx::ub, Theme::c("proc_box"), Symbols::title_right);
			if (not greyed_out) Input::mouse_mappings["enter"] = {d_y, d_x + d_width - 9, 1, 6};
			else Input::mouse_mappings.erase("enter");
		}

		if (selected == 0 and selected_pid != 0) {
			selected_pid = 0;
			selected_name.clear();
		}
		redraw = false;
		return out + Fx::reset;
	}

}

namespace Draw {
	void calcSizes() {
		atomic_wait(Runner::active);
		Config::unlock();
		auto boxes = Config::getS("shown_boxes");
		auto cpu_bottom = Config::getB("cpu_bottom");
		auto proc_left = Config::getB("proc_left");

		Cpu::box.clear();

		Mem::box.clear();
		Net::box.clear();
		Proc::box.clear();
		Global::clock.clear();
		Global::overlay.clear();
		Runner::pause_output = false;
		Runner::redraw = true;
		if (not (Proc::resized or Global::resized)) {
			Proc::p_counters.clear();
			Proc::p_graphs.clear();
		}
		if (Menu::active) Menu::redraw = true;

		Input::mouse_mappings.clear();

		Cpu::x = Mem::x = Net::x = Proc::x = 1;
		Cpu::y = Mem::y = Net::y = Proc::y = 1;
		Cpu::width = Mem::width = Net::width = Proc::width = 0;
		Cpu::height = Mem::height = Net::height = Proc::height = 0;
		Cpu::redraw = Mem::redraw = Net::redraw = Proc::redraw = true;

		Cpu::shown = boxes.contains("cpu");
		Mem::shown = boxes.contains("mem");
		Net::shown = boxes.contains("net");
		Proc::shown = boxes.contains("proc");
	#ifdef GPU_SUPPORT
		Gpu::x = 1;
		Gpu::y = 1;
		Gpu::width = 0;
		Gpu::height = 0;
		Gpu::total_height = 0;
		Gpu::shown = false;
		Gpu::redraw = true;
		Gpu::box.clear();
		if (Gpu::count > 0) {
			std::istringstream iss(boxes, std::istringstream::in);
			string current;
			while (iss >> current) {
				if (current.starts_with("gpu")) {
					Gpu::shown = true;
					break;
				}
			}
		}
	#endif

	#ifdef GPU_SUPPORT
		const bool bottom_shown = Mem::shown or Net::shown or Proc::shown;
		const bool gpu_band_shown = Gpu::shown;
		// Inline GPU information in the CPU box
		const int gpus_extra_height =
			Config::getS("show_gpu_info") == "On" ? Gpu::count
			: Config::getS("show_gpu_info") == "Auto" ? (Gpu::shown ? 0 : Gpu::count)
			: 0;
	#else
		constexpr int gpus_extra_height = 0;
		constexpr bool gpu_band_shown = false;
	#endif

		//* Size the lower row so the memory panel can show its full disk list, not just the first entries.
		auto mem_preferred_height = [&]() {
			int wanted = LowerLayout::mem_preferred_height;
			if (not Mem::shown or not Config::getB("show_disks")) return wanted;
			const int disks = Mem::disk_count;
			if (disks <= 0) return wanted;
			//? Per disk: title, used, free. Add the IO activity row when it is drawn.
			int rows = disks * 3;
			if (not Config::getB("io_mode") and Config::getB("show_io_stat"))
				rows += min(disks, Mem::disk_ios);
			return max(wanted, rows + 2);
		};
		const int mem_height_wanted = mem_preferred_height();

		//* Lower panels sit side by side when there is room: mem, then net, then proc.
		//* On narrow terminals the three fall back to mem beside a stacked net/proc column.
		const bool lower_stack_fallback = Mem::shown and Net::shown and Proc::shown
			and Term::width < LowerLayout::three_col_min_width;
		[[maybe_unused]] int bottom_min = 0, bottom_pref = 0;
		if (lower_stack_fallback) {
			bottom_min = max(Mem::shown ? Mem::min_height : 0,
				(Net::shown ? Net::min_height : 0) + (Proc::shown ? Proc::min_height : 0));
			bottom_pref = max(Mem::shown ? mem_height_wanted : 0,
				(Net::shown ? LowerLayout::net_preferred_height : 0) + (Proc::shown ? LowerLayout::proc_preferred_height : 0));
		}
		else {
			bottom_min = max({
				Mem::shown ? Mem::min_height : 0,
				Net::shown ? Net::min_height : 0,
				Proc::shown ? Proc::min_height : 0,
			});
			bottom_pref = max({
				Mem::shown ? mem_height_wanted : 0,
				Net::shown ? LowerLayout::net_preferred_height : 0,
				Proc::shown ? LowerLayout::proc_preferred_height : 0,
			});
		}

		//* Calculate and draw cpu box outlines
		if (Cpu::shown) {
			using namespace Cpu;
			const bool show_temp = (Config::getB("check_temp") and got_sensors);
			width = round((double)Term::width * width_p / 100);
			x = 1;

			//? Candidate height gives the dot-grid enough rows to choose a compact, readable layout.
			height = (trim(boxes) == "cpu") ? static_cast<int>(Term::height)
				: max(8, (int)ceil((double)Term::height * height_p / 100));
			if (gpus_extra_height > 0 and height + gpus_extra_height <= Term::height)
				height += gpus_extra_height;
			height = min(height, static_cast<int>(Term::height));
			y = cpu_bottom ? Term::height - height + 1 : 1;

			//? Layout of the per-thread dot grid in the right-hand box
			{
				pkg_threads.clear();
				const auto core_of = [](const int t) {
					return cmp_less(t, (int)thread_to_core.size()) ? thread_to_core.at(t) : t;
				};
				if (thread_to_pkg.empty()) {
					//? No topology information: one grid, every thread is its own "core"
					pkg_threads.resize(1);
					for (const int& t : iota(0, (int)Shared::coreCount))
						pkg_threads[0].push_back(t);
				}
				else {
					int max_idx = 0;
					for (const auto& p : thread_to_pkg) max_idx = max(max_idx, p);
					pkg_threads.resize(max_idx + 1);
					for (const int& t : iota(0, (int)Shared::coreCount))
						pkg_threads[thread_to_pkg.at(t)].push_back(t);
					//? Sort so threads on the same physical core are adjacent, ordered by core number
					for (auto& plist : pkg_threads)
						rng::sort(plist, [&](const int a, const int b) {
							return core_of(a) != core_of(b) ? core_of(a) < core_of(b) : a < b;
						});
				}

				//? Longest run of sibling threads on a single core
				threads_per_core = 1;
				for (const auto& plist : pkg_threads) {
					int run = 1;
					for (size_t i = 1; i < plist.size(); i++) {
						run = core_of(plist[i]) == core_of(plist[i - 1]) ? run + 1 : 1;
						threads_per_core = max(threads_per_core, run);
					}
				}
			}

			const int n_pkg = max(1, (int)pkg_threads.size());
			int max_threads = 1;
			for (const auto& plist : pkg_threads) max_threads = max(max_threads, (int)plist.size());

			//? Max grid rows: box content rows minus borders, meter, per-socket summary rows and the load
			//? average row. The optional divider (and on very short panels the load average too) degrade first.
			const int grid_budget = max(1, height - 6 - n_pkg - gpus_extra_height);
			const int max_b_width = max(24, width - (width / 3));
			const auto tpc = threads_per_core;
			//? Character width of a row with <dots> threads, with a space between cores
			const auto dots_to_chars = [tpc](const int dots) { return dots + max(0, (dots + tpc - 1) / tpc - 1); };
			//? Largest number of dots fitting in <chars> columns
			const auto chars_to_dots = [&](const int chars) {
				if (chars <= 0) return 0;
				int dots = min(chars, chars * tpc / max(1, tpc + 1));
				while (dots_to_chars(dots + 1) <= chars) dots++;
				return max(dots, 1);
			};

			//? Fit every thread inside the row budget, but keep a reasonably square grid
			int dots_per_row = clamp(max((int)ceil((double)max_threads / grid_budget), min(12, max_threads)), 1, max_threads);
			int cap_chars = max(1, (max_b_width - 2 - (n_pkg - 1)) / n_pkg);
			dots_per_row = min(dots_per_row, max(1, chars_to_dots(cap_chars)));
			per_socket_width = dots_to_chars(dots_per_row);
			int summary_min_w = show_temp ? 24 : 20;
		#ifdef GPU_SUPPORT
			//? Inline gpu summary rows need a wider box
			if (Gpu::count > 0 and Config::getS("show_gpu_info") != "Off")
				summary_min_w = max(summary_min_w, 45);
		#endif
			b_width = clamp(n_pkg * per_socket_width + (n_pkg - 1) + 2, summary_min_w, max_b_width);
			//? Let the dots use the final box width
			per_socket_width = max(1, (b_width - 2 - (n_pkg - 1)) / n_pkg);
			dots_per_row = min(max_threads, chars_to_dots(per_socket_width));

			//? Place every thread dot at its (row, column) inside the grid area
			dot_cells.clear();
			grid_rows = 0;
			{
				const auto core_of = [](const int t) {
					return cmp_less(t, (int)thread_to_core.size()) ? thread_to_core.at(t) : t;
				};
				for (const int& p : iota(0, n_pkg)) {
					const auto& plist = pkg_threads.at(p);
					const int x_base = p * (per_socket_width + 1);
					int x = x_base, row = 0;
					bool first_in_row = true;
					for (size_t i = 0; i < plist.size(); i++) {
						const int core = core_of(plist.at(i));
						size_t j = i;
						while (j < plist.size() and core_of(plist.at(j)) == core) j++;
						const int group = min((int)(j - i), per_socket_width);
						if (not first_in_row and x + 1 + group - 1 > x_base + per_socket_width - 1) {
							row++;
							x = x_base;
							first_in_row = true;
						}
						if (row >= grid_budget or (not first_in_row and x + group > x_base + per_socket_width)) break;
						if (not first_in_row) x++;
						for (const int& k : iota(0, group))
							dot_cells.push_back({plist.at(i + k), row, x++});
						first_in_row = false;
						i = j - 1;
					}
					grid_rows = max(grid_rows, min(row + 1, grid_budget));
				}
				grid_rows = max(1, grid_rows);
			}

			//? Include a divider row between grid and summaries only when it fully fits
			const bool grid_div = (height - 2) >= grid_rows + n_pkg + 5 + gpus_extra_height;
			b_height = min(height - 2, grid_rows + n_pkg + (grid_div ? 5 : 4) + gpus_extra_height);
			//? On clipped panels, drop grid rows that no longer fit (extra cells are not drawn; the load average yields to the grid)
			grid_rows = max(1, min(grid_rows, b_height - 3 - n_pkg - gpus_extra_height));

			//? When other boxes share the screen, shrink the cpu band to its content so the gpu panel gets the rest.
			if (trim(boxes) != "cpu")
				height = clamp(b_height, min_height, height);
			Cpu::height = height;
			y = cpu_bottom ? Term::height - height + 1 : 1;
			Cpu::y = y;

			b_x = x + width - b_width - 1;
			b_y = y + ceil((double)(height - 2) / 2) - ceil((double)b_height / 2) + 1;

			box = createBox(x, y, width, height, Theme::c("cpu_box"), true, (cpu_bottom ? "" : "cpu"), (cpu_bottom ? "cpu" : ""), 1);

			auto& custom = Config::getS("custom_cpu_name");
			//? Frequency is shown per socket inside the box, no chip in the title
			const string cpu_title = uresize((custom.empty() ? Cpu::cpuName : custom), b_width - 5);
			box += createBox(b_x, b_y, b_width, b_height, "", false, cpu_title);
		}

	#ifdef GPU_SUPPORT
		//* Give the gpu panel the vertical space left over by the compact cpu band and the lower panels.
		//* The lower row gets its preferred height first so the memory/disk panel is not clipped.
		if (Gpu::shown) {
			const int available_above_bottom = Term::height - (Cpu::shown ? Cpu::height : 0);
			if (not bottom_shown) {
				Gpu::height = max(3, available_above_bottom);
			}
			else {
				const int max_bottom = max(bottom_min, available_above_bottom - Gpu::min_height);
				const int bottom_height_target = clamp(bottom_pref, bottom_min, max_bottom);
				Gpu::height = max(3, available_above_bottom - bottom_height_target);
			}
			Gpu::x = 1;
			Gpu::width = Term::width;
			Gpu::y = (Cpu::shown and cpu_bottom) ? Term::height - Cpu::height - Gpu::height + 1
				: (Cpu::shown ? Cpu::y + Cpu::height : 1);
			Gpu::total_height = Gpu::height;
			Gpu::box = createBox(Gpu::x, Gpu::y, Gpu::width, Gpu::height, Theme::c("cpu_box"), true, "gpu", "", 5);
		}
	#endif

	#ifdef GPU_SUPPORT
		const int gpu_band_bottom = gpu_band_shown ? Gpu::y + Gpu::height : 0;
		const int gpu_band_height = gpu_band_shown ? Gpu::height : 0;
	#else
		constexpr int gpu_band_bottom = 0, gpu_band_height = 0;
	#endif
		// Top row of the region shared by mem/net/proc.
		const int bottom_start_y = (Cpu::shown and cpu_bottom) ? 1
			: (gpu_band_shown and not (Cpu::shown and cpu_bottom)) ? gpu_band_bottom
			: (Cpu::shown ? Cpu::y + Cpu::height : 1);
		const int bottom_height = max(0, Term::height - (Cpu::shown ? Cpu::height : 0) - gpu_band_height);

		//* Work out the lower box rectangles. They sit side by side when possible, with net before proc.
		int mem_box_x = 1, mem_box_w = static_cast<int>(Term::width), mem_box_h = bottom_height;
		int net_box_x = 1, net_box_y = bottom_start_y, net_box_w = 0, net_box_h = 0;
		int proc_box_x = 1, proc_box_y = bottom_start_y, proc_box_w = 0, proc_box_h = 0;

		if (lower_stack_fallback) {
			const int stack_min = max(LowerLayout::net_min_width, Proc::min_width);
			const int mem_w = clamp(static_cast<int>(round((double)Term::width * Mem::width_p / 100)),
				Mem::min_width, max(Mem::min_width, static_cast<int>(Term::width) - stack_min));
			const int stack_w = static_cast<int>(Term::width) - mem_w;
			const int stack_x = proc_left ? 1 : mem_w + 1;
			mem_box_x = proc_left ? stack_w + 1 : 1;
			mem_box_w = mem_w;
			net_box_x = proc_box_x = stack_x;
			net_box_w = proc_box_w = stack_w;

			const int max_net = max(1, bottom_height - max(1, Proc::min_height));
			const int min_net = min(Net::min_height, max_net);
			const int wanted_net = static_cast<int>(lround(bottom_height * 0.45));
			net_box_h = clamp(wanted_net, min_net, max_net);
			proc_box_h = bottom_height - net_box_h;
			net_box_y = bottom_start_y;
			proc_box_y = bottom_start_y + net_box_h;
		}
		else {
			struct LowerBox { int kind, min_width, weight, x, width; };
			vector<LowerBox> lower;
			if (Mem::shown) lower.push_back({ 0, Mem::min_width, 32, 0, 0 });
			if (Net::shown) lower.push_back({ 1, LowerLayout::net_min_width, 24, 0, 0 });
			if (Proc::shown) lower.push_back({ 2, Proc::min_width, 44, 0, 0 });
			if (proc_left and Mem::shown and lower.size() > 1) {
				//? Keep net before proc while moving mem to the other end.
				const auto mem_it = rng::find_if(lower.begin(), lower.end(), [](const LowerBox& box) { return box.kind == 0; });
				if (mem_it != lower.end()) {
					const LowerBox mem_box = *mem_it;
					lower.erase(mem_it);
					lower.push_back(mem_box);
				}
			}

			int total_min = 0, total_weight = 0;
			for (const auto& box : lower) {
				total_min += box.min_width;
				total_weight += box.weight;
			}
			const int total_width = static_cast<int>(Term::width);
			if (total_width >= total_min) {
				const int extra = total_width - total_min;
				int used_extra = 0;
				for (size_t i = 0; i < lower.size(); i++) {
					const int add = (i + 1 == lower.size()) ? extra - used_extra
						: extra * lower.at(i).weight / max(1, total_weight);
					lower.at(i).width = lower.at(i).min_width + max(0, add);
					used_extra += max(0, add);
				}
			}
			else {
				int used_width = 0;
				for (size_t i = 0; i < lower.size(); i++) {
					const int remaining = lower.size() - i;
					const int box_width = (remaining == 1) ? total_width - used_width
						: max(1, total_width * lower.at(i).min_width / max(1, total_min));
					lower.at(i).width = box_width;
					used_width += box_width;
				}
			}

			int cursor_x = 1;
			for (auto& box : lower) {
				box.x = cursor_x;
				cursor_x += box.width;
				if (box.kind == 0) {
					mem_box_x = box.x;
					mem_box_w = box.width;
				}
				else if (box.kind == 1) {
					net_box_x = box.x;
					net_box_y = bottom_start_y;
					net_box_w = box.width;
					net_box_h = bottom_height;
				}
				else {
					proc_box_x = box.x;
					proc_box_y = bottom_start_y;
					proc_box_w = box.width;
					proc_box_h = bottom_height;
				}
			}
		}

		//* Calculate and draw mem box outlines
		if (Mem::shown) {
			using namespace Mem;
			auto show_disks = Config::getB("show_disks");
			auto swap_disk = Config::getB("swap_disk");
			auto mem_graphs = Config::getB("mem_graphs");

			width = mem_box_w;
			height = mem_box_h;
			x = mem_box_x;
			y = bottom_start_y;

			if (show_disks) {
				mem_width = ceil((double)(width - 3) / 2);
				mem_width += mem_width % 2;
				disks_width = width - mem_width - 2;
				divider = x + mem_width;
			}
			else
				mem_width = width - 1;

			item_height = has_swap and not swap_disk ? 6 : 4;
			if (height - (has_swap and not swap_disk ? 3 : 2) > 2 * item_height)
				mem_size = 3;
			else if (mem_width > 25)
				mem_size = 2;
			else
				mem_size = 1;

			mem_meter = max(0, mem_width - (mem_size > 2 ? 7 : 17));
			if (mem_size == 1) mem_meter += 6;

			if (mem_graphs) {
				graph_height = max(1, (int)round((double)((height - (has_swap and not swap_disk ? 2 : 1)) - (mem_size == 3 ? 2 : 1) * item_height) / item_height));
				if (graph_height > 1) mem_meter += 6;
			}
			else
				graph_height = 0;

			if (show_disks) {
				disk_meter = max(-14, width - mem_width - 23);
				if (disks_width < 25) disk_meter += 14;
			}

			box = createBox(x, y, width, height, Theme::c("mem_box"), true, "mem", "", 2);
			box += Mv::to(y, (show_disks ? divider + 2 : x + width - 9)) + Theme::c("mem_box") + Symbols::title_left + (show_disks ? Fx::b : "")
				+ Theme::c("hi_fg") + 'd' + Theme::c("title") + "isks" + Fx::ub + Theme::c("mem_box") + Symbols::title_right;
			Input::mouse_mappings["d"] = {y, (show_disks ? divider + 3 : x + width - 8), 1, 5};
			if (show_disks) {
				box += Mv::to(y, divider) + Symbols::div_up + Mv::to(y + height - 1, divider) + Symbols::div_down + Theme::c("div_line");
				for (auto i : iota(1, height - 1))
					box += Mv::to(y + i, divider) + Symbols::v_line;
			}
		}

		//* Calculate and draw net box outlines
		if (Net::shown) {
			using namespace Net;
			width = net_box_w;
			height = net_box_h;
			x = net_box_x;
			y = net_box_y;

			b_width = (width > 45) ? 27 : 19;
			b_height = (height > 10) ? 9 : max(1, height - 2);
			b_x = x + width - b_width - 1;
			b_y = y + ((height - 2) / 2) - b_height / 2 + 1;
			d_graph_height = round((double)(height - 2) / 2);
			u_graph_height = height - 2 - d_graph_height;

			box = createBox(x, y, width, height, Theme::c("net_box"), true, "net", "", 3);
			auto swap_up_down = Config::getB("swap_upload_download");
			if (swap_up_down)
				box += createBox(b_x, b_y, b_width, b_height, "", false, "upload", "download");
			else
				box += createBox(b_x, b_y, b_width, b_height, "", false, "download", "upload");
		}

		//* Calculate and draw proc box outlines
		if (Proc::shown) {
			using namespace Proc;
			width = proc_box_w;
			height = proc_box_h;
			x = proc_box_x;
			y = proc_box_y;
			select_max = height - 3;
			box = createBox(x, y, width, height, Theme::c("proc_box"), true, "proc", "", 4);
		}
	}
}
