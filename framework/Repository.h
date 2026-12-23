#pragma once

#include <map>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>

#include "Entity.h"
#include "Exceptions.h"

namespace fw {

using namespace std;

template <typename T>
class IRepository {
public:
    virtual ~IRepository() = default;

    virtual shared_ptr<T> add(shared_ptr<T> entity) = 0;
    virtual shared_ptr<T> get(int id) const = 0;
    virtual void remove(int id) = 0;
    virtual bool contains(int id) const = 0;
    virtual vector<shared_ptr<T>> findAll() const = 0;
    virtual size_t count() const = 0;
};

template <typename T>
class InMemoryRepository : public IRepository<T> {
    static_assert(is_base_of<Entity, T>::value, "T must be derived from fw::Entity");

public:
    explicit InMemoryRepository(string entityName) : entityName_(move(entityName)) {}

    shared_ptr<T> add(shared_ptr<T> entity) override {
        if (!entity) {
            throw FrameworkException("Cannot save an empty " + entityName_);
        }
        if (entity->getId() != 0) {
            throw FrameworkException(entityName_ + " is already saved");
        }
        static_cast<Entity&>(*entity).assignId(nextId_++);
        entities_[entity->getId()] = entity;
        return entity;
    }

    shared_ptr<T> get(int id) const override {
        auto it = entities_.find(id);
        if (it == entities_.end()) {
            throw EntityNotFoundException(entityName_, id);
        }
        return it->second;
    }

    void remove(int id) override {
        if (entities_.erase(id) == 0) {
            throw EntityNotFoundException(entityName_, id);
        }
    }

    bool contains(int id) const override { return entities_.count(id) > 0; }

    vector<shared_ptr<T>> findAll() const override {
        vector<shared_ptr<T>> result;
        result.reserve(entities_.size());
        for (const auto& entry : entities_) {
            result.push_back(entry.second);
        }
        return result;
    }

    size_t count() const override { return entities_.size(); }

private:
    string entityName_;
    map<int, shared_ptr<T>> entities_;
    int nextId_ = 1;
};

}
