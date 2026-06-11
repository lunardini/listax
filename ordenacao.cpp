#include <iostream>
#include <iomanip>
#include <vector>
#include <random>
#include <chrono>
#include <cmath>
#include <fstream>
#include <string>
#include <functional>

using Clock = std::chrono::steady_clock;
constexpr double LIMITE_SEGUNDOS = 300.0;   
const std::vector<int> TAMANHOS = {1000, 10000, 100000};
constexpr int EXECUCOES = 3;
constexpr unsigned SEMENTE = 42;             


struct TempoExcedido {};



long long bubbleSort(std::vector<int>& a, Clock::time_point deadline) {
    long long trocas = 0;
    int n = (int)a.size();
    for (int i = 0; i < n - 1; ++i) {
        if (Clock::now() > deadline) throw TempoExcedido{};   // checagem por passada
        bool trocou = false;
        for (int j = 0; j < n - 1 - i; ++j) {
            if (a[j] > a[j + 1]) {
                std::swap(a[j], a[j + 1]);
                ++trocas;
                trocou = true;
            }
        }
        if (!trocou) break;
    }
    return trocas;
}


long long quickSort(std::vector<int>& a, Clock::time_point deadline) {
    long long trocas = 0;

    std::function<void(int,int)> qs = [&](int lo, int hi) {
        while (lo < hi) {
            if (Clock::now() > deadline) throw TempoExcedido{};
            int mid = lo + (hi - lo) / 2;

            if (a[mid] < a[lo]) { std::swap(a[mid], a[lo]); ++trocas; }
            if (a[hi]  < a[lo]) { std::swap(a[hi],  a[lo]); ++trocas; }
            if (a[hi]  < a[mid]){ std::swap(a[hi],  a[mid]);++trocas; }
            int pivot = a[mid];
            std::swap(a[mid], a[hi]); ++trocas;     
            int i = lo;
            for (int j = lo; j < hi; ++j) {
                if (a[j] < pivot) { std::swap(a[i], a[j]); ++trocas; ++i; }
            }
            std::swap(a[i], a[hi]); ++trocas;        

            if (i - lo < hi - i) { qs(lo, i - 1); lo = i + 1; }
            else                 { qs(i + 1, hi); hi = i - 1; }
        }
    };
    qs(0, (int)a.size() - 1);
    return trocas;
}


long long mergeSort(std::vector<int>& a, Clock::time_point deadline) {
    long long mov = 0;
    int n = (int)a.size();
    std::vector<int> buffer(n);
    std::function<void(int,int)> ms = [&](int lo, int hi) {
        if (lo >= hi) return;
        if (Clock::now() > deadline) throw TempoExcedido{};
        int mid = lo + (hi - lo) / 2;
        ms(lo, mid);
        ms(mid + 1, hi);

        int i = lo, j = mid + 1, k = lo;
        while (i <= mid && j <= hi) {
            if (a[i] <= a[j]) buffer[k++] = a[i++];
            else              buffer[k++] = a[j++];
            ++mov;
        }
        while (i <= mid) { buffer[k++] = a[i++]; ++mov; }
        while (j <= hi)  { buffer[k++] = a[j++]; ++mov; }
        for (int x = lo; x <= hi; ++x) { a[x] = buffer[x]; ++mov; }
    };
    ms(0, n - 1);
    return mov;
}

struct Algoritmo {
    std::string nome;
    std::string complexidade;
    std::function<long long(std::vector<int>&, Clock::time_point)> func;
};

int main() {
    std::vector<Algoritmo> algoritmos = {
        {"Bubble Sort", "O(n^2)",     bubbleSort},
        {"Quick Sort",  "O(n log n)", quickSort},
        {"Merge Sort",  "O(n log n)", mergeSort},
    };

    std::mt19937 gerador(SEMENTE);
    std::uniform_int_distribution<int> dist(0, 1000000);

    std::ofstream csv("resultados.csv");
    csv << "Algoritmo,Complexidade (caso medio),Tamanho,"
           "Exec1(s),Exec2(s),Exec3(s),Media(s),DesvioPadrao(s),"
           "Trocas/Movimentacoes\n";

    std::cout << std::fixed;

    for (int tamanho : TAMANHOS) {

        std::vector<int> original(tamanho);
        for (int& x : original) x = dist(gerador);

        std::cout << "\n=== Tamanho do vetor: " << tamanho << " elementos ===\n";
        std::cout << std::left << std::setw(13) << "Algoritmo"
                  << std::right << std::setw(8)  << "Tam"
                  << std::setw(12) << "Exec1" << std::setw(12) << "Exec2"
                  << std::setw(12) << "Exec3" << std::setw(12) << "Media"
                  << std::setw(12) << "Desvio" << std::setw(18) << "Trocas/Mov\n";

        for (auto& alg : algoritmos) {
            double tempos[EXECUCOES];
            long long trocas = 0;
            bool concluiu = true;

            for (int r = 0; r < EXECUCOES; ++r) {
                std::vector<int> v = original;                 
                auto deadline = Clock::now() +
                    std::chrono::duration_cast<Clock::duration>(
                        std::chrono::duration<double>(LIMITE_SEGUNDOS));
                auto t0 = Clock::now();
                try {
                    trocas = alg.func(v, deadline);
                } catch (TempoExcedido&) {
                    concluiu = false;
                    break;
                }
                auto t1 = Clock::now();
                tempos[r] = std::chrono::duration<double>(t1 - t0).count();
               
                for (int i = 1; i < tamanho; ++i)
                    if (v[i] < v[i - 1]) {
                        std::cerr << "ERRO: " << alg.nome << " nao ordenou!\n";
                        return 1;
                    }
            }

            if (concluiu) {
                double soma = tempos[0] + tempos[1] + tempos[2];
                double media = soma / EXECUCOES;
                double var = 0;
                for (int r = 0; r < EXECUCOES; ++r)
                    var += (tempos[r] - media) * (tempos[r] - media);
                double desvio = std::sqrt(var / (EXECUCOES - 1)); 
                std::cout << std::left << std::setw(13) << alg.nome
                          << std::right << std::setw(8) << tamanho
                          << std::setprecision(6)
                          << std::setw(12) << tempos[0] << std::setw(12) << tempos[1]
                          << std::setw(12) << tempos[2] << std::setw(12) << media
                          << std::setw(12) << desvio << std::setw(18) << trocas << "\n";
                csv << alg.nome << "," << alg.complexidade << "," << tamanho << ","
                    << std::setprecision(6)
                    << tempos[0] << "," << tempos[1] << "," << tempos[2] << ","
                    << media << "," << desvio << "," << trocas << "\n";
            } else {
                std::cout << std::left << std::setw(13) << alg.nome
                          << std::right << std::setw(8) << tamanho
                          << std::setw(12) << "N/C" << std::setw(12) << "N/C"
                          << std::setw(12) << "N/C" << std::setw(12) << "N/C"
                          << std::setw(12) << "N/C" << std::setw(18) << "N/C(>5min)\n";
                csv << alg.nome << "," << alg.complexidade << "," << tamanho
                    << ",N/C,N/C,N/C,N/C,N/C,N/C (>5 min)\n";
            }
        }
    }

    csv.close();
    std::cout << "\nResultados gravados em 'resultados.csv'.\n";
    return 0;
}
