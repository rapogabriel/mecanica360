/**
 * @file ServiceOrder.h
 * @brief Representa a ordem de serviço e controla orçamento, transições e histórico.
 */

#pragma once

#include "ComponentExport.h"
#include "HandleBody.h"

#include <optional>
#include <string>
#include <vector>

#include "OpeningData.h"
#include "Types.h"
#include "ValueClasses.h"

#include "Serializable.hpp"

namespace mecanica360 {

/**
 * @brief Representa uma Ordem de Serviço na oficina.
 * 
 * Esta classe gerencia os dados e as transições de estado de um serviço prestado, 
 * desde a sua abertura até a sua conclusão.
 * 
 * **Decisão sobre o ID:** 
 * A ordem nasce sem ID (`id() == 0`). O repositório é responsável por atribuir o 
 * identificador único chamando o método assignId() durante a inserção no banco de 
 * dados. Dessa forma, a garantia de unicidade (CT-01.2) fica a cargo da persistência.
 */
class M360_BUSINESS_API ServiceOrder: public ISerializable {
public:
    /**
     * @brief Constrói uma nova Ordem de Serviço.
     * 
     * A ordem é inicializada no estado `PendingBudget` (Aguardando Orçamento),
     * sem orçamento atrelado e com o histórico de transições vazio.
     * 
     * @param[in] data Estrutura de dados contendo as informações iniciais de abertura.
     * @param[in] mechanicId Identificador do mecânico responsável pela execução.
     */
    ServiceOrder(const OpeningData& data, int mechanicId);
    /// @name Forma canônica: cópias independentes. A origem movida se comporta como ordem vazia.
    /// @{
    ServiceOrder();
    ServiceOrder(const ServiceOrder&);
    ServiceOrder& operator=(const ServiceOrder&);
    ServiceOrder(ServiceOrder&&) noexcept;
    ServiceOrder& operator=(ServiceOrder&&) noexcept;
    ~ServiceOrder() override;
    /// @}
    /// @brief Obtém o identificador único da ordem.
    /// @return ID da ordem (retorna 0 se a ordem ainda não foi persistida).
    int id() const;

    /// @brief Obtém o identificador do cliente associado.
    /// @return ID do cliente.
    int clientId() const;

    /// @brief Obtém o identificador do mecânico responsável.
    /// @return ID do mecânico.
    int mechanicId() const;

    /// @brief Obtém os dados do veículo que passará pelo serviço.
    /// @return Referência constante para o objeto Vehicle.
    const Vehicle& vehicle() const;

    /// @brief Obtém o texto detalhando o diagnóstico inicial.
    /// @return String contendo o diagnóstico do problema.
    const std::string& diagnosis() const;

    /// @brief Obtém a lista de peças inicialmente estimadas para o reparo.
    /// @return Vetor de objetos NecessaryPart.
    const std::vector<NecessaryPart>& parts() const;

    /// @brief Obtém o valor estimado da mão de obra para a ordem.
    /// @return Valor bruto em formato decimal.
    double labor() const;

    /// @brief Obtém o prazo previsto para a conclusão do serviço.
    /// @return Prazo em dias corridos.
    int deadline() const;

    /// @brief Obtém o estado atual da ordem no fluxo da oficina.
    /// @return O valor do enum OrderStatus correspondente ao estado.
    OrderStatus state() const;

    /// @brief Obtém o orçamento fechado, se existir.
    /// @return Objeto std::optional contendo o Budget associado, ou vazio.
    std::optional<Budget> budget() const;

    /// @brief Obtém o histórico completo das transições de estado.
    /// @return Vetor de StatusHistory ordenado cronologicamente.
    const std::vector<StatusHistory>& history() const;

    /**
     * @brief Injeta o identificador único gerado pelo banco de dados.
     * 
     * @warning Este método deve ser invocado **exclusivamente pelo repositório** 
     * logo após a persistência da entidade (`insert()`).
     * 
     * @param[in] id O identificador numérico gerado.
     */
    void assignId(int id);

    /**
     * @brief Valida se a ordem pode avançar para o estado especificado.
     * 
     * @param[in] target O estado de destino que se deseja alcançar.
     * @return true Se a transição respeita a máquina de estados do negócio.
     * @return false Caso a transição seja inválida (ex: pular etapas).
     */
    bool canTransition(OrderStatus target) const;

    /**
     * @brief Efetua a mudança de estado da ordem e atualiza o histórico.
     * 
     * Além de alterar o atributo interno `state_`, este método automaticamente 
     * registra o evento em `history_`, salvando o instante da mudança e quem a executou.
     * 
     * @param[in] target O estado de destino da transição.
     * @param[in] responsibleId Identificador do funcionário que solicitou a mudança.
     * 
     * @pre O método `canTransition(target)` deve retornar `true`.
     */
    void transition(OrderStatus target, int responsibleId);

    /**
     * @brief Anexa um orçamento finalizado e aprovado à ordem.
     * 
     * @param[in] budget O objeto contendo os valores e condições aprovadas.
     */
    void attachBudget(const Budget& budget);

    /**
     * @brief Reconstitui uma ordem persistida sem reexecutar transições.
     * @details Destina-se a repositórios. Preserva orçamento, histórico e instantes
     * fornecidos pelo snapshot, inclusive para regras de abertura customizadas.
     * @param id Identificador persistido, estritamente positivo.
     * @param data Dados de abertura.
     * @param mechanicId Identificador do mecânico que abriu a ordem.
     * @param state Estado registrado no snapshot.
     * @param budget Orçamento registrado, se existir.
     * @param history Eventos na ordem em que foram persistidos.
     * @throws std::invalid_argument Se a identificação ou o estado forem inválidos.
     */
    static ServiceOrder fromSnapshot(int id, OpeningData data, int mechanicId,
                                     OrderStatus state, std::optional<Budget> budget,
                                     std::vector<StatusHistory> history);

    void serialize(std::ofstream& out) const override;
    void deserialize(std::ifstream& in) override;



private:
    struct Body;
    M360_LOCAL const Body& readBody() const;
    M360_LOCAL Body& writeBody();

    HandleBody<Body> body_;
};

}  // namespace mecanica360
