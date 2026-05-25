// Soubor: vstupni bod programu.
// Zpracuje argumenty prikazove radky, nacte vstupy a spusti zpracovani.
//
// Spousteni se tremi parametry:
//   ./upp_sp1 <stanice.csv> <mereni.csv> <--serial|--parallel>

#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <chrono>
#include <clocale>
#include <exception>

#include "io/CsvLoader.hpp"
#include "core/Processor.hpp"

int main(int argc, char** argv) {
    std::setlocale(LC_ALL, "C");

    if (argc < 4) {
        std::cerr << "Pouziti: " << argv[0]
                  << " <stanice.csv> <mereni.csv> <--serial|--parallel>\n";
        return 1;
    }

    const std::string staniceFile = argv[1];
    const std::string mereniFile = argv[2];
    const std::string mode = argv[3];

    if (mode != "--serial" && mode != "--parallel") {
        std::cerr << "Treti parametr musi byt --serial nebo --parallel.\n";
        return 1;
    }
    const bool parallel = (mode == "--parallel");

    const auto startTime = std::chrono::high_resolution_clock::now();

    // Cely beh je v try/catch (vcetne vyjimek propagovanych z vlaken).
    try {
        CsvLoader loader;
        std::unordered_map<int, int> idToIndex;

        // Pofazove mereni casu nacitani.
        const auto tA0 = std::chrono::high_resolution_clock::now();
        std::vector<Station> stations = loader.loadStations(staniceFile, idToIndex);
        const auto tA1 = std::chrono::high_resolution_clock::now();
        if (stations.empty()) {
            std::cerr << "Nebyly nacteny zadne stanice.\n";
            return 1;
        }
        std::vector<std::string> lines = loader.readMeasurementLines(mereniFile, parallel);
        const auto tB1 = std::chrono::high_resolution_clock::now();

        std::cout << "[faze A] nacteni stanic:  "
                  << std::chrono::duration<double>(tA1 - tA0).count() << " s\n";
        std::cout << "[faze B] nacteni mereni:  "
                  << std::chrono::duration<double>(tB1 - tA1).count() << " s\n";

        Processor processor(parallel);
        processor.run(stations, idToIndex, lines);
    } catch (const std::exception& e) {
        std::cerr << "Chyba pri zpracovani: " << e.what() << "\n";
        return 1;
    }

    const auto endTime = std::chrono::high_resolution_clock::now();
    const std::chrono::duration<double> elapsed = endTime - startTime;
    std::cout << "Time elapsed: " << elapsed.count() << " s\n";

    return 0;
}
