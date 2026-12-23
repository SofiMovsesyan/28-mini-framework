#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "../framework/Entity.h"
#include "../framework/Exceptions.h"

using namespace std;
using namespace fw;

class Course : public Entity {
public:
    Course(string title, int credits, int capacity)
        : title_(move(title)), credits_(credits), capacity_(capacity) {}

    const string& getTitle() const { return title_; }
    int getCredits() const { return credits_; }
    int getCapacity() const { return capacity_; }
    const vector<int>& getStudentIds() const { return studentIds_; }

    void setTitle(string title) { title_ = move(title); }
    void setCapacity(int capacity) { capacity_ = capacity; }

    int enrolledCount() const { return static_cast<int>(studentIds_.size()); }
    bool isFull() const { return enrolledCount() >= capacity_; }

    bool hasStudent(int studentId) const {
        return find(studentIds_.begin(), studentIds_.end(), studentId) != studentIds_.end();
    }

    void addStudent(int studentId) {
        if (hasStudent(studentId)) {
            throw BusinessRuleException("student #" + to_string(studentId) +
                                            " is already in " + title_);
        }
        if (isFull()) {
            throw BusinessRuleException(title_ + " is full (" + to_string(capacity_) +
                                            " places)");
        }
        studentIds_.push_back(studentId);
    }

    bool removeStudent(int studentId) {
        auto it = find(studentIds_.begin(), studentIds_.end(), studentId);
        if (it == studentIds_.end()) {
            return false;
        }
        studentIds_.erase(it);
        return true;
    }

    string typeName() const override { return "Course"; }
    string displayName() const override { return title_; }

    vector<Field> fields() const override {
        return {
            {"Id", to_string(getId())},
            {"Title", title_},
            {"Credits", to_string(credits_)},
            {"Students", to_string(enrolledCount()) + "/" + to_string(capacity_)},
        };
    }

private:
    string title_;
    int credits_;
    int capacity_;
    vector<int> studentIds_;
};
