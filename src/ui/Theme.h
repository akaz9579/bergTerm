// Owner: Aman Kazi
// Every colour the UI uses, in one place. Panels never write a colour literal;
// they use these names, so the look can change here without touching panel code.
//   accent  - the one signal colour: focused panel border, palette prompt
//   up/down - price moves only, never decoration
//   muted   - secondary text such as hints, dates and the simulated-data label
#pragma once

#include <ftxui/screen/color.hpp>

namespace theme {

inline const ftxui::Color accent = ftxui::Color::RGB(94, 200, 190);
inline const ftxui::Color up = ftxui::Color::RGB(96, 196, 120);
inline const ftxui::Color down = ftxui::Color::RGB(228, 98, 98);
inline const ftxui::Color muted = ftxui::Color::RGB(130, 136, 144);
inline const ftxui::Color border = ftxui::Color::RGB(70, 76, 84);

}  // namespace theme
