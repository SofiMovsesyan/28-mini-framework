#pragma once

#include <algorithm>
#include <string>
#include <vector>

#include "../framework/Entity.h"
#include "../framework/Exceptions.h"

class Course : public fw::Entity {
public:
    Course(std::string title, int credits, int capacity)
        : title_(std::move(title)), credits_(credits), capacity_(capacity) {}

    const std::string& getTitle() const { return title_; }
    int getCredits() const { return credits_; }
    int getCapacity() const { return capacity_; }
    const std::vector<int>& getStudentIds() const { return studentIds_; }

    void setTitle(std::string title) { title_ = std::move(title); }
    void setCapacity(int capacity) { capacity_ = capacity; }

    int enrolledCount() const { return static_cast<int>(studentIds_.size()); }
    bool isFull() const { return enrolledCount() >= capacity_; }

    bool hasStudent(int studentId) const {
        return std::find(studentIds_.begin(), studentIds_.end(), studentId) != studentIds_.end();
    }

    void addStudent(int studentId) {
        if (hasStudent(studentId)) {
            throw fw::BusinessRuleException("student #" + std::to_string(studentId) +
                                            " is already in " + title_);
        }
        if (isFull()) {
            throw fw::BusinessRuleException(title_ + " is full (" + std::to_string(capacity_) +
                                            " places)");
        }
        studentIds_.push_back(studentId);
    }

    bool removeStudent(int studentId) {
        auto it = std::find(studentIds_.begin(), studentIds_.end(), studentId);
        if (it == studentIds_.end()) {
            return false;
        }
        studentIds_.erase(it);
        return true;
    }

    std::string typeName() const override { return "Course"; }
    std::string displayName() const override { return title_; }

    std::vector<fw::Field> fields() const override {
        return {
            {"Id", std::to_string(getId())},
            {"Title", title_},
            {"Credits", std::to_string(credits_)},
            {"Students", std::to_string(enrolledCount()) + "/" + std::to_string(capacity_)},
        };
    }

private:
    std::string title_;
    int credits_;
    int capacity_;
    std::vector<int> studentIds_;
};
