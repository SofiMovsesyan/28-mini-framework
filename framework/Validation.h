#pragma once

#include <functional>
#include <string>

#include "Exceptions.h"

namespace fw {

using namespace std;

template <typename T>
class IValidator {
public:
    virtual ~IValidator() = default;
    virtual void validate(const T& entity) const = 0;  // throws ValidationException
};

template <typename T>
class RuleValidator : public IValidator<T> {
public:
    using Rule = function<bool(const T&)>;

    RuleValidator(Rule rule, string message)
        : rule_(move(rule)), message_(move(message)) {}

    void validate(const T& entity) const override {
        if (!rule_(entity)) {
            throw ValidationException(message_);
        }
    }

private:
    Rule rule_;
    string message_;
};

}
