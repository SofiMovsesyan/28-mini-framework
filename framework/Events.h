#pragma once

#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace fw {

using namespace std;

enum class EntityEvent { Created, Updated, Removed };

inline string toString(EntityEvent event) {
    switch (event) {
        case EntityEvent::Created: return "Created";
        case EntityEvent::Updated: return "Updated";
        case EntityEvent::Removed: return "Removed";
    }
    return "Unknown";
}

template <typename T>
class IObserver {
public:
    virtual ~IObserver() = default;
    virtual void onEvent(EntityEvent event, const T& entity) = 0;
};

template <typename T>
class AuditLog : public IObserver<T> {
public:
    explicit AuditLog(bool printToScreen = true) : printToScreen_(printToScreen) {}

    void onEvent(EntityEvent event, const T& entity) override {
        string line = "[" + to_string(++counter_) + "] " + toString(event) + " " +
                           entity.typeName() + " #" + to_string(entity.getId()) + " " +
                           entity.displayName();
        if (printToScreen_) {
            cout << "  log: " << line << "\n";
        }
        entries_.push_back(move(line));
    }

    const vector<string>& entries() const { return entries_; }

private:
    bool printToScreen_;
    int counter_ = 0;
    vector<string> entries_;
};

template <typename T>
class EventCounter : public IObserver<T> {
public:
    void onEvent(EntityEvent event, const T&) override { ++counts_[event]; }

    int count(EntityEvent event) const {
        auto it = counts_.find(event);
        return it == counts_.end() ? 0 : it->second;
    }

private:
    map<EntityEvent, int> counts_;
};

template <typename T>
class CallbackObserver : public IObserver<T> {
public:
    using Callback = function<void(EntityEvent, const T&)>;

    explicit CallbackObserver(Callback callback) : callback_(move(callback)) {}

    void onEvent(EntityEvent event, const T& entity) override { callback_(event, entity); }

private:
    Callback callback_;
};

}
