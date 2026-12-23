#pragma once

#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace fw {

using namespace std;

using Field = pair<string, string>;

template <typename T>
class InMemoryRepository;

class Entity {
public:
    virtual ~Entity() = default;

    int getId() const noexcept { return id_; }

    virtual string typeName() const = 0;
    virtual string displayName() const = 0;
    virtual vector<Field> fields() const = 0;

    friend ostream& operator<<(ostream& os, const Entity& entity) {
        return os << entity.typeName() << " #" << entity.id_ << " (" << entity.displayName() << ")";
    }

protected:
    Entity() = default;
    Entity(const Entity&) = default;
    Entity& operator=(const Entity&) = default;

private:
    template <typename T>
    friend class InMemoryRepository;

    void assignId(int id) noexcept { id_ = id; }

    int id_ = 0;  // 0 means "not saved yet"
};

}
