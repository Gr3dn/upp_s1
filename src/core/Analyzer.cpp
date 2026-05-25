// Soubor: implementace parsovani radku a analyzy jedne stanice.
#include "Analyzer.hpp"

#include <cmath>
#include <vector>

namespace {

/**
 * Precte cele cislo (vcetne pripadneho minus) a posune ukazatel za posledni
 * cislici. Zastavi se na prvnim neciselnem znaku (oddelovac nebo konec).
 *
 * @param p  reference na ukazatel ve vstupnim retezci (posune se).
 * @param ok nastavi se na false, pokud na pozici neni zadna cislice.
 * @return prectena hodnota (pri chybe 0).
 */
int readInt(const char*& p, bool& ok) {
    bool negative = false;
    if (*p == '-') {
        negative = true;
        ++p;
    }
    if (*p < '0' || *p > '9') { // ocekavali jsme cislo, ale neni tu
        ok = false;
        return 0;
    }
    long value = 0;
    while (*p >= '0' && *p <= '9') {
        value = value * 10 + (*p - '0');
        ++p;
    }
    return negative ? -static_cast<int>(value) : static_cast<int>(value);
}

/**
 * Precte desetinne cislo ve tvaru [-]cele[.zlomek]. Slozitejsi zapis (napr.
 * exponent) v techto datech neni, proto staci tato prima varianta.
 *
 * @param p  reference na ukazatel ve vstupnim retezci (posune se).
 * @param ok nastavi se na false, pokud na pozici neni zadna cislice ani tecka.
 * @return prectena hodnota (pri chybe 0).
 */
float readFloat(const char*& p, bool& ok) {
    bool negative = false;
    if (*p == '-') {
        negative = true;
        ++p;
    }
    if ((*p < '0' || *p > '9') && *p != '.') {
        ok = false;
        return 0.0f;
    }
    double value = 0.0;
    while (*p >= '0' && *p <= '9') {
        value = value * 10.0 + (*p - '0');
        ++p;
    }
    if (*p == '.') {
        ++p;
        double frac = 0.0;
        double scale = 1.0;
        while (*p >= '0' && *p <= '9') {
            frac = frac * 10.0 + (*p - '0');
            scale *= 10.0;
            ++p;
        }
        value += frac / scale;
    }
    return static_cast<float>(negative ? -value : value);
}

/** Overi a preskoci ocekavany stredník; pri jeho chybeni nastavi ok=false. */
void expectDelim(const char*& p, bool& ok) {
    if (*p == ';') {
        ++p;
    } else {
        ok = false;
    }
}

/** Preskoci aktualni pole az za nasledujici stredník (nepotrebne sloupce). */
void skipField(const char*& p) {
    while (*p != '\0' && *p != ';') {
        ++p;
    }
    if (*p == ';') {
        ++p;
    }
}

} // namespace

bool Analyzer::parseMeasurementLine(const std::string& line, int& stationId,
                                    int& year, int& month, float& value) {
    stationId = -1;
    year = -1;
    month = -1;
    value = 0.0f;

    const char* p = line.c_str();
    bool ok = true;

    stationId = readInt(p, ok);  expectDelim(p, ok); // pole 0: station_id
    skipField(p);                                     // pole 1: ordinal (nepotrebne)
    year = readInt(p, ok);       expectDelim(p, ok);  // pole 2: rok
    month = readInt(p, ok);      expectDelim(p, ok);  // pole 3: mesic
    skipField(p);                                     // pole 4: den (nepotrebne)
    value = readFloat(p, ok);                         // pole 5: hodnota

    // Radek zahodime, pokud nektere pole chybelo nebo nema smysl.
    if (!ok) {
        return false;
    }
    if (stationId <= 0 || month < 1 || month > 12) {
        return false;
    }
    if (year < 1700 || year > 3000) { // ochrana proti zjevnym nesmyslum
        return false;
    }
    return true;
}

std::vector<Fluctuation> Analyzer::analyzeStation(Station& station) {
    station.valid = false;
    if (station.measurements.empty()) {
        return {};
    }

    // Rozsah let stanice; vse pak indexujeme posunem (rok - minYear).
    int minYear = station.measurements.front().year;
    int maxYear = minYear;
    for (const auto& m : station.measurements) {
        if (m.year < minYear) minYear = m.year;
        if (m.year > maxYear) maxYear = m.year;
    }
    const int span = maxYear - minYear + 1;

    // Soucty a pocty hodnot po dvojici (rok, mesic) ve dvou plochych polich.
    std::vector<double> sum(static_cast<std::size_t>(span) * 12, 0.0);
    std::vector<int> count(static_cast<std::size_t>(span) * 12, 0);

    for (const auto& m : station.measurements) {
        const int mi = m.month - 1;
        if (mi < 0 || mi > 11) {
            continue;
        }
        const std::size_t k = static_cast<std::size_t>(m.year - minYear) * 12 + mi;
        sum[k] += m.value;
        count[k] += 1;
    }

    // Ktere roky maji aspon jedno mereni + nejdelsi souvisly usek let.
    int distinctYears = 0;
    int run = 0;
    int longestRun = 0;
    for (int y = 0; y < span; ++y) {
        bool present = false;
        for (int mi = 0; mi < 12; ++mi) {
            if (count[static_cast<std::size_t>(y) * 12 + mi] > 0) {
                present = true;
                break;
            }
        }
        if (present) {
            ++distinctYears;
            ++run;
            if (run > longestRun) longestRun = run;
        } else {
            run = 0;
        }
    }

    // Pravidla predzpracovani: aspon 5 souvislych let a v prumeru aspon
    // 100 hodnot na rok s daty.
    const bool hasFive = longestRun >= 5;
    const double perYear =
        static_cast<double>(station.measurements.size()) / distinctYears;
    if (!hasFive || perYear < 100.0) {
        return {};
    }
    station.valid = true;

    // Prumerna teplota stanice v kazdém mesici pres vsechna leta.
    for (int mi = 0; mi < 12; ++mi) {
        double monthSum = 0.0;
        int monthCount = 0;
        for (int y = 0; y < span; ++y) {
            const std::size_t k = static_cast<std::size_t>(y) * 12 + mi;
            monthSum += sum[k];
            monthCount += count[k];
        }
        station.monthlyAverage[mi + 1] = (monthCount > 0) ? monthSum / monthCount : 0.0;
    }

    // Detekce mezirocnich vykyvu po jednotlivych mesicich.
    std::vector<Fluctuation> result;
    for (int mi = 0; mi < 12; ++mi) {
        // Hranice z nejnizsiho a nejvyssiho rocniho prumeru daného mesice.
        double lowest = 0.0;
        double highest = 0.0;
        bool any = false;
        for (int y = 0; y < span; ++y) {
            const std::size_t k = static_cast<std::size_t>(y) * 12 + mi;
            if (count[k] == 0) {
                continue;
            }
            const double avg = sum[k] / count[k];
            if (!any) {
                lowest = highest = avg;
                any = true;
            } else {
                if (avg < lowest) lowest = avg;
                if (avg > highest) highest = avg;
            }
        }
        if (!any) {
            continue;
        }
        const double threshold = 0.75 * (highest - lowest);

        // Porovnavame jen skutecne sousedni roky (rok a rok+1), oba s daty.
        for (int y = 0; y + 1 < span; ++y) {
            const std::size_t k1 = static_cast<std::size_t>(y) * 12 + mi;
            const std::size_t k2 = static_cast<std::size_t>(y + 1) * 12 + mi;
            if (count[k1] == 0 || count[k2] == 0) {
                continue;
            }
            const double avg1 = sum[k1] / count[k1];
            const double avg2 = sum[k2] / count[k2];
            const double diff = std::fabs(avg2 - avg1);
            if (diff > threshold) {
                result.push_back({station.id, mi + 1, minYear + y + 1, diff});
            }
        }
    }

    return result;
}
