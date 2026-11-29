#pragma once

#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace fw {

enum class EntityEvent { Created, Updated, Removed };

inline std::string toString(EntityEvent event) {
    switch (event) {
        case EntityEvent::Created: return "Created";
        case EntityEvent::Updated: return "Updated";
        case EntityEvent::Removed: return "Removed";
    }
    return "Unknown";
}

// ---------------------------------------------------------------------------
// Observer interface: whoever wants to know about changes implements it
// and subscribes to a service.
// ---------------------------------------------------------------------------
template <typename T>
class IObserver {
public:
    virtual ~IObserver() = default;
    virtual void onEvent(EntityEvent event, const T& entity) = 0;
};

// Writes every change to a log (and to the screen if asked).
template <typename T>
class AuditLog : public IObserver<T> {
public:
    explicit AuditLog(bool printToScreen = true) : printToScreen_(printToScreen) {}

    void onEvent(EntityEvent event, const T& entity) override {
        std::string line = "[" + std::to_string(++counter_) + "] " + toString(event) + " " +
                           entity.typeName() + " #" + std::to_string(entity.getId()) + " " +
                           entity.displayName();
        if (printToScreen_) {
            std::cout << "  log: " << line << "\n";
        }
        entries_.push_back(std::move(line));
    }

    const std::vector<std::string>& entries() const { return entries_; }

private:
    bool printToScreen_;
    int counter_ = 0;
    std::vector<std::string> entries_;
};

// Counts how many events of each kind happened.
template <typename T>
class EventCounter : public IObserver<T> {
public:
    void onEvent(EntityEvent event, const T&) override { ++counts_[event]; }

    int count(EntityEvent event) const {
        auto it = counts_.find(event);
        return it == counts_.end() ? 0 : it->second;
    }

private:
    std::map<EntityEvent, int> counts_;
};

// Turns any function (callback) into an observer.
template <typename T>
class CallbackObserver : public IObserver<T> {
public:
    using Callback = std::function<void(EntityEvent, const T&)>;

    explicit CallbackObserver(Callback callback) : callback_(std::move(callback)) {}

    void onEvent(EntityEvent event, const T& entity) override { callback_(event, entity); }

private:
    Callback callback_;
};

}  // namespace fw
