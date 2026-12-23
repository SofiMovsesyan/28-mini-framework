#pragma once

#include <stdexcept>
#include <string>

namespace fw {

using namespace std;

class FrameworkException : public runtime_error {
public:
    explicit FrameworkException(const string& message) : runtime_error(message) {}
};

class EntityNotFoundException : public FrameworkException {
public:
    EntityNotFoundException(const string& entityName, int id)
        : FrameworkException(entityName + " #" + to_string(id) + " was not found") {}
};

class ValidationException : public FrameworkException {
public:
    explicit ValidationException(const string& message)
        : FrameworkException("Validation failed: " + message) {}
};

class BusinessRuleException : public FrameworkException {
public:
    explicit BusinessRuleException(const string& message) : FrameworkException(message) {}
};

}
