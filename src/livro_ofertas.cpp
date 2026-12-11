#include "motor/livro_ofertas.hpp"

#include <algorithm>
#include <string>

namespace motor {

namespace {

bool cruza(const Ordem& entrada, Preco precoNoLivro) {
    if (entrada.tipo == Tipo::Mercado) return true;
    return entrada.lado == Lado::Compra ? entrada.preco >= precoNoLivro
                                        : entrada.preco <= precoNoLivro;
}

}  // namespace

std::vector<Negocio> LivroOfertas::enviar(const Ordem& ordem) {
    if (ordem.quantidade <= 0) {
        throw OrdemInvalida("quantidade deve ser positiva");
    }
    if (ordem.tipo == Tipo::Limitada && ordem.preco <= 0) {
        throw OrdemInvalida("preço deve ser positivo");
    }
    if (indice_.contains(ordem.id)) {
        throw OrdemInvalida("id já está no livro: " + std::to_string(ordem.id));
    }

    std::vector<Negocio> negocios;
    Ordem restante = ordem;

    if (restante.lado == Lado::Compra) {
        casar(restante, vendas_, negocios);
    } else {
        casar(restante, compras_, negocios);
    }

    // Ordem a mercado nunca descansa no livro: não tem preço para ocupar um nível.
    if (restante.quantidade > 0 && restante.tipo == Tipo::Limitada) {
        if (restante.lado == Lado::Compra) {
            guardar(restante, compras_);
        } else {
            guardar(restante, vendas_);
        }
    }
    return negocios;
}

template <typename LadoContrario>
void LivroOfertas::casar(Ordem& entrada, LadoContrario& contrario, std::vector<Negocio>& negocios) {
    while (entrada.quantidade > 0 && !contrario.empty()) {
        auto nivel = contrario.begin();
        if (!cruza(entrada, nivel->first)) break;

        Fila& fila = nivel->second;
        while (entrada.quantidade > 0 && !fila.empty()) {
            Ordem& noLivro = fila.front();
            const Quantidade qtd = std::min(entrada.quantidade, noLivro.quantidade);

            const bool entradaCompra = entrada.lado == Lado::Compra;
            negocios.push_back(Negocio{
                .idCompra = entradaCompra ? entrada.id : noLivro.id,
                .idVenda = entradaCompra ? noLivro.id : entrada.id,
                .preco = nivel->first,
                .quantidade = qtd,
            });

            entrada.quantidade -= qtd;
            noLivro.quantidade -= qtd;
            if (noLivro.quantidade == 0) {
                indice_.erase(noLivro.id);
                fila.pop_front();
            }
        }
        if (fila.empty()) contrario.erase(nivel);
    }
}

template <typename MesmoLado>
void LivroOfertas::guardar(const Ordem& ordem, MesmoLado& lado) {
    Fila& fila = lado[ordem.preco];
    fila.push_back(ordem);
    indice_.emplace(ordem.id, Posicao{ordem.lado, ordem.preco, std::prev(fila.end())});
}

bool LivroOfertas::cancelar(IdOrdem id) {
    const auto it = indice_.find(id);
    if (it == indice_.end()) return false;

    const Posicao pos = it->second;
    auto remover = [&](auto& lado) {
        auto nivel = lado.find(pos.preco);
        nivel->second.erase(pos.iterador);
        if (nivel->second.empty()) lado.erase(nivel);
    };
    if (pos.lado == Lado::Compra) {
        remover(compras_);
    } else {
        remover(vendas_);
    }
    indice_.erase(it);
    return true;
}

std::optional<Preco> LivroOfertas::melhorCompra() const {
    if (compras_.empty()) return std::nullopt;
    return compras_.begin()->first;
}

std::optional<Preco> LivroOfertas::melhorVenda() const {
    if (vendas_.empty()) return std::nullopt;
    return vendas_.begin()->first;
}

Quantidade LivroOfertas::quantidadeNoPreco(Lado lado, Preco preco) const {
    auto somar = [preco](const auto& ladoDoLivro) {
        const auto nivel = ladoDoLivro.find(preco);
        if (nivel == ladoDoLivro.end()) return Quantidade{0};
        Quantidade total = 0;
        for (const Ordem& o : nivel->second) total += o.quantidade;
        return total;
    };
    return lado == Lado::Compra ? somar(compras_) : somar(vendas_);
}

}  // namespace motor
