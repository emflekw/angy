#ifndef THEME_H
#define THEME_H

#include <QPalette>
#include <QString>

namespace Theme {

QPalette palette(bool dark);
QString styleSheet(bool dark);
void apply(bool dark);

} // namespace Theme

#endif // THEME_H
