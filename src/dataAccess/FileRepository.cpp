/**
 * @file FileRepository.cpp
 * @brief Implementação da persistência em arquivos binários e índice primário para ordens de serviço.
 */

#include "FileRepository.hpp"
#include "FileWriteLock.h"
#include <fstream>
#include <filesystem>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>
#include <algorithm>
#include <functional>

namespace mecanica360 {

    static size_t batchSize = 20;

    FileRepository::FileRepository(const std::string& dataPath, const std::string& indexPath)
        : dataPath_(std::filesystem::weakly_canonical(dataPath).string()),
          indexPath_(std::filesystem::weakly_canonical(indexPath).string()) {}

    namespace {

    namespace fs = std::filesystem;
    using Index = std::vector<FileRepository::IndexTuple>;

    Index readIndex(const fs::path& path) {
        if (!fs::exists(fs::symlink_status(path))) return {};
        if (!fs::is_regular_file(path)) throw std::runtime_error("Índice binário inválido");
        const auto size = fs::file_size(path);
        if (size % sizeof(FileRepository::IndexTuple) != 0 ||
            size > static_cast<std::uintmax_t>(std::numeric_limits<std::streamsize>::max())) {
            throw std::runtime_error("Índice binário truncado ou muito grande");
        }
        Index entries(size / sizeof(FileRepository::IndexTuple));
        std::ifstream input;
        input.exceptions(std::ios::failbit | std::ios::badbit);
        input.open(path, std::ios::binary);
        if (size != 0) {
            input.read(reinterpret_cast<char*>(entries.data()), static_cast<std::streamsize>(size));
        }
        return entries;
    }

    int nextId(const Index& index) {
        if (index.size() >= std::numeric_limits<int>::max()) {
            throw std::overflow_error("Limite de identificadores do arquivo");
        }
        return static_cast<int>(index.size()) + 1;
    }

    class StagedIndex {
    public:
        explicit StagedIndex(const fs::path& index) {
            std::random_device random;
            for (int attempt = 0; attempt < 16; ++attempt) {
                auto candidate = index;
                candidate += ".txn-" + std::to_string(random());
                if (fs::create_directory(candidate)) {
                    directory_.swap(candidate);
                    return;
                }
            }
            throw std::runtime_error("Não foi possível preparar o índice temporário");
        }

        ~StagedIndex() {
            std::error_code error;
            fs::remove_all(directory_, error);
        }

        fs::path path() const { return directory_ / "index"; }

    private:
        fs::path directory_;
    };

    void publish(const fs::path& data, const fs::path& indexPath, Index index,
                 const ServiceOrder& order, bool inserting) {
        const bool hadData = fs::exists(data);
        if ((hadData && !fs::is_regular_file(data)) || (!hadData && !index.empty())) {
            throw std::runtime_error("Arquivo de dados binário inválido");
        }
        const auto originalSize = hadData ? fs::file_size(data) : 0;
        if (originalSize != 0 && index.empty()) {
            throw std::runtime_error("Arquivo de dados existente sem índice recuperável");
        }
        if (originalSize > std::numeric_limits<long long>::max()) {
            throw std::overflow_error("Arquivo de dados binário muito grande");
        }
        const FileRepository::IndexTuple entry{order.id(), static_cast<long long>(originalSize)};
        if (inserting) {
            index.push_back(entry);
        } else {
            const auto old = std::find_if(index.begin(), index.end(),
                [&](const auto& row) { return row.id == order.id(); });
            if (old == index.end()) throw std::out_of_range("Ordem binária inexistente");
            *old = entry;
        }

        StagedIndex staged(indexPath);
        const auto stagedPath = staged.path();
        std::ofstream output;
        output.exceptions(std::ios::failbit | std::ios::badbit);
        output.open(stagedPath, std::ios::binary);
        output.write(reinterpret_cast<const char*>(index.data()),
                     static_cast<std::streamsize>(index.size() * sizeof(entry)));
        output.close();
        try {
            std::ofstream records;
            records.exceptions(std::ios::failbit | std::ios::badbit);
            records.open(data, std::ios::binary | std::ios::app);
            order.serialize(records);
            records.close();
            fs::rename(stagedPath, indexPath);
        } catch (...) {
            if (hadData && fs::file_size(data) != originalSize) fs::resize_file(data, originalSize);
            if (!hadData) fs::remove(data);
            throw;
        }
    }

    }  // namespace

    int FileRepository::creatNextId() const { return nextId(readIndex(indexPath_)); }

    int FileRepository::insert(ServiceOrder order) {
        const FileWriteLock lock(indexPath_);
        auto index = readIndex(indexPath_);
        order.assignId(nextId(index));
        publish(dataPath_, indexPath_, std::move(index), order, true);
        return order.id();
    }

    void FileRepository::update(const ServiceOrder& order) {
        const FileWriteLock lock(indexPath_);
        publish(dataPath_, indexPath_, readIndex(indexPath_), order, false);
    }

    bool FileRepository::updateIfState(const ServiceOrder& order, OrderStatus expected) {
        const FileWriteLock lock(indexPath_);
        auto index = readIndex(indexPath_);
        const auto current = findById(order.id());
        if (!current || current->state() != expected) return false;
        publish(dataPath_, indexPath_, std::move(index), order, false);
        return true;
    }

    std::optional<ServiceOrder> FileRepository::findById(int id) const {
        if (id <= 0) return std::nullopt;

        std::ifstream indexFile(indexPath_, std::ios::binary | std::ios::ate);
        if (!indexFile.is_open())
            return std::nullopt;

        if (static_cast<std::streamoff>(id * sizeof(IndexTuple)) > indexFile.tellg())
            return std::nullopt;

        IndexTuple tupla;
        indexFile.seekg((id - 1) * sizeof(IndexTuple));
        indexFile.read(reinterpret_cast<char*>(&tupla), sizeof(IndexTuple));
        indexFile.close();

        std::ifstream dataFile(dataPath_, std::ios::binary);
        if (!dataFile.is_open())
            return std::nullopt;

        dataFile.seekg(tupla.offset);
        ServiceOrder order;
        dataFile.exceptions(std::ios::failbit | std::ios::badbit);
        order.deserialize(dataFile);

        return order;
    }

    std::vector<ServiceOrder> FileRepository::listAll() const {
        std::ifstream indexFile(indexPath_, std::ios::binary);
        if (!indexFile.is_open())
            return {};

        std::vector<ServiceOrder> results;
        std::streampos currentPos = 0;
        BatchResult batch;
        while (true) {
            batch = readBatch(currentPos, 20);
            results.insert(results.end(), batch.orders.begin(), batch.orders.end());

            if (batch.reachEnd) break;
            currentPos = batch.nextIdPos;
        }
        return results;
    }

    std::vector<ServiceOrder> FileRepository::findBy(std::function<bool(const ServiceOrder&)> predicate, size_t customBatchSize) const {
        std::vector<ServiceOrder> results;
        std::ifstream indexFile(indexPath_, std::ios::binary);
        if (!indexFile.is_open()) return results;

        std::streampos currentPos = 0;

        while (true) {
            BatchResult batch = readBatch(currentPos, customBatchSize);

            for (const auto& order : batch.orders) {
                if (predicate(order)) {
                    results.push_back(order);
                }
            }

            if (batch.reachEnd) break;
            currentPos = batch.nextIdPos;
        }

        return results;
    }

    std::vector<ServiceOrder> FileRepository::listByCustomer(int clientId) const {
        return findBy([clientId](const ServiceOrder& order) {
            return order.clientId() == clientId;
        }, batchSize);
    }

    std::vector<ServiceOrder> FileRepository::listByMechanic(int mechanicId) const {
        return findBy([mechanicId](const ServiceOrder& order) {
            return order.mechanicId() == mechanicId;
        }, batchSize);
    }

    std::vector<ServiceOrder> FileRepository::listByState(OrderStatus status) const {
        return findBy([status](const ServiceOrder& order) {
            return order.state() == status;
        }, batchSize);
    }

    FileRepository::BatchResult FileRepository::readBatch(std::streampos startOffset, size_t customBatchSize) const {
        BatchResult result;
        result.nextIdPos = startOffset;
        result.reachEnd = true;

        std::vector<IndexTuple> offsets(customBatchSize);
        std::ifstream indexFile(indexPath_, std::ios::binary);

        if (!indexFile.is_open()) {
            result.reachEnd = true;
            return result;
        }

        indexFile.seekg(startOffset);
        indexFile.read(reinterpret_cast<char*>(offsets.data()), customBatchSize * sizeof(IndexTuple));
        std::streamsize bytesRead = indexFile.gcount();
        size_t quantityRead = bytesRead / sizeof(IndexTuple);

        if (indexFile.eof() || indexFile.fail()) {
            indexFile.clear();
        }


        result.nextIdPos = indexFile.tellg();
        indexFile.close();

        result.reachEnd = (quantityRead < customBatchSize);

        std::ifstream dataFile(dataPath_, std::ios::binary);
        if (!dataFile.is_open()) {
            result.reachEnd = true;
            return result;
        }

        dataFile.exceptions(std::ios::failbit | std::ios::badbit);
        result.orders.resize(quantityRead);

        for (size_t i = 0; i < quantityRead; i++) {
            dataFile.seekg(offsets.at(i).offset, std::ios::beg);
            result.orders.at(i).deserialize(dataFile);
        }

        return result;
    }

}  // namespace mecanica360
