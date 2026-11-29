#pragma once

#include <ostream>
#include <string>
#include <utility>
#include <vector>

namespace fw {

// One "column" of an entity: its name and its value as text.
using Field = std::pair<std::string, std::string>;

template <typename T>
class InMemoryRepository;  // forward declaration, needed for "friend" below

// ---------------------------------------------------------------------------
// Abstract base class of every object the framework can manage.
// A derived class only has to say what it is called and what fields it has.
// The id is assigned by the repository, nobody else can change it.
// ---------------------------------------------------------------------------
class Entity {
public:
    virtual ~Entity() = default;

    int getId() const noexcept { return id_; }

    virtual std::string typeName() const = 0;      // e.g. "Student"
    virtual std::string displayName() const = 0;   // e.g. "Anna Petrosyan"
    virtual std::vector<Field> fields() const = 0; // used by exporters

    friend std::ostream& operator<<(std::ostream& os, const Entity& entity) {
        return os << entity.typeName() << " #" << entity.id_ << " (" << entity.displayName() << ")";
    }

protected:
    // Only derived classes can create and copy an Entity.
    Entity() = default;
    Entity(const Entity&) = default;
    Entity& operator=(const Entity&) = default;

private:
    template <typename T>
    friend class InMemoryRepository;  // only a repository may set the id

    void assignId(int id) noexcept { id_ = id; }

    int id_ = 0;  // 0 means "not saved yet"
};

}  // namespace fw
