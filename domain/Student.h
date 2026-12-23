#pragma once

#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

#include "../framework/Entity.h"
#include "../framework/Exceptions.h"
#include "../framework/Repository.h"
#include "../framework/Validation.h"

using namespace std;
using namespace fw;

enum class Faculty { ComputerScience = 1, Mathematics, Physics, Economics };

inline string toString(Faculty faculty) {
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
        throw ValidationException("faculty number must be from 1 to 4");
    }
    return static_cast<Faculty>(number);
}

class Student : public Entity {
public:
    Student(string name, string email, Faculty faculty, int year, double gpa)
        : name_(move(name)), email_(move(email)), faculty_(faculty),
          year_(year), gpa_(gpa) {}

    const string& getName() const { return name_; }
    const string& getEmail() const { return email_; }
    Faculty getFaculty() const { return faculty_; }
    int getYear() const { return year_; }
    double getGpa() const { return gpa_; }

    void setName(string name) { name_ = move(name); }
    void setEmail(string email) { email_ = move(email); }
    void setYear(int year) { year_ = year; }
    void setGpa(double gpa) { gpa_ = gpa; }

    string typeName() const override { return "Student"; }
    string displayName() const override { return name_; }

    vector<Field> fields() const override {
        ostringstream gpa;
        gpa << fixed << setprecision(2) << gpa_;
        return {
            {"Id", to_string(getId())},
            {"Name", name_},
            {"Email", email_},
            {"Faculty", toString(faculty_)},
            {"Year", to_string(year_)},
            {"GPA", gpa.str()},
        };
    }

private:
    string name_;
    string email_;
    Faculty faculty_;
    int year_;
    double gpa_;
};

class UniqueEmailValidator : public IValidator<Student> {
public:
    explicit UniqueEmailValidator(const IRepository<Student>& repository)
        : repository_(repository) {}

    void validate(const Student& student) const override {
        for (const auto& other : repository_.findAll()) {
            if (other->getId() != student.getId() && other->getEmail() == student.getEmail()) {
                throw ValidationException("email " + student.getEmail() +
                                              " is already used by " + other->getName());
            }
        }
    }

private:
    const IRepository<Student>& repository_;
};
