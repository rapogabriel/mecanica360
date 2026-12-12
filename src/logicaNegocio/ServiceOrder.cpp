/**
 * @file ServiceOrder.cpp
 * @brief Representa a ordem de serviço e controla orçamento, transições e histórico.
 */

#include "ServiceOrder.h"

#include <ctime>
#include <optional>
#include <stdexcept>
#include <utility>

namespace mecanica360 {

/// @brief Agrupa dados de abertura, estado, orçamento e eventos fora da representação pública.
struct ServiceOrder::Body {
    int id_ = 0;
    int mechanicId_ = 0;
    OpeningData data_;
    OrderStatus state_ = OrderStatus::PendingBudget;
    std::optional<Budget> budget_;
    std::vector<StatusHistory> history_;

    /// @brief Reserva os valores iniciais para uma ordem sem identificação persistida.
    Body() = default;
    /// @brief Associa os dados recebidos ao mecânico responsável pela abertura.
    Body(OpeningData data, int mechanicId) : mechanicId_(mechanicId), data_(std::move(data)) {}
};

/// @brief Deixa a alocação para a primeira escrita no handle vazio.
ServiceOrder::ServiceOrder() = default;
/// @brief Duplica o corpo, inclusive coleções, para permitir edições independentes.
ServiceOrder::ServiceOrder(const ServiceOrder&) = default;
/// @brief Substitui o corpo por cópia profunda via HandleBody.
ServiceOrder& ServiceOrder::operator=(const ServiceOrder&) = default;
/// @brief Transfere a propriedade do corpo sem copiar peças ou eventos.
ServiceOrder::ServiceOrder(ServiceOrder&&) noexcept = default;
/// @brief Entrega ao destino a propriedade do corpo movido.
ServiceOrder& ServiceOrder::operator=(ServiceOrder&&) noexcept = default;
/// @brief Destrói o handle onde a definição do corpo já está completa.
ServiceOrder::~ServiceOrder() = default;

/// @brief Usa valores iniciais imutáveis para consultas a uma ordem vazia ou movida.
const ServiceOrder::Body& ServiceOrder::readBody() const {
    static const Body empty;
    return body_ ? *body_ : empty;
}

/// @brief Aloca o corpo sob demanda, inclusive para reutilizar uma origem movida.
ServiceOrder::Body& ServiceOrder::writeBody() {
    if (!body_) body_ = HandleBody<Body>(std::in_place);
    return *body_;
}

/// @brief Reidrata o agregado sem registrar novas transições.
/// @throws std::invalid_argument Se o ID não for positivo ou o estado for desconhecido.
ServiceOrder ServiceOrder::fromSnapshot(int id, OpeningData data, int mechanicId,
                                        OrderStatus state, std::optional<Budget> budget,
                                        std::vector<StatusHistory> history) {
    if (id <= 0 ||
        (state != OrderStatus::PendingBudget && state != OrderStatus::PendingAcceptance &&
         state != OrderStatus::RejectedLackOfStock)) {
        throw std::invalid_argument("ServiceOrder::fromSnapshot: identificação ou estado inválido");
    }

    ServiceOrder order;
    order.body_ = HandleBody<Body>(std::in_place, std::move(data), mechanicId);
    auto& body = *order.body_;
    body.id_ = id;
    body.state_ = state;
    body.budget_ = std::move(budget);
    body.history_ = std::move(history);
    return order;
}

/**
 * @details Inicializa a ordem garantindo que o ciclo de vida comece estritamente
 * no estado `PendingBudget`. O uso de `std::nullopt` sinaliza a ausência explícita
 * de valores orçamentários nesta fase.
 */
ServiceOrder::ServiceOrder(const OpeningData& data, int mechanicId)
    : body_(std::in_place, data, mechanicId) {}

int ServiceOrder::id() const { return readBody().id_; }
int ServiceOrder::clientId() const { return readBody().data_.clientId; }
int ServiceOrder::mechanicId() const { return readBody().mechanicId_; }
const Vehicle& ServiceOrder::vehicle() const { return readBody().data_.vehicle; }
const std::string& ServiceOrder::diagnosis() const { return readBody().data_.diagnosis; }
const std::vector<NecessaryPart>& ServiceOrder::parts() const { return readBody().data_.parts; }
double ServiceOrder::labor() const { return readBody().data_.labor; }
int ServiceOrder::deadline() const { return readBody().data_.deadline; }
OrderStatus ServiceOrder::state() const { return readBody().state_; }
std::optional<Budget> ServiceOrder::budget() const { return readBody().budget_; }
const std::vector<StatusHistory>& ServiceOrder::history() const { return readBody().history_; }

/// @brief Vincula a chave fornecida pelo repositório sem gerar evento de estado.
void ServiceOrder::assignId(int id) { writeBody().id_ = id; }

/**
 * @details Verifica as regras da máquina de estados do sistema.
 * Atualmente, uma ordem recém-aberta (`PendingBudget`) só possui duas saídas válidas:
 * 1. Avançar para `PendingAcceptance` (Orçamento montado e aguardando aprovação do cliente).
 * 2. Ser abortada precocemente como `RejectedLackOfStock` (Falta de peças no estoque).
 */
bool ServiceOrder::canTransition(OrderStatus target) const {
    return readBody().state_ == OrderStatus::PendingBudget &&
           (target == OrderStatus::PendingAcceptance ||
            target == OrderStatus::RejectedLackOfStock);
}

/**
 * @details O timestamp é capturado no instante exato da execução.
 *
 * @throws std::logic_error Se a transição solicitada quebrar o fluxo definido em `canTransition()`.
 */
void ServiceOrder::transition(OrderStatus target, int responsibleId) {
    if (!canTransition(target)) {
        throw std::logic_error("ServiceOrder::transition: transicao nao permitida");
    }
    auto& body = writeBody();
    body.history_.emplace_back(body.state_, target, responsibleId, std::time(nullptr));
    body.state_ = target;
}

/**
 * @details Valida a integridade do ciclo de vida: um orçamento financeiro só pode
 * ser anexado se a ordem estiver ativamente na fase de orçamentação.
 *
 * @throws std::logic_error Se o estado atual for diferente de `PendingBudget`.
 */
void ServiceOrder::attachBudget(const Budget& budget) {
    if (readBody().state_ != OrderStatus::PendingBudget) {
        throw std::logic_error("ServiceOrder::attachBudget: OS fora de PendingBudget");
    }
    writeBody().budget_ = budget;
}

/// @brief Grava os campos em ordem fixa, incluindo tamanhos das coleções e presença de orçamento.
void ServiceOrder::serialize(std::ofstream& out) const {
    using namespace serialization_utils;

    const auto& body = readBody();
    writePrimitive(out, body.id_);
    writePrimitive(out, body.data_.clientId);
    writePrimitive(out, body.mechanicId_);

    body.data_.vehicle.serialize(out);

    writeString(out, body.data_.diagnosis);

    // Serializando vetor de peças
    size_t partsCount = body.data_.parts.size();
    writePrimitive(out, partsCount);
    for (const auto& part : body.data_.parts) {
        part.serialize(out);
    }

    writePrimitive(out, body.data_.labor);
    writePrimitive(out, body.data_.deadline);
    writePrimitive(out, body.state_);

    // Serializando std::optional<Budget>
    bool hasBudget = body.budget_.has_value();
    writePrimitive(out, hasBudget);
    if (hasBudget) {
        body.budget_->serialize(out);
    }

    // Serializando vetor de histórico
    size_t historyCount = body.history_.size();
    writePrimitive(out, historyCount);
    for (const auto& hist : body.history_) {
        hist.serialize(out);
    }
}

/// @brief Reconstrói o corpo a partir do formato binário de serialize e substitui o histórico anterior.
/// @pre O fluxo contém uma ordem no formato esperado.
void ServiceOrder::deserialize(std::ifstream& in) {
    using namespace serialization_utils;
    auto& body = writeBody();

    readPrimitive(in, body.id_);
    readPrimitive(in, body.data_.clientId);
    readPrimitive(in, body.mechanicId_);

    body.data_.vehicle.deserialize(in);

    readString(in, body.data_.diagnosis);

    // Desserializando vetor de peças
    size_t partsCount = 0;
    readPrimitive(in, partsCount);

    body.data_.parts.resize(partsCount);
    for (size_t i = 0; i < partsCount; ++i) {
        body.data_.parts[i].deserialize(in);
    }

    readPrimitive(in, body.data_.labor);
    readPrimitive(in, body.data_.deadline);
    readPrimitive(in, body.state_);

    // Desserializando std::optional<Budget>
    bool hasBudget = false;
    readPrimitive(in, hasBudget);
    if (hasBudget) {
        Budget b;
        b.deserialize(in);
        body.budget_ = b;
    } else {
        body.budget_ = std::nullopt;
    }

    // Desserializando vetor de histórico
    size_t historyCount = 0;
    readPrimitive(in, historyCount);
    body.history_.clear();
    for (size_t i = 0; i < historyCount; ++i) {
        StatusHistory hist;
        hist.deserialize(in);
        body.history_.push_back(hist);
    }
}

}  // namespace mecanica360
