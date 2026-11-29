#pragma once

#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "../framework/Entity.h"
#include "../framework/Exceptions.h"
#include "../framework/Repository.h"
#include "../framework/Validation.h"

enum class Faculty { ComputerScience = 1, Mathematics, Physics, Economics };

inline std::string toString(Faculty faculty) {
    switch (faculty) {
        case Faculty::ComputerScience: return "Computer Science";
        case Faculty::Mathematics:     return "Mathematics";
        case Faculty::Physics:         return "Physics";
        case Faculty::Economics:       return "Economics";
    }
    return "Unknown";
}

inline Faculty facultyFromNumber(int number) {
    if (number < 1 || number > 4) {
        throw fw::ValidationException("faculty number must be from 1 to 4");
    }
    return static_cast<Faculty>(number);
}

// ---------------------------------------------------------------------------
// A domain entity. It only keeps the data; checking the data is the job of
// validators (Single Responsibility).
// ---------------------------------------------------------------------------
class Student : public fw::Entity {
public:
    Student(std::string name, std::string email, Faculty faculty, int year, double gpa)
        : name_(std::move(name)), email_(std::move(email)), faculty_(faculty),
          year_(year), gpa_(gpa) {}

    const std::string& getName() const { return name_; }
    const std::string& getEmail() const { return email_; }
    Faculty getFaculty() const { return faculty_; }
    int getYear() const { return year_; }
    double getGpa() const { return gpa_; }

    void setName(std::string name) { name_ = std::move(name); }
    void setEmail(std::string email) { email_ = std::move(email); }
    void setYear(int year) { year_ = year; }
    void setGpa(double gpa) { gpa_ = gpa; }

    std::string typeName() const override { return "Student"; }
    std::string displayName() const override { return name_; }

    std::vector<fw::Field> fields() const override {
        std::ostringstream gpa;
        gpa << std::fixed << std::setprecision(2) << gpa_;
        return {
            {"Id", std::to_string(getId())},
            {"Name", name_},
            {"Email", email_},
            {"Faculty", toString(faculty_)},
            {"Year", std::to_string(year_)},
            {"GPA", gpa.str()},
        };
    }

private:
    std::string name_;
    std::string email_;
    Faculty faculty_;
    int year_;
    double gpa_;
};

// ---------------------------------------------------------------------------
// A validator written as a full class, because it needs access to the
// repository to see the other students.
// ---------------------------------------------------------------------------
class UniqueEmailValidator : public fw::IValidator<Student> {
public:
    explicit UniqueEmailValidator(const fw::IRepository<Student>& repository)
        : repository_(repository) {}

    void validate(const Student& student) const override {
        for (const auto& other : repository_.findAll()) {
            if (other->getId() != student.getId() && other->getEmail() == student.getEmail()) {
                throw fw::ValidationException("email " + student.getEmail() +
                                              " is already used by " + other->getName());
            }
        }
    }

private:
    const fw::IRepository<Student>& repository_;
};
