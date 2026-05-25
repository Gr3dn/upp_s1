#ifndef CORE_PARALLEL_HPP
#define CORE_PARALLEL_HPP

// Soubor: pomucka pro paralelni beh nad rozsahem indexu pomoci std::thread.
// Rozsah [0, count) se rozdeli na souvisle bloky, kazdy blok zpracuje jedno vlakno.

#include <cstddef>
#include <exception>
#include <functional>
#include <thread>
#include <vector>

/**
 * Zvoli pocet pracovnich vlaken pro dany pocet polozek.
 *
 * V seriovem rezimu vraci vzdy 1. V paralelnim se ridi poctem logickych jader
 * (hardware_concurrency), ale nikdy nevrati vic vlaken, nez je polozek - jinak
 * by zbytecna vlakna nemela co delat.
 *
 * @param parallel true pro paralelni rezim, false pro seriovy.
 * @param items    pocet polozek, ktere se budou zpracovavat.
 * @return pocet vlaken (vzdy >= 1).
 */
inline unsigned chosenThreadCount(bool parallel, std::size_t items) {
    if (!parallel || items == 0) {
        return 1;
    }
    unsigned hw = std::thread::hardware_concurrency();
    if (hw == 0) {
        hw = 2; // kdyz se pocet jader nepodari zjistit, zvolime rozumne minimum
    }
    if (static_cast<std::size_t>(hw) > items) {
        hw = static_cast<unsigned>(items);
    }
    return hw == 0 ? 1 : hw;
}

/**
 * Rozdeli rozsah [0, count) na 'workers' souvislych bloku a spusti telo
 * v kazdem vlakne. Pri jednom vlakne se vse provede primo, bez vytvareni
 * threadu. Funkce se vraci az po dokonceni vsech vlaken (join).
 *
 * Pokud nektere vlakno vyhodi vyjimku, je zachycena a po spojeni vsech vlaken
 * znovu vyhozena v hlavnim vlakne. Diky tomu chyba (napr. nedostatek pameti)
 * neshodi cely program pres std::terminate, ale da se zpracovat u volajiciho.
 *
 * @param workers pocet pracovnich vlaken (z chosenThreadCount).
 * @param count   celkovy pocet polozek (horni mez rozsahu).
 * @param body    telo: dostane cislo vlakna a hranice sveho bloku [lo, hi).
 */
inline void runParallelN(
    unsigned workers,
    std::size_t count,
    const std::function<void(unsigned, std::size_t, std::size_t)>& body) {

    if (count == 0) {
        return;
    }
    if (workers <= 1) {
        body(0, 0, count); // seriova cesta - bez vlaken
        return;
    }

    std::vector<std::thread> pool;
    pool.reserve(workers);

    // Kazde vlakno si ulozi pripadnou vyjimku do sveho slotu; po join je
    // prvni nalezena chyba znovu vyhozena (vlakna samotna nesmi vyjimku pustit).
    std::vector<std::exception_ptr> errors(workers, nullptr);

    const std::size_t block = count / workers;
    for (unsigned t = 0; t < workers; ++t) {
        const std::size_t lo = static_cast<std::size_t>(t) * block;
        const std::size_t hi = (t == workers - 1) ? count : lo + block;
        pool.emplace_back([&body, &errors, t, lo, hi]() {
            try {
                body(t, lo, hi);
            } catch (...) {
                errors[t] = std::current_exception();
            }
        });
    }

    for (auto& th : pool) {
        th.join();
    }

    for (const auto& err : errors) {
        if (err) {
            std::rethrow_exception(err);
        }
    }
}

#endif // CORE_PARALLEL_HPP
