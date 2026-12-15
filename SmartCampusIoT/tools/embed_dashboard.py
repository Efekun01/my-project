"""Synchronize dashboard.html with ESP32 PROGMEM files (dashboard.h and dashboard.cpp)."""
from pathlib import Path

root = Path(__file__).resolve().parents[1]
html = (root / 'dashboard.html').read_text(encoding='utf-8')
assert ')CAMPUS_HTML"' not in html

sketch_dir = root / 'SmartCampusLocal'
(sketch_dir / 'dashboard.h').write_text(
    '#pragma once\n#include <Arduino.h>\n\nextern const char DASHBOARD_HTML[] PROGMEM;\n',
    encoding='utf-8',
)
(sketch_dir / 'dashboard.cpp').write_text(
    '#include "dashboard.h"\n\nconst char DASHBOARD_HTML[] PROGMEM = R"CAMPUS_HTML('
    + html
    + ')CAMPUS_HTML";\n',
    encoding='utf-8',
)
