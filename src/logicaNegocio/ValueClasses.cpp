/**
 * @file ValueClasses.cpp
 * @brief Implementação das classes de valor do domínio (`User`, `Vehicle`,
 *        `NecessaryPart`, `Budget` e `StatusHistory`).
 */

#include "ValueClasses.h"

#include <utility>

namespace mecanica360 {

// ---- User ------------------------------------------------------------------

/// @brief Conserva a identidade e o perfil usados para decidir autoria e acesso.
User::User(int id, std::string name, Role role)
    : id_(id), name_(std::move(name)), role_(role) {}

int User::id() const { return id_; }
const std::string& User::name() const { return name_; }
Role User::role() const { return role_; }

// ---- Vehicle ---------------------------------------------------------------

/// @brief Agrupa placa, modelo e ano como valor da abertura.
Vehicle::Vehicle(std::string plate, std::string model, int year)
    : plate_(std::move(plate)), model_(std::move(model)), year_(year) {}

const std::string& Vehicle::plate() const { return plate_; }
const std::string& Vehicle::model() const { return model_; }
int Vehicle::year() const { return year_; }

/// @brief Grava em sequência placa, modelo e ano.
void Vehicle::serialize(std::ofstream& out) const {
    using namespace serialization_utils;
    writeString(out, plate_);
    writeString(out, model_);
    writePrimitive(out, year_);
}

/// @brief Recupera placa, modelo e ano na ordem do formato binário.
void Vehicle::deserialize(std::ifstream& in) {
    using namespace serialization_utils;
    readString(in, plate_);
    readString(in, model_);
    readPrimitive(in, year_);
}

// ---- NecessaryPart ---------------------------------------------------------

/// @brief Associa descrição e quantidade para validação posterior na abertura.
NecessaryPart::NecessaryPart(std::string description, int quantity)
    : description_(std::move(description)), quantity_(quantity) {}

const std::string& NecessaryPart::description() const { return description_; }
int NecessaryPart::quantity() const { return quantity_; }

/// @brief Grava em sequência descrição e quantidade.
void NecessaryPart::serialize(std::ofstream& out) const {
    using namespace serialization_utils;
    writeString(out, description_);
    writePrimitive(out, quantity_);
}

/// @brief Recupera descrição e quantidade na ordem do formato binário.
void NecessaryPart::deserialize(std::ifstream& in) {
    using namespace serialization_utils;
    readString(in, description_);
    readPrimitive(in, quantity_);
}

// ---- Budget ----------------------------------------------------------------

/// @brief Mantém custos separados e prazo para validação antes do envio.
Budget::Budget(double partsValue, double laborValue, int deadline)
    : partsValue_(partsValue), laborValue_(laborValue), deadline_(deadline) {}

double Budget::partsValue() const { return partsValue_; }
double Budget::laborValue() const { return laborValue_; }
int Budget::deadline() const { return deadline_; }
/// @brief Soma peças e mão de obra sem aplicar arredondamento de apresentação.
double Budget::total() const { return partsValue_ + laborValue_; }

/// @brief Grava em sequência peças, mão de obra e prazo.
void Budget::serialize(std::ofstream& out) const {
    using namespace serialization_utils;
    writePrimitive(out, partsValue_);
    writePrimitive(out, laborValue_);
    writePrimitive(out, deadline_);
}

/// @brief Recupera peças, mão de obra e prazo na ordem do formato binário.
void Budget::deserialize(std::ifstream& in) {
    using namespace serialization_utils;
    readPrimitive(in, partsValue_);
    readPrimitive(in, laborValue_);
    readPrimitive(in, deadline_);
}

// ---- StatusHistory ---------------------------------------------------------

/// @brief Preserva os dois estados, o responsável e o instante de uma transição.
StatusHistory::StatusHistory(OrderStatus previousState, OrderStatus newState,
                             int responsibleId, std::time_t instant)
    : previousState_(previousState),
      newState_(newState),
      responsibleId_(responsibleId),
      instant_(instant) {}

OrderStatus StatusHistory::previousState() const { return previousState_; }
OrderStatus StatusHistory::newState() const { return newState_; }
int StatusHistory::responsibleId() const { return responsibleId_; }
std::time_t StatusHistory::instant() const { return instant_; }

/// @brief Grava em sequência estados, responsável e instante.
void StatusHistory::serialize(std::ofstream& out) const {
    using namespace serialization_utils;
    writePrimitive(out, previousState_);
    writePrimitive(out, newState_);
    writePrimitive(out, responsibleId_);
    writePrimitive(out, instant_);
}

/// @brief Recupera estados, responsável e instante na ordem do formato binário.
void StatusHistory::deserialize(std::ifstream& in) {
    using namespace serialization_utils;
    readPrimitive(in, previousState_);
    readPrimitive(in, newState_);
    readPrimitive(in, responsibleId_);
    readPrimitive(in, instant_);
}

}  // namespace mecanica360
