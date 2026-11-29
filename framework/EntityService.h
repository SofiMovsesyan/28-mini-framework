#pragma once

#include <algorithm>
#include <functional>
#include <memory>
#include <type_traits>
#include <vector>

#include "Entity.h"
#include "Events.h"
#include "Repository.h"
#include "Validation.h"

namespace fw {

// ---------------------------------------------------------------------------
// The heart of the framework: create / read / update / delete for any entity.
//
//  * The repository is GIVEN to the service from outside (Dependency Injection),
//    so the service does not know how the data is stored.
//  * Before saving, every registered validator checks the entity.
//  * After every change, every subscribed observer is notified.
//
// The service itself never changes when a new rule or a new listener is added.
// ---------------------------------------------------------------------------
template <typename T>
class EntityService {
    static_assert(std::is_base_of<Entity, T>::value, "T must be derived from fw::Entity");
    static_assert(std::is_copy_constructible<T>::value, "update() needs to copy T");

public:
    using Predicate = std::function<bool(const T&)>;
    using Modifier = std::function<void(T&)>;

    explicit EntityService(IRepository<T>& repository) : repository_(repository) {}

    // Returns *this so calls can be chained: service.addValidator(..).addValidator(..)
    EntityService& addValidator(std::unique_ptr<IValidator<T>> validator) {
        validators_.push_back(std::move(validator));
        return *this;
    }

    EntityService& addRule(Predicate rule, const std::string& message) {
        return addValidator(std::make_unique<RuleValidator<T>>(std::move(rule), message));
    }

    EntityService& subscribe(std::shared_ptr<IObserver<T>> observer) {
        observers_.push_back(std::move(observer));
        return *this;
    }

    std::shared_ptr<T> create(T entity) {
        validate(entity);
        auto saved = repository_.add(std::make_shared<T>(std::move(entity)));
        notify(EntityEvent::Created, *saved);
        return saved;
    }

    std::shared_ptr<T> get(int id) const { return repository_.get(id); }
    bool exists(int id) const { return repository_.contains(id); }
    std::size_t count() const { return repository_.count(); }
    std::vector<std::shared_ptr<T>> all() const { return repository_.findAll(); }

    // Changes are made on a COPY first. Only if the copy is valid is it written
    // back. So if the modifier or a validator throws, the original stays as it
    // was (strong exception guarantee).
    std::shared_ptr<T> update(int id, const Modifier& modify) {
        auto original = repository_.get(id);
        T draft = *original;
        modify(draft);
        validate(draft);
        *original = draft;
        notify(EntityEvent::Updated, *original);
        return original;
    }

    void remove(int id) {
        auto entity = repository_.get(id);  // keep it alive for the observers
        repository_.remove(id);
        notify(EntityEvent::Removed, *entity);
    }

    std::vector<std::shared_ptr<T>> find(const Predicate& matches) const {
        std::vector<std::shared_ptr<T>> result;
        for (const auto& entity : repository_.findAll()) {
            if (matches(*entity)) {
                result.push_back(entity);
            }
        }
        return result;
    }

    template <typename Compare>
    std::vector<std::shared_ptr<T>> sorted(Compare less) const {
        auto result = repository_.findAll();
        std::sort(result.begin(), result.end(),
                  [&less](const auto& a, const auto& b) { return less(*a, *b); });
        return result;
    }

private:
    void validate(const T& entity) const {
        for (const auto& validator : validators_) {
            validator->validate(entity);
        }
    }

    void notify(EntityEvent event, const T& entity) {
        for (const auto& observer : observers_) {
            observer->onEvent(event, entity);
        }
    }

    IRepository<T>& repository_;
    std::vector<std::unique_ptr<IValidator<T>>> validators_;
    std::vector<std::shared_ptr<IObserver<T>>> observers_;
};

}  // namespace fw
