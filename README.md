# Motor de Ordens

![CI](https://github.com/Alenaldo/motor-ordens/actions/workflows/ci.yml/badge.svg)
![C++](https://img.shields.io/badge/C%2B%2B-20-blue)
![CMake](https://img.shields.io/badge/build-CMake-informational)

Livro de ofertas com motor de casamento de ordens em **C++20**, no estilo usado em bolsas de valores: ordens de compra e venda entram, e o motor fecha os negócios por prioridade de **preço e tempo**.

Processa cerca de **4,6 milhões de ordens por segundo** em um notebook (1 milhão de ordens aleatórias em ~215 ms, build Release).

## Regras de casamento

1. Uma compra casa com a venda de **menor preço**. Uma venda casa com a compra de **maior preço**.
2. No mesmo preço, a ordem **mais antiga** é atendida primeiro (fila FIFO).
3. O negócio sai pelo **preço da ordem que já estava no livro**.
4. O que sobra de uma ordem nova fica no livro esperando contraparte.
5. Ordens abertas podem ser **canceladas** pelo id.
6. **Ordem a mercado** negocia pelos melhores preços disponíveis até completar a quantidade. O que sobrar é cancelado, porque ela não tem preço para ficar no livro.

```cpp
motor::LivroOfertas livro;
livro.enviar({1, motor::Lado::Venda, 1000, 10});   // vende 10 a R$ 10,00
livro.enviar({2, motor::Lado::Venda, 1010, 10});   // vende 10 a R$ 10,10

auto negocios = livro.enviar({3, motor::Lado::Compra, 1010, 15});
// negocios = { {compra 3, venda 1, R$ 10,00, 10}, {compra 3, venda 2, R$ 10,10, 5} }
```

## Decisões de projeto

| Decisão | Por quê |
|---|---|
| Preço em centavos (`int64_t`) | Sem erro de arredondamento de `double` |
| `std::map` por lado do livro | Melhor preço sempre em `begin()`, com níveis ordenados |
| `std::list` por nível de preço | Fila FIFO em que cancelar não move as outras ordens |
| Índice `unordered_map` por id | Cancelamento em O(1) depois de achar o nível |
| Biblioteca separada do executável | O motor é testado e medido sem depender da linha de comando |

## Qualidade

- **Testes unitários** para cada regra de casamento, cancelamento e validação de entrada.
- **Teste de propriedade**: 100 mil ordens aleatórias conferindo que a quantidade é conservada e que o livro nunca fica cruzado (melhor compra sempre abaixo da melhor venda).
- Compila com `-Wall -Wextra -Wpedantic -Werror` no **GCC e no Clang**.
- CI roda os testes também com **AddressSanitizer e UndefinedBehaviorSanitizer**.
- Sem dependências externas. Os testes usam um mini framework de 90 linhas em [`tests/teste.hpp`](tests/teste.hpp).

## Como compilar

Requisitos: CMake 3.20+ e um compilador com C++20 (GCC 11+ ou Clang 14+).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/bench_livro_ofertas 1000000
```

Com sanitizers:

```bash
cmake -S . -B build-san -DCMAKE_BUILD_TYPE=Debug -DMOTOR_SANITIZERS=ON
cmake --build build-san && ctest --test-dir build-san
```

## Estrutura

```
include/motor/   ordem.hpp, livro_ofertas.hpp   (API pública)
src/             livro_ofertas.cpp              (casamento e cancelamento)
tests/           testes unitários e mini framework
bench/           medição de vazão
```

## Licença

MIT
