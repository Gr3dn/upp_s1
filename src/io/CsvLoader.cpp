// Soubor: implementace nacitani stanic a radku mereni z CSV.
#include "CsvLoader.hpp"

#include <fstream>
#include <iostream>
#include <stdexcept>
#include <utility>
#include <thread>
#include <vector>
#include <ios>

namespace {

/**
 * Odstrani ze zacatku retezce volitelnou znacku UTF-8 BOM (EF BB BF).
 * CSV soubory v UTF-8 ji nekdy obsahuji a porusila by parsovani prvniho pole.
 *
 * @param s retezec, ktery se pripadne upravi na miste.
 */
void stripUtf8Bom(std::string& s) {
    if (s.size() >= 3 &&
        static_cast<unsigned char>(s[0]) == 0xEF &&
        static_cast<unsigned char>(s[1]) == 0xBB &&
        static_cast<unsigned char>(s[2]) == 0xBF) {
        s.erase(0, 3);
    }
}

/**
 * Odstrani z konce retezce znak CR (0x0D). Soubory ulozene ve Windows pouzivaji
 * konce radku CRLF; na Linuxu pak getline ponecha na konci osamoceny '\r',
 * ktery by se jinak dostal do posledniho pole. Tim je nacitani nezavisle na OS.
 *
 * @param s retezec, ktery se pripadne upravi na miste.
 */
void stripTrailingCr(std::string& s) {
    if (!s.empty() && s.back() == '\r') {
        s.pop_back();
    }
}

/**
 * Pozna, zda radek vypada jako datovy (zacina cislici) - na rozdil od hlavicky,
 * ktera zacina nazvem sloupce. Diky tomu funguje nacitani i u souboru bez
 * hlavicky: prvni radek se zahodi jen tehdy, je-li to opravdu hlavicka.
 *
 * @param s zkoumany radek.
 * @return true, zacina-li (po pripadnych mezerach) cislici.
 */
bool looksLikeDataRow(const std::string& s) {
    std::size_t i = 0;
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) {
        ++i;
    }
    return i < s.size() && s[i] >= '0' && s[i] <= '9';
}

} // namespace

std::vector<Station> CsvLoader::loadStations(
    const std::string& path,
    std::unordered_map<int, int>& idToIndex) {

    std::vector<Station> stations;

    std::ifstream in(path);
    if (!in.is_open()) {
        std::cerr << "Nelze otevrit soubor se stanicemi: " << path << "\n";
        return stations;
    }

    std::string line;
    bool firstRow = true;
    int lineNumber = 0;

    while (std::getline(in, line)) {
        ++lineNumber;
        stripUtf8Bom(line);   // BOM muze byt jen na uplnem zacatku souboru
        stripTrailingCr(line);

        // Prvni radek zahodime jen tehdy, jde-li o hlavicku (ne datovy radek).
        if (firstRow) {
            firstRow = false;
            if (!looksLikeDataRow(line)) {
                continue;
            }
        }
        if (line.empty()) {
            continue;
        }

        // Radek ma tvar id;nazev;sirka;delka. Najdeme tri stredníky a pole
        // mezi nimi vyrizneme primo - nazev muze obsahovat mezery, ale stredník
        // ne, takze deleni je jednoznacne.
        const std::size_t d1 = line.find(';');
        const std::size_t d2 = (d1 == std::string::npos) ? d1 : line.find(';', d1 + 1);
        const std::size_t d3 = (d2 == std::string::npos) ? d2 : line.find(';', d2 + 1);
        if (d1 == std::string::npos || d2 == std::string::npos || d3 == std::string::npos) {
            std::cerr << "Preskakuji poskozeny radek stanice c. " << lineNumber << "\n";
            continue;
        }

        Station st;
        // Prevody mohou vyhodit vyjimku pri necitelnem cisle - takovy radek
        // radeji preskocime, nez aby cely program spadl.
        try {
            st.id = std::stoi(line.substr(0, d1));
            st.name = line.substr(d1 + 1, d2 - d1 - 1);
            st.lat = std::stod(line.substr(d2 + 1, d3 - d2 - 1));
            st.lon = std::stod(line.substr(d3 + 1));
        } catch (const std::exception&) {
            std::cerr << "Preskakuji nevalidni radek stanice c. " << lineNumber << "\n";
            continue;
        }

        // Sanity check: kladne id a souradnice v rozsahu zemekoule.
        if (st.id <= 0) {
            continue;
        }
        if (st.lat < -90.0 || st.lat > 90.0 || st.lon < -180.0 || st.lon > 180.0) {
            std::cerr << "Preskakuji stanici " << st.id
                      << " s nesmyslnymi souradnicemi\n";
            continue;
        }

        idToIndex[st.id] = static_cast<int>(stations.size());
        stations.push_back(std::move(st));
    }

    return stations;
}

std::vector<std::string> CsvLoader::readMeasurementLines(const std::string& path,
                                                         bool parallel) {
    // Zjisteni velikosti souboru (pro rozdeleni na useky a pro rozhodnuti,
    // zda se delba mezi vlakna vubec vyplati).
    std::ifstream probe(path, std::ios::binary | std::ios::ate);
    if (!probe.is_open()) {
        std::cerr << "Nelze otevrit soubor s merenimi: " << path << "\n";
        return {};
    }
    const std::streamoff fileSize = probe.tellg();
    probe.close();
    if (fileSize <= 0) {
        return {};
    }

    unsigned workers = parallel ? std::thread::hardware_concurrency() : 1u;
    if (workers == 0) {
        workers = 1;
    }
    // U malych souboru se rezie vlaken nevyplati - ctime jednovlaknove.
    if (workers > 1 && fileSize < (1 << 20)) {
        workers = 1;
    }

    // -------- Jednovlaknove cteni (seriovy rezim) --------
    if (workers <= 1) {
        std::vector<std::string> lines;
        std::ifstream in(path, std::ios::binary);
        std::string line;
        bool firstRow = true;
        while (std::getline(in, line)) {
            stripUtf8Bom(line);
            stripTrailingCr(line);
            if (firstRow) { // prvni radek je hlavicka, neni-li to rovnou data
                firstRow = false;
                if (!looksLikeDataRow(line)) {
                    continue;
                }
            }
            if (!line.empty()) {
                lines.push_back(std::move(line));
            }
        }
        return lines;
    }

    // -------- Paralelni cteni: kazde vlakno cte svuj usek souboru --------
    // Soubor rozdelime na 'workers' souvislych useku. Vlakno t zpracuje radky,
    // ktere zacinaji v useku [begin, end). Radek presahujici hranici docte cely
    // (zacina v jeho useku); dalsi vlakno svuj prvni neuplny radek zahodi.
    std::vector<std::vector<std::string>> parts(workers);
    std::vector<std::thread> pool;
    pool.reserve(workers);

    for (unsigned t = 0; t < workers; ++t) {
        pool.emplace_back([&, t]() {
            std::ifstream in(path, std::ios::binary);
            if (!in.is_open()) {
                return;
            }

            const std::streamoff begin = (fileSize * static_cast<std::streamoff>(t)) / workers;
            const std::streamoff end   = (fileSize * static_cast<std::streamoff>(t + 1)) / workers;

            // Cely usek [begin, end) nacteme jednim ctenim do vlastniho bufferu
            // vlakna - to je mnohem rychlejsi nez getline po jednotlivych radcich.
            in.seekg(begin);
            std::vector<char> buf(static_cast<std::size_t>(end - begin));
            in.read(buf.data(), static_cast<std::streamsize>(buf.size()));
            buf.resize(static_cast<std::size_t>(in.gcount()));

            // Radek presahujici hranici 'end' docteme az po nejblizsi '\n'
            // (zacina v tomto useku, takze patri tomuto vlaknu).
            char c;
            while (in.get(c)) {
                buf.push_back(c);
                if (c == '\n') {
                    break;
                }
            }

            // Nakrajeni bufferu na radky podle '\n'.
            const std::size_t n = buf.size();
            std::size_t i = 0;
            if (t != 0) {
                // preskocit neuplny prvni radek (patri predchozimu vlaknu)
                while (i < n && buf[i] != '\n') ++i;
                if (i < n) ++i;
            }

            bool headerPending = (t == 0); // prvni radek souboru je hlavicka
            std::size_t start = i;
            for (; i <= n; ++i) {
                if (i == n || buf[i] == '\n') {
                    std::size_t len = i - start;
                    if (len > 0 && buf[start + len - 1] == '\r') {
                        --len; // odstranit CR u konce radku (CRLF)
                    }
                    std::string line(buf.data() + start, len);
                    start = i + 1;
                    if (headerPending) {
                        headerPending = false;
                        stripUtf8Bom(line);
                        if (!looksLikeDataRow(line)) {
                            continue; // byla to hlavicka
                        }
                    }
                    if (!line.empty()) {
                        parts[t].push_back(std::move(line));
                    }
                }
            }
        });
    }
    for (auto& th : pool) {
        th.join();
    }

    // Slouceni casti v poradi souboru (presun bez kopirovani).
    std::size_t total = 0;
    for (const auto& part : parts) {
        total += part.size();
    }
    std::vector<std::string> lines;
    lines.reserve(total);
    for (auto& part : parts) {
        for (auto& l : part) {
            lines.push_back(std::move(l));
        }
        part.clear();
        part.shrink_to_fit();
    }
    return lines;
}
