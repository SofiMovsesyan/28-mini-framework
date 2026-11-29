// Topic 28: A mini-framework for managing the main objects of an information
//           system, built with templates, abstract classes and SOLID principles.
//
// The framework (folder framework/) knows nothing about students or courses.
// The example application (folder domain/ + this file) is a small university
// information system built on top of it.
//
// Build:  g++ -std=c++17 -Wall -Wextra -o university main.cpp
// Run:    ./university

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "domain/Course.h"
#include "domain/EnrollmentService.h"
#include "domain/Student.h"
#include "framework/EntityService.h"
#include "framework/Events.h"
#include "framework/Exporters.h"
#include "framework/Repository.h"

// ----------------------------- Input helpers -------------------------------

class InputClosed {};

void clearLine() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

template <typename Number>
Number readNumber(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        Number value;
        if (std::cin >> value) {
            clearLine();
            return value;
        }
        if (std::cin.eof()) {
            throw InputClosed{};
        }
        clearLine();
        std::cout << "  Please enter a number.\n";
    }
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw InputClosed{};
    }
    return line;
}

std::string toLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

// ---------------------------------------------------------------------------
// The application. Its constructor is the only place where concrete classes
// are chosen and connected together ("composition root").
// ---------------------------------------------------------------------------
class UniversityApp {
public:
    explicit UniversityApp(bool showLog)
        : studentLog_(std::make_shared<fw::AuditLog<Student>>(showLog)),
          courseLog_(std::make_shared<fw::AuditLog<Course>>(showLog)),
          studentStats_(std::make_shared<fw::EventCounter<Student>>()),
          enrollment_(std::make_shared<EnrollmentService>(students_, courses_)) {
        // --- Rules for students ---
        students_
            .addRule([](const Student& s) { return !s.getName().empty(); },
                     "name cannot be empty")
            .addRule([](const Student& s) {
                         const auto at = s.getEmail().find('@');
                         return at != std::string::npos && at > 0 &&
                                s.getEmail().find('.', at) != std::string::npos;
                     },
                     "email must look like name@domain.com")
            .addRule([](const Student& s) { return s.getYear() >= 1 && s.getYear() <= 4; },
                     "year must be from 1 to 4")
            .addRule([](const Student& s) { return s.getGpa() >= 0 && s.getGpa() <= 4; },
                     "GPA must be from 0 to 4")
            .addValidator(std::make_unique<UniqueEmailValidator>(studentRepo_));

        // --- Rules for courses ---
        courses_
            .addRule([](const Course& c) { return !c.getTitle().empty(); },
                     "title cannot be empty")
            .addRule([](const Course& c) { return c.getCredits() >= 1 && c.getCredits() <= 10; },
                     "credits must be from 1 to 10")
            .addRule([](const Course& c) { return c.getCapacity() >= 1 && c.getCapacity() <= 300; },
                     "capacity must be from 1 to 300")
            .addRule([](const Course& c) { return c.enrolledCount() <= c.getCapacity(); },
                     "capacity cannot be less than the number of enrolled students");

        // --- Listeners ---
        students_.subscribe(studentLog_).subscribe(studentStats_).subscribe(enrollment_);
        courses_.subscribe(courseLog_);
        // A callback written right here, as a lambda:
        students_.subscribe(std::make_shared<fw::CallbackObserver<Student>>(
            [](fw::EntityEvent event, const Student& s) {
                if (event == fw::EntityEvent::Created && s.getGpa() >= 3.8) {
                    std::cout << "  * " << s.getName() << " qualifies for the honours list!\n";
                }
            }));

        // --- Export formats (any number can be added) ---
        exporters_.push_back(std::make_unique<fw::TableExporter<Student>>());
        exporters_.push_back(std::make_unique<fw::CsvExporter<Student>>());
    }

    ~UniversityApp() {
        std::cout << "University app closed: " << students_.count() << " students, "
                  << courses_.count() << " courses.\n";
    }

    UniversityApp(const UniversityApp&) = delete;
    UniversityApp& operator=(const UniversityApp&) = delete;

    void seedSampleData() {
        students_.create(Student("Anna Petrosyan", "anna@uni.am", Faculty::ComputerScience, 2, 3.9));
        students_.create(Student("Davit Hakobyan", "davit@uni.am", Faculty::Mathematics, 3, 3.2));
        students_.create(Student("Mariam Sargsyan", "mariam@uni.am", Faculty::ComputerScience, 1, 3.6));
        students_.create(Student("Aram Grigoryan", "aram@uni.am", Faculty::Physics, 4, 2.7));
        courses_.create(Course("OOP in C++", 6, 3));
        courses_.create(Course("Algorithms", 6, 30));
        courses_.create(Course("Databases", 5, 25));
        enrollment_->enroll(1, 1);
        enrollment_->enroll(2, 1);
        enrollment_->enroll(1, 2);
    }

    void run();
    void runDemo();

private:
    // --- menu actions ---
    void listStudents() const { table_.write(students_.all(), std::cout); }
    void listCourses() const { courseTable_.write(courses_.all(), std::cout); }
    void addStudent();
    void editStudent();
    void removeStudent();
    void addCourse();
    void enroll();
    void drop();
    void showStudentCourses() const;
    void search() const;
    void topStudents() const;
    void exportStudents() const;
    void showLog() const;

    // The order of members matters: they are created top to bottom
    // and destroyed bottom to top.
    fw::InMemoryRepository<Student> studentRepo_{"Student"};
    fw::InMemoryRepository<Course> courseRepo_{"Course"};
    fw::EntityService<Student> students_{studentRepo_};
    fw::EntityService<Course> courses_{courseRepo_};

    std::shared_ptr<fw::AuditLog<Student>> studentLog_;
    std::shared_ptr<fw::AuditLog<Course>> courseLog_;
    std::shared_ptr<fw::EventCounter<Student>> studentStats_;
    std::shared_ptr<EnrollmentService> enrollment_;

    fw::TableExporter<Student> table_;
    fw::TableExporter<Course> courseTable_;
    std::vector<std::unique_ptr<fw::IExporter<Student>>> exporters_;
};

// ------------------------------ Menu actions --------------------------------

void UniversityApp::addStudent() {
    const std::string name = readLine("  Full name: ");
    const std::string email = readLine("  Email: ");
    std::cout << "  Faculty: 1) Computer Science  2) Mathematics  3) Physics  4) Economics\n";
    const Faculty faculty = facultyFromNumber(readNumber<int>("  Choose: "));
    const int year = readNumber<int>("  Year (1-4): ");
    const double gpa = readNumber<double>("  GPA (0-4): ");
    const auto student = students_.create(Student(name, email, faculty, year, gpa));
    std::cout << "  Saved as " << *student << "\n";
}

void UniversityApp::editStudent() {
    const int id = readNumber<int>("  Student #: ");
    std::cout << "  Editing " << *students_.get(id) << "\n";
    const int year = readNumber<int>("  New year (1-4): ");
    const double gpa = readNumber<double>("  New GPA (0-4): ");
    students_.update(id, [year, gpa](Student& s) {
        s.setYear(year);
        s.setGpa(gpa);
    });
    std::cout << "  Updated.\n";
}

void UniversityApp::removeStudent() {
    const int id = readNumber<int>("  Student #: ");
    students_.remove(id);
    std::cout << "  Removed (and dropped from all courses).\n";
}

void UniversityApp::addCourse() {
    const std::string title = readLine("  Title: ");
    const int credits = readNumber<int>("  Credits (1-10): ");
    const int capacity = readNumber<int>("  Capacity: ");
    const auto course = courses_.create(Course(title, credits, capacity));
    std::cout << "  Saved as " << *course << "\n";
}

void UniversityApp::enroll() {
    const int studentId = readNumber<int>("  Student #: ");
    const int courseId = readNumber<int>("  Course #: ");
    enrollment_->enroll(studentId, courseId);
    std::cout << "  Enrolled.\n";
}

void UniversityApp::drop() {
    const int studentId = readNumber<int>("  Student #: ");
    const int courseId = readNumber<int>("  Course #: ");
    enrollment_->drop(studentId, courseId);
    std::cout << "  Dropped.\n";
}

void UniversityApp::showStudentCourses() const {
    const int id = readNumber<int>("  Student #: ");
    std::cout << "  " << *students_.get(id) << " takes:\n";
    courseTable_.write(enrollment_->coursesOf(id), std::cout);
    std::cout << "  Total credits: " << enrollment_->totalCredits(id) << "/"
              << EnrollmentService::kMaxCreditsPerStudent << "\n";
}

void UniversityApp::search() const {
    std::cout << "  Search by: 1) part of name  2) faculty  3) minimum GPA\n";
    const int kind = readNumber<int>("  Choose: ");
    std::vector<std::shared_ptr<Student>> found;

    if (kind == 1) {
        const std::string part = toLower(readLine("  Text: "));
        found = students_.find([&part](const Student& s) {
            return toLower(s.getName()).find(part) != std::string::npos;
        });
    } else if (kind == 2) {
        const Faculty faculty = facultyFromNumber(readNumber<int>("  Faculty (1-4): "));
        found = students_.find([faculty](const Student& s) { return s.getFaculty() == faculty; });
    } else if (kind == 3) {
        const double minGpa = readNumber<double>("  Minimum GPA: ");
        found = students_.find([minGpa](const Student& s) { return s.getGpa() >= minGpa; });
    } else {
        std::cout << "  No such option.\n";
        return;
    }
    std::cout << "  Found " << found.size() << ":\n";
    table_.write(found, std::cout);
}

void UniversityApp::topStudents() const {
    const auto list = students_.sorted([](const Student& a, const Student& b) {
        return a.getGpa() > b.getGpa();
    });
    table_.write(list, std::cout);
}

void UniversityApp::exportStudents() const {
    for (std::size_t i = 0; i < exporters_.size(); ++i) {
        std::cout << "  " << i + 1 << ") " << exporters_[i]->formatName() << "\n";
    }
    const int choice = readNumber<int>("  Format: ");
    if (choice < 1 || choice > static_cast<int>(exporters_.size())) {
        std::cout << "  No such format.\n";
        return;
    }
    const auto& exporter = *exporters_[choice - 1];  // polymorphism: we don't know which one
    exporter.write(students_.all(), std::cout);

    const std::string fileName = "students." + exporter.fileExtension();
    std::ofstream file(fileName);
    if (!file) {
        throw fw::FrameworkException("cannot open " + fileName + " for writing");
    }
    exporter.write(students_.all(), file);
    std::cout << "  Also saved to " << fileName << "\n";
}

void UniversityApp::showLog() const {
    std::cout << "  Students: created " << studentStats_->count(fw::EntityEvent::Created)
              << ", updated " << studentStats_->count(fw::EntityEvent::Updated)
              << ", removed " << studentStats_->count(fw::EntityEvent::Removed) << "\n";
    std::cout << "  Student log:\n";
    for (const auto& line : studentLog_->entries()) {
        std::cout << "    " << line << "\n";
    }
    std::cout << "  Course log:\n";
    for (const auto& line : courseLog_->entries()) {
        std::cout << "    " << line << "\n";
    }
}

// --------------------------------- Menu ------------------------------------

void UniversityApp::run() {
    bool running = true;
    while (running) {
        std::cout << "\n------------- UNIVERSITY -------------\n"
                  << " 1. List students         8. Drop a course\n"
                  << " 2. Add a student         9. Courses of a student\n"
                  << " 3. Edit a student       10. Search students\n"
                  << " 4. Remove a student     11. Students by GPA\n"
                  << " 5. List courses         12. Export students\n"
                  << " 6. Add a course         13. Change log and statistics\n"
                  << " 7. Enroll in a course   14. Run the automatic demo\n"
                  << " 0. Exit\n";
        try {
            switch (readNumber<int>("Choose: ")) {
                case 1:  listStudents(); break;
                case 2:  addStudent(); break;
                case 3:  editStudent(); break;
                case 4:  removeStudent(); break;
                case 5:  listCourses(); break;
                case 6:  addCourse(); break;
                case 7:  enroll(); break;
                case 8:  drop(); break;
                case 9:  showStudentCourses(); break;
                case 10: search(); break;
                case 11: topStudents(); break;
                case 12: exportStudents(); break;
                case 13: showLog(); break;
                case 14: runDemo(); break;
                case 0:  running = false; break;
                default: std::cout << "  No such option.\n";
            }
        } catch (const fw::ValidationException& e) {
            std::cout << "  " << e.what() << "\n";
        } catch (const fw::EntityNotFoundException& e) {
            std::cout << "  Not found: " << e.what() << "\n";
        } catch (const fw::FrameworkException& e) {
            std::cout << "  Error: " << e.what() << "\n";
        } catch (const InputClosed&) {
            running = false;
        }
    }
}

// --------------------------------- Demo ------------------------------------

void step(const std::string& title) { std::cout << "\n=== " << title << " ===\n"; }

template <typename Action>
void tryAction(Action action) {
    try {
        action();
        std::cout << "  Success.\n";
    } catch (const fw::FrameworkException& e) {
        std::cout << "  Error: " << e.what() << "\n";
    }
}

void UniversityApp::runDemo() {
    // A second, empty application that lives only inside this function.
    UniversityApp demo(true);

    step("1. Creating entities (validators + observers run automatically)");
    demo.seedSampleData();
    demo.listStudents();
    demo.listCourses();

    step("2. Invalid data is rejected by validators");
    tryAction([&] { demo.students_.create(Student("", "x@uni.am", Faculty::Physics, 1, 3)); });
    tryAction([&] { demo.students_.create(Student("Bad Email", "no-at-sign", Faculty::Physics, 1, 3)); });
    tryAction([&] { demo.students_.create(Student("Copy Cat", "anna@uni.am", Faculty::Physics, 1, 3)); });
    tryAction([&] { demo.courses_.create(Course("Huge Course", 50, 10)); });

    step("3. Business rules: the OOP course has only 3 places");
    tryAction([&] { demo.enrollment_->enroll(3, 1); });
    tryAction([&] { demo.enrollment_->enroll(4, 1); });  // full now
    tryAction([&] { demo.enrollment_->enroll(1, 1); });  // already enrolled
    tryAction([&] { demo.enrollment_->enroll(99, 2); }); // no such student

    step("4. A failed update leaves the object unchanged");
    std::cout << "  Before: GPA of student #2 = " << demo.students_.get(2)->getGpa() << "\n";
    tryAction([&] { demo.students_.update(2, [](Student& s) { s.setGpa(7.5); }); });
    std::cout << "  After:  GPA of student #2 = " << demo.students_.get(2)->getGpa() << "\n";
    tryAction([&] { demo.students_.update(2, [](Student& s) { s.setGpa(3.5); }); });

    step("5. Removing a student also removes them from courses (observer)");
    tryAction([&] { demo.students_.remove(1); });
    demo.listCourses();

    step("6. Search with lambdas and sorting");
    auto cs = demo.students_.find([](const Student& s) {
        return s.getFaculty() == Faculty::ComputerScience;
    });
    std::cout << "  Computer Science students: " << cs.size() << "\n";
    demo.topStudents();

    step("7. Same data, different exporters (polymorphism)");
    for (const auto& exporter : demo.exporters_) {
        std::cout << "  [" << exporter->formatName() << "]\n";
        exporter->write(demo.students_.all(), std::cout);
    }

    step("8. Statistics");
    demo.showLog();

    step("9. End of demo: the demo application is destroyed");
}

// --------------------------------- main ------------------------------------

int main() {
    UniversityApp app(false);
    app.seedSampleData();
    app.run();
    std::cout << "Goodbye!\n";
    return 0;
}
