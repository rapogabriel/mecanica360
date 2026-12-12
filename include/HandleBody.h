/**
 * @file HandleBody.h
 * @brief Implementa propriedade exclusiva, cópia profunda e transferência de um corpo privado.
 */

#pragma once

#include <memory>
#include <utility>

namespace mecanica360 {

/**
 * @brief Handle proprietário com cópia profunda do corpo.
 * @details Uma movimentação esvazia a origem. Atribuição por cópia constrói
 * o corpo substituto antes de liberar o atual. Declare os membros especiais
 * da classe que o contém fora do cabeçalho se o corpo estiver incompleto.
 * @tparam Body Tipo do corpo, copiável quando o handle for copiado.
 */
template<class Body>
class HandleBody {
public:
    /// Constrói um handle vazio.
    HandleBody() noexcept = default;
    /// Constrói o corpo com os argumentos fornecidos.
    template<class... Args>
    explicit HandleBody(std::in_place_t, Args&&... args)
        : body_(std::make_unique<Body>(std::forward<Args>(args)...)) {}

    /// Copia o corpo, se presente.
    HandleBody(const HandleBody& other)
        : body_(other ? std::make_unique<Body>(*other.body_) : nullptr) {}
    /// Substitui o corpo somente após terminar a cópia.
    HandleBody& operator=(const HandleBody& other) {
        if (this != &other) {
            HandleBody copy(other);
            body_.swap(copy.body_);
        }
        return *this;
    }
    /// Transfere a posse do corpo.
    HandleBody(HandleBody&&) noexcept = default;
    /// Transfere a posse e preserva a autoatribuição.
    HandleBody& operator=(HandleBody&& other) noexcept {
        if (this != &other) body_ = std::move(other.body_);
        return *this;
    }
    /// Verifica se existe corpo associado.
    explicit operator bool() const noexcept { return static_cast<bool>(body_); }
    /// Obtém referência ao corpo existente.
    Body& operator*() noexcept { return *body_; }
    /// Obtém referência constante ao corpo existente.
    const Body& operator*() const noexcept { return *body_; }
    /// Acessa o corpo existente.
    Body* operator->() noexcept { return body_.get(); }
    /// Acessa o corpo existente como constante.
    const Body* operator->() const noexcept { return body_.get(); }

private:
    std::unique_ptr<Body> body_;
};

} // namespace mecanica360
