// Soubor: implementace zapisu vykyvu do vykyvy.csv (vcetne razeni).
#include "CsvWriter.hpp"

#include <fstream>
#include <algorithm>
#include <iomanip>

void CsvWriter::writeFluctuations(std::vector<Fluctuation>& fluctuations,
                                  const std::string& path) {
    std::sort(fluctuations.begin(), fluctuations.end(),
              [](const Fluctuation& a, const Fluctuation& b) {
                  if (a.station_id != b.station_id) return a.station_id < b.station_id;
                  if (a.month != b.month) return a.month < b.month;
                  return a.year < b.year;
              });

    std::ofstream out(path);
    out << "ID stanice;měsíc detekce;druhý z roků detekce;hodnota rozdílu teplot\n";
    for (const auto& f : fluctuations) {
        out << f.station_id << ";"
            << f.month << ";"
            << f.year << ";"
            << std::fixed << std::setprecision(4) << f.diff << "\n";
    }
}
