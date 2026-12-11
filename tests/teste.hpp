#pragma once

// Mini framework de testes unitários: registra cada TESTE e conta as falhas.
// Sem dependências externas, para o projeto compilar em qualquer máquina com CMake.

#include <exception>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

namespace teste {

struct Caso {
    std::string nome;
    std::function<void()> corpo;
};

inline std::vector<Caso>& casos() {
    static std::vector<Caso> lista;
    return lista;
}

inline int& falhasDoCaso() {
    static int falhas = 0;
    return falhas;
}

struct Registro {
    Registro(const char* nome, std::function<void()> corpo) { casos().push_back({nome, std::move(corpo)}); }
};

inline void falhar(const char* arquivo, int linha, const std::string& mensagem) {
    ++falhasDoCaso();
    std::cerr << "    " << arquivo << ":" << linha << ": " << mensagem << "\n";
}

inline int rodarTodos() {
    int casosComFalha = 0;
    for (const Caso& caso : casos()) {
        falhasDoCaso() = 0;
        try {
            caso.corpo();
        } catch (const std::exception& e) {
            falhar(__FILE__, __LINE__, std::string("exceção inesperada: ") + e.what());
        }
        const bool ok = falhasDoCaso() == 0;
        std::cout << (ok ? "[ OK ] " : "[FALHOU] ") << caso.nome << "\n";
        if (!ok) ++casosComFalha;
    }
    std::cout << "\n" << casos().size() - casosComFalha << " de " << casos().size() << " testes passaram\n";
    return casosComFalha == 0 ? 0 : 1;
}

}  // namespace teste

#define TESTE_CONCAT2(a, b) a##b
#define TESTE_CONCAT(a, b) TESTE_CONCAT2(a, b)

#define TESTE(nome)                                                                  \
    static void TESTE_CONCAT(teste_, __LINE__)();                                    \
    static const teste::Registro TESTE_CONCAT(registro_, __LINE__){nome,             \
                                                                   TESTE_CONCAT(teste_, __LINE__)}; \
    static void TESTE_CONCAT(teste_, __LINE__)()

#define VERIFICA(expr)                                                     \
    do {                                                                   \
        if (!(expr)) teste::falhar(__FILE__, __LINE__, "falhou: " #expr); \
    } while (0)

#define VERIFICA_IGUAL(a, b)                                                                      \
    do {                                                                                          \
        const auto valorA_ = (a);                                                                 \
        const auto valorB_ = (b);                                                                 \
        if (!(valorA_ == valorB_)) teste::falhar(__FILE__, __LINE__, "falhou: " #a " == " #b); \
    } while (0)

#define VERIFICA_LANCA(expr, Tipo)                                                        \
    do {                                                                                  \
        bool lancou_ = false;                                                             \
        try {                                                                             \
            (void)(expr);                                                                 \
        } catch (const Tipo&) {                                                           \
            lancou_ = true;                                                               \
        }                                                                                 \
        if (!lancou_) teste::falhar(__FILE__, __LINE__, "não lançou " #Tipo ": " #expr); \
    } while (0)
