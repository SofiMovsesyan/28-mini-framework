#pragma once

#include <memory>
#include <numeric>
#include <vector>

#include "../framework/EntityService.h"
#include "../framework/Events.h"
#include "../framework/Exceptions.h"
#include "Course.h"
#include "Student.h"

// ---------------------------------------------------------------------------
// A domain service that connects two kinds of entities.
// It is also an OBSERVER of students: when a student is removed, it removes
// the student from every course automatically.
// ---------------------------------------------------------------------------
class EnrollmentService : public fw::IObserver<Student> {
public:
    static constexpr int kMaxCreditsPerStudent = 30;

    EnrollmentService(fw::EntityService<Student>& students, fw::EntityService<Course>& courses)
        : students_(students), courses_(courses) {}

    void enroll(int studentId, int courseId) {
        const auto student = students_.get(studentId);  // throws if there is no such student
        const auto course = courses_.get(courseId);

        if (totalCredits(studentId) + course->getCredits() > kMaxCreditsPerStudent) {
            throw fw::BusinessRuleException(student->getName() + " would have more than " +
                                            std::to_string(kMaxCreditsPerStudent) + " credits");
        }
        courses_.update(courseId, [studentId](Course& c) { c.addStudent(studentId); });
    }

    void drop(int studentId, int courseId) {
        courses_.update(courseId, [studentId](Course& c) {
            if (!c.removeStudent(studentId)) {
                throw fw::BusinessRuleException("student #" + std::to_string(studentId) +
                                                " is not in " + c.getTitle());
            }
        });
    }

    std::vector<std::shared_ptr<Course>> coursesOf(int studentId) const {
        return courses_.find([studentId](const Course& c) { return c.hasStudent(studentId); });
    }

    int totalCredits(int studentId) const {
        const auto list = coursesOf(studentId);
        return std::accumulate(list.begin(), list.end(), 0,
                               [](int sum, const auto& c) { return sum + c->getCredits(); });
    }

    void onEvent(fw::EntityEvent event, const Student& student) override {
        if (event != fw::EntityEvent::Removed) {
            return;
        }
        const int id = student.getId();
        for (const auto& course : coursesOf(id)) {
            courses_.update(course->getId(), [id](Course& c) { c.removeStudent(id); });
        }
    }

private:
    fw::EntityService<Student>& students_;
    fw::EntityService<Course>& courses_;
};
