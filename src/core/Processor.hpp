#ifndef CORE_PROCESSOR_HPP
#define CORE_PROCESSOR_HPP

// Soubor: rizeni celeho zpracovani dat.
// Jedna trida zvlada obe varianty - seriovou i paralelni. Rozhoduje o tom
// priznak 'parallel' predany v konstruktoru; pri seriovem behu se vse provede
// v jednom vlakne, jinak se prace rozdeli mezi vlakna pomucky runParallelN.

#include <string>
#include <vector>
#include <unordered_map>

#include "../model/Station.hpp"

/**
 * Rizeni vsech kroku zpracovani (parsovani, predzpracovani, analyza, vystupy).
 *
 * Seriova i paralelni varianta sdileji tentyz kod; lisi se pouze poctem
 * pracovnich vlaken, ktery se odvozuje od priznaku predaneho v konstruktoru.
 */
class Processor {
public:
    /**
     * @param parallel true pro paralelni beh (vice vlaken), false pro seriovy.
     */
    explicit Processor(bool parallel);

    /**
     * Provede vsechny kroky zpracovani: parsovani mereni a prirazeni stanicim,
     * vypocet globalniho minima/maxima, predzpracovani a detekci vykyvu,
     * vykresleni 12 SVG map a zapis souboru vykyvy.csv.
     *
     * @param stations  nactene stanice (naplni se merenimi a vysledky).
     * @param idToIndex mapa id stanice -> index do vektoru stations.
     * @param lines     radky souboru s merenimi (po zpracovani se uvolni).
     */
    void run(std::vector<Station>& stations,
             const std::unordered_map<int, int>& idToIndex,
             std::vector<std::string>& lines);

private:
    bool parallel; // true = paralelni beh, false = seriovy
};

#endif // CORE_PROCESSOR_HPP
