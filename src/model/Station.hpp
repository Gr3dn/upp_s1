#ifndef MODEL_STATION_HPP
#define MODEL_STATION_HPP

// Soubor: datovy popis jedne mericí stanice.
// Stanice je jen nositel dat; vypocty nad ni delá Analyzer.

#include <string>
#include <vector>

#include "Measurement.hpp"

/**
 * Mericí meteorologicka stanice se svymi merenimi a odvozenymi agregacemi.
 *
 * Krome zakladnich udaju (id, nazev, zemepisne souradnice) drzi stanice
 * i vsechna sva mereni, priznak validity (zda prosla predzpracovanim) a
 * prumerne mesicni teploty indexovane cislem mesice 1..12 (index 0 se
 * nepouziva).
 */
struct Station {
    int id = 0;                        // identifikator ze souboru stanice.csv
    std::string name;                  // orientacni nazev stanice
    double lat = 0.0;                  // zemepisna sirka
    double lon = 0.0;                  // zemepisna delka

    std::vector<Measurement> measurements; // vsechna mereni teto stanice

    bool valid = false;                // prosla stanice predzpracovanim?
    double monthlyAverage[13] = {0.0}; // prumerna teplota v mesici, index 1..12
};

#endif // MODEL_STATION_HPP
