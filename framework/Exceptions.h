#pragma once

#include <stdexcept>
#include <string>

namespace fw {

// Base class of all framework errors.
class FrameworkException : public std::runtime_error {
public:
    explicit FrameworkException(const std::string& message) : std::runtime_error(message) {}
};

class EntityNotFoundException : public FrameworkException {
public:
    EntityNotFoundException(const std::string& entityName, int id)
        : FrameworkException(entityName + " #" + std::to_string(id) + " was not found") {}
};

// Thrown by validators when an entity has wrong data.
class ValidationException : public FrameworkException {
public:
    explicit ValidationException(const std::string& message)
        : FrameworkException("Validation failed: " + message) {}
};

// Thrown when an operation breaks a rule of the domain
// (for example: the course is full).
class BusinessRuleException : public FrameworkException {
public:
    explicit BusinessRuleException(const std::string& message) : FrameworkException(message) {}
};

}  // namespace fw
