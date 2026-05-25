// Soubor: implementace rizeni zpracovani (kroky 1-5, seriove i paralelne).
#include "Processor.hpp"

#include <vector>
#include <cstddef>
#include <iostream>
#include <chrono>

#include "Parallel.hpp"
#include "Analyzer.hpp"
#include "../model/Measurement.hpp"
#include "../model/Fluctuation.hpp"
#include "../svg/SvgRenderer.hpp"
#include "../io/CsvWriter.hpp"

Processor::Processor(bool parallel) : parallel(parallel) {}

void Processor::run(std::vector<Station>& stations,
                    const std::unordered_map<int, int>& idToIndex,
                    std::vector<std::string>& lines) {
    const std::size_t stationCount = stations.size();

    // Pofazove mereni casu jednotlivych kroku.
    using clk = std::chrono::high_resolution_clock;
    auto ts = clk::now();
    auto phase = [&](const char* label) {
        const auto t = clk::now();
        std::cout << label << std::chrono::duration<double>(t - ts).count() << " s\n";
        ts = t;
    };

    // --- Krok 1: paralelni parsovani radku ---
    // Kazde vlakno plni vlastni schránky (jedna prihradka na stanici) a drzi
    // si vlastni min/max.
    const unsigned parseWorkers = chosenThreadCount(parallel, lines.size());

    std::vector<std::vector<std::vector<Measurement>>> bins(
        parseWorkers, std::vector<std::vector<Measurement>>(stationCount));
    std::vector<double> partMin(parseWorkers, 1e9);
    std::vector<double> partMax(parseWorkers, -1e9);
    std::vector<std::size_t> partSkipped(parseWorkers, 0); // pocet vadnych radku na vlakno

    runParallelN(parseWorkers, lines.size(),
                 [&](unsigned tid, std::size_t lo, std::size_t hi) {
        double mn = 1e9;
        double mx = -1e9;
        std::size_t skipped = 0;
        for (std::size_t i = lo; i < hi; ++i) {
            int id;
            int year;
            int month;
            float value;
            // Vadny radek tise preskocime (jen napocitame).
            if (!Analyzer::parseMeasurementLine(lines[i], id, year, month, value)) {
                ++skipped;
                continue;
            }

            if (value < mn) mn = value;
            if (value > mx) mx = value;

            auto it = idToIndex.find(id);
            if (it != idToIndex.end()) {
                bins[tid][it->second].push_back({year, month, value});
            }
        }
        // Zapis lokalnich vysledku do sveho slotu.
        partMin[tid] = mn;
        partMax[tid] = mx;
        partSkipped[tid] = skipped;
    });

    // slouceni castecnych minim/maxim do globalnich hodnot
    double globalMin = 1e9;
    double globalMax = -1e9;
    std::size_t totalSkipped = 0;
    for (unsigned t = 0; t < parseWorkers; ++t) {
        if (partMin[t] < globalMin) globalMin = partMin[t];
        if (partMax[t] > globalMax) globalMax = partMax[t];
        totalSkipped += partSkipped[t];
    }
    if (totalSkipped > 0) {
        std::cerr << "Upozorneni: preskoceno " << totalSkipped
                  << " poskozenych radku mereni\n";
    }

    lines.clear();
    lines.shrink_to_fit();
    phase("[faze C] parse + min/max: ");

    // --- Krok 2: slouceni schránek do mereni jednotlivych stanic ---
    runParallelN(chosenThreadCount(parallel, stationCount), stationCount,
                 [&](unsigned, std::size_t lo, std::size_t hi) {
        for (std::size_t s = lo; s < hi; ++s) {
            std::size_t total = 0;
            for (unsigned t = 0; t < parseWorkers; ++t) {
                total += bins[t][s].size();
            }
            stations[s].measurements.reserve(total);
            for (unsigned t = 0; t < parseWorkers; ++t) {
                std::vector<Measurement>& src = bins[t][s];
                stations[s].measurements.insert(
                    stations[s].measurements.end(), src.begin(), src.end());
            }
        }
    });

    bins.clear();
    bins.shrink_to_fit();
    phase("[faze D] slouceni:        ");

    // --- Krok 3: analyza stanic (validita, prumery, vykyvy) ---
    const unsigned analyzeWorkers = chosenThreadCount(parallel, stationCount);
    std::vector<std::vector<Fluctuation>> partial(analyzeWorkers);

    runParallelN(analyzeWorkers, stationCount,
                 [&](unsigned tid, std::size_t lo, std::size_t hi) {
        for (std::size_t s = lo; s < hi; ++s) {
            std::vector<Fluctuation> found = Analyzer::analyzeStation(stations[s]);
            if (!found.empty()) {
                partial[tid].insert(partial[tid].end(), found.begin(), found.end());
            }
        }
    });

    std::vector<Fluctuation> allFluctuations;
    for (auto& part : partial) {
        allFluctuations.insert(allFluctuations.end(), part.begin(), part.end());
    }
    phase("[faze E] analyza:         ");

    // --- Krok 4: vykresleni 12 SVG map (jeden mesic = jedna nezavisla uloha) ---
    SvgRenderer svg;
    svg.loadTemplate();
    runParallelN(chosenThreadCount(parallel, 12), 12,
                 [&](unsigned, std::size_t lo, std::size_t hi) {
        for (std::size_t m = lo; m < hi; ++m) {
            svg.renderMonth(static_cast<int>(m) + 1, stations, globalMin, globalMax);
        }
    });
    phase("[faze F] SVG mapy:        ");

    // --- Krok 5: zapis vykyvu do vykyvy.csv ---
    CsvWriter().writeFluctuations(allFluctuations);
    phase("[faze G] zapis CSV:       ");
}
