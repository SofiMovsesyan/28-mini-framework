#pragma once

#include <functional>
#include <string>

#include "Exceptions.h"

namespace fw {

// ---------------------------------------------------------------------------
// A validator checks ONE rule (Single Responsibility).
// New rules are added as new classes, existing code is not changed
// (Open/Closed).
// ---------------------------------------------------------------------------
template <typename T>
class IValidator {
public:
    virtual ~IValidator() = default;
    virtual void validate(const T& entity) const = 0;  // throws ValidationException
};

// A validator built from any function object (lambda, functor, function).
template <typename T>
class RuleValidator : public IValidator<T> {
public:
    using Rule = std::function<bool(const T&)>;

    RuleValidator(Rule rule, std::string message)
        : rule_(std::move(rule)), message_(std::move(message)) {}

    void validate(const T& entity) const override {
        if (!rule_(entity)) {
            throw ValidationException(message_);
        }
    }

private:
    Rule rule_;
    std::string message_;
};

}  // namespace fw
