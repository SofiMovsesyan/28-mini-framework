#pragma once

#include <memory>
#include <numeric>
#include <vector>

#include "../framework/EntityService.h"
#include "../framework/Events.h"
#include "../framework/Exceptions.h"
#include "Course.h"
#include "Student.h"

using namespace std;
using namespace fw;

class EnrollmentService : public IObserver<Student> {
public:
    static constexpr int kMaxCreditsPerStudent = 30;

    EnrollmentService(EntityService<Student>& students, EntityService<Course>& courses)
        : students_(students), courses_(courses) {}

    void enroll(int studentId, int courseId) {
        const auto student = students_.get(studentId);
        const auto course = courses_.get(courseId);

        if (totalCredits(studentId) + course->getCredits() > kMaxCreditsPerStudent) {
            throw BusinessRuleException(student->getName() + " would have more than " +
                                            to_string(kMaxCreditsPerStudent) + " credits");
        }
        courses_.update(courseId, [studentId](Course& c) { c.addStudent(studentId); });
    }

    void drop(int studentId, int courseId) {
        courses_.update(courseId, [studentId](Course& c) {
            if (!c.removeStudent(studentId)) {
                throw BusinessRuleException("student #" + to_string(studentId) +
                                                " is not in " + c.getTitle());
            }
        });
    }

    vector<shared_ptr<const Course>> coursesOf(int studentId) const {
        return courses_.find([studentId](const Course& c) { return c.hasStudent(studentId); });
    }

    int totalCredits(int studentId) const {
        const auto list = coursesOf(studentId);
        return accumulate(list.begin(), list.end(), 0,
                               [](int sum, const auto& c) { return sum + c->getCredits(); });
    }

    void onEvent(EntityEvent event, const Student& student) override {
        if (event != EntityEvent::Removed) {
            return;
        }
        const int id = student.getId();
        for (const auto& course : coursesOf(id)) {
            courses_.update(course->getId(), [id](Course& c) { c.removeStudent(id); });
        }
    }

private:
    EntityService<Student>& students_;
    EntityService<Course>& courses_;
};
