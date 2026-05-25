// Soubor: implementace vykreslovani SVG map (barvy, souradnice, body).
#include "SvgRenderer.hpp"

#include <fstream>
#include <sstream>
#include <algorithm>
#include <iomanip>

namespace {

// Rohy slepe mapy CR dle zadani (levy horni a pravy spodni roh).
constexpr double LAT_MAX = 51.03806105663445; // horni okraj
constexpr double LAT_MIN = 48.521003814763994; // spodni okraj
constexpr double LON_MIN = 12.102209054269062; // levy okraj
constexpr double LON_MAX = 18.866923511078615; // pravy okraj

// Rozmery odpovidaji atributu viewBox slepe mapy (czmap.svg).
constexpr int MAP_WIDTH = 1412;
constexpr int MAP_HEIGHT = 809;

const char* const MONTH_NAMES[] = {
    "", "leden", "unor", "brezen", "duben", "kveten", "cerven",
    "cervenec", "srpen", "zari", "rijen", "listopad", "prosinec"
};

} // namespace

bool SvgRenderer::loadTemplate(const std::string& path) {
    std::ifstream in(path);
    if (!in.is_open()) {
        in.open("../" + path);
    }

    if (in.is_open()) {
        std::stringstream buffer;
        buffer << in.rdbuf();
        templateContent = buffer.str();

        const std::size_t pos = templateContent.rfind("</svg>");
        if (pos != std::string::npos) {
            templateContent.erase(pos);
        }
        return true;
    }

    // zaloha: prazdne sede pozadi se shodnym viewBox
    templateContent =
        "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1412\" height=\"809\" "
        "viewBox=\"0 0 1412 809\">\n"
        "<rect width=\"100%\" height=\"100%\" fill=\"#f0f0f0\"/>\n";
    return false;
}

void SvgRenderer::renderMonth(int month, const std::vector<Station>& stations,
                              double globalMin, double globalMax) const {
    const std::string filename = std::string(MONTH_NAMES[month]) + ".svg";
    std::ofstream out(filename);

    out << templateContent;

    const double midVal = (globalMin + globalMax) / 2.0;

    for (const auto& st : stations) {
        if (!st.valid) {
            continue;
        }

        const double val = st.monthlyAverage[month];

        // barva na skale modra -> zluta (stred) -> cervena (linearne)
        int r = 0;
        int g = 0;
        int b = 0;
        if (val <= midVal) {
            double ratio = (val - globalMin) / (midVal - globalMin);
            ratio = std::max(0.0, std::min(1.0, ratio));
            r = static_cast<int>(255 * ratio);
            g = static_cast<int>(255 * ratio);
            b = static_cast<int>(255 * (1.0 - ratio));
        } else {
            double ratio = (val - midVal) / (globalMax - midVal);
            ratio = std::max(0.0, std::min(1.0, ratio));
            r = 255;
            g = static_cast<int>(255 * (1.0 - ratio));
            b = 0;
        }

        // linearni mapovani souradnic (placata Zeme)
        const double x = (st.lon - LON_MIN) / (LON_MAX - LON_MIN) * MAP_WIDTH;
        const double y = (LAT_MAX - st.lat) / (LAT_MAX - LAT_MIN) * MAP_HEIGHT;

        out << "<circle cx=\"" << x << "\" cy=\"" << y << "\" r=\"5\" fill=\"rgb("
            << r << "," << g << "," << b << ")\" stroke=\"black\" stroke-width=\"0.5\">\n";
        out << "  <title>" << st.name << " ("
            << std::fixed << std::setprecision(2) << val << " °C)</title>\n";
        out << "</circle>\n";
    }

    out << "</svg>\n";
}
