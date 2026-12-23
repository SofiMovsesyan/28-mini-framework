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

using namespace std;

template <typename T>
class EntityService {
    static_assert(is_base_of<Entity, T>::value, "T must be derived from fw::Entity");
    static_assert(is_copy_constructible<T>::value, "update() needs to copy T");

public:
    using Predicate = function<bool(const T&)>;
    using Modifier = function<void(T&)>;

    explicit EntityService(IRepository<T>& repository) : repository_(repository) {}

    EntityService& addValidator(unique_ptr<IValidator<T>> validator) {
        validators_.push_back(move(validator));
        return *this;
    }

    EntityService& addRule(Predicate rule, const string& message) {
        return addValidator(make_unique<RuleValidator<T>>(move(rule), message));
    }

    EntityService& subscribe(shared_ptr<IObserver<T>> observer) {
        observers_.push_back(move(observer));
        return *this;
    }

    shared_ptr<const T> create(T entity) {
        validate(entity);
        auto saved = repository_.add(make_shared<T>(move(entity)));
        notify(EntityEvent::Created, *saved);
        return saved;
    }

    shared_ptr<const T> get(int id) const { return repository_.get(id); }
    bool exists(int id) const { return repository_.contains(id); }
    size_t count() const { return repository_.count(); }
    vector<shared_ptr<const T>> all() const {
        const auto items = repository_.findAll();
        return {items.begin(), items.end()};
    }

    // Validate the draft before applying the change to the stored entity.
    shared_ptr<const T> update(int id, const Modifier& modify) {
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

    vector<shared_ptr<const T>> find(const Predicate& matches) const {
        vector<shared_ptr<const T>> result;
        for (const auto& entity : repository_.findAll()) {
            if (matches(*entity)) {
                result.push_back(entity);
            }
        }
        return result;
    }

    template <typename Compare>
    vector<shared_ptr<const T>> sorted(Compare less) const {
        auto result = all();
        sort(result.begin(), result.end(),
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
    vector<unique_ptr<IValidator<T>>> validators_;
    vector<shared_ptr<IObserver<T>>> observers_;
};

}
