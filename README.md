# Topic 28 — Mini-Framework for Managing Information System Objects

A small reusable framework (folder `framework/`) for storing, validating, changing,
searching and exporting any kind of object. It is built with templates, abstract
classes and the SOLID principles.

To show that it works, a small **university information system** (students, courses,
enrollment) is built on top of it in `domain/` and `main.cpp`. The framework itself
knows nothing about students or courses; any other system (a shop, a library) could
use it without changing a line of framework code.

## Build and run

```bash
g++ -std=c++17 -Wall -Wextra -o university main.cpp
./university
```

Menu option **14** runs an automatic demo of every feature.

## Structure

```
framework/                 <- reusable, does not know the domain
  Exceptions.h             FrameworkException and 3 derived exceptions
  Entity.h                 abstract base class Entity
  Repository.h             IRepository<T> (interface) + InMemoryRepository<T>
  Validation.h             IValidator<T> (interface) + RuleValidator<T>
  Events.h                 IObserver<T> + AuditLog<T>, EventCounter<T>, CallbackObserver<T>
  Exporters.h              IExporter<T> + TableExporter<T>, CsvExporter<T>
  EntityService.h          EntityService<T>: create / get / update / remove / find / sort
domain/                    <- the example application
  Student.h                Student entity, Faculty enum, UniqueEmailValidator
  Course.h                 Course entity
  EnrollmentService.h      enrolls students; also an observer of students
main.cpp                   UniversityApp (connects everything), menu, demo
```

## How it works

```
                   validators (IValidator<T>)
                          │ check
  main / UI ──► EntityService<T> ──► IRepository<T> ──► InMemoryRepository<T>
                          │ notify
                   observers (IObserver<T>): AuditLog, EventCounter,
                                              CallbackObserver, EnrollmentService
```

- `create()` runs every validator, saves the object, then notifies every observer.
- `update(id, lambda)` changes a **copy** first. The copy replaces the original only if
  it passes validation. If anything throws, the original stays unchanged (strong
  exception guarantee).
- When a student is removed, `EnrollmentService` (an observer) removes the student from
  every course automatically.

## SOLID principles

| Principle | Where |
|---|---|
| **S** — Single Responsibility | `Student` only holds data; each validator checks one rule; the repository only stores; exporters only format; `EntityService` only coordinates |
| **O** — Open/Closed | New rules, observers or export formats are new classes passed to the service. `EntityService` is never edited for that |
| **L** — Liskov Substitution | Any `IExporter<T>`, `IValidator<T>`, `IObserver<T>` or `IRepository<T>` implementation can replace another; the menu uses exporters only through `IExporter<Student>&` |
| **I** — Interface Segregation | Small interfaces with 1–2 methods (`IValidator::validate`, `IObserver::onEvent`) instead of one big interface |
| **D** — Dependency Inversion | `EntityService<T>` depends on the `IRepository<T>` interface, given to it in the constructor. Only `UniversityApp` picks the concrete classes |

## Where each OOP concept is used

| Concept | Where |
|---|---|
| **Classes and objects** | 20 classes / class templates |
| **Encapsulation** | Private data with getters/setters; the id of an `Entity` can be set **only** by `InMemoryRepository` (a `friend`) |
| **Constructors / destructors** | `UniversityApp`'s constructor connects the whole system; its destructor prints a summary; the demo app is destroyed at the end of `runDemo()` |
| **Inheritance** | `Student`, `Course` ← `Entity`; every implementation ← its interface; `EnrollmentService` ← `IObserver<Student>`; exceptions ← `FrameworkException` |
| **Abstraction** | `Entity`, `IRepository`, `IValidator`, `IObserver`, `IExporter` are abstract (pure virtual functions) |
| **Polymorphism** | Validators, observers and exporters are kept as pointers to the interface and called through `virtual` functions |
| **Templates** | Every framework class is a template; `static_assert` + `std::is_base_of_v` checks that `T` derives from `Entity`; template member function `sorted(Compare)` |
| **Smart pointers** | `shared_ptr` for entities and observers, `unique_ptr` for validators and exporters |
| **Function objects / callbacks** | `std::function` in `RuleValidator`, `CallbackObserver`, `find()`, `update()`; lambdas everywhere |
| **Exceptions** | `EntityNotFoundException`, `ValidationException`, `BusinessRuleException`; the menu catches specific ones first |
| **STL** | `map`, `vector`, `sort`, `find`, `accumulate`, `transform` |
| **Operator overloading** | `operator<<` for `Entity` |
| **Namespaces** | All framework code is in `namespace fw` |
| **enum class** | `EntityEvent`, `Faculty` |
| **File output** | Export writes `students.txt` / `students.csv` with `std::ofstream` |

## Report

The written report (in Armenian) is in [Report-Topic-28-Revised.docx](Report-Topic-28-Revised.docx).
