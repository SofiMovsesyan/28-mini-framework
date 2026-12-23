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

using namespace std;
using namespace fw;

class InputClosed {};

void clearLine() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

template <typename Number>
Number readNumber(const string& prompt) {
    while (true) {
        cout << prompt;
        Number value;
        if (cin >> value) {
            clearLine();
            return value;
        }
        if (cin.eof()) {
            throw InputClosed{};
        }
        clearLine();
        cout << "  Please enter a number.\n";
    }
}

string readLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) {
        throw InputClosed{};
    }
    return line;
}

string toLower(string text) {
    transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(tolower(c)); });
    return text;
}

class UniversityApp {
public:
    explicit UniversityApp(bool showLog)
        : studentLog_(make_shared<AuditLog<Student>>(showLog)),
          courseLog_(make_shared<AuditLog<Course>>(showLog)),
          studentStats_(make_shared<EventCounter<Student>>()),
          enrollment_(make_shared<EnrollmentService>(students_, courses_)) {
        students_
            .addRule([](const Student& s) { return !s.getName().empty(); },
                     "name cannot be empty")
            .addRule([](const Student& s) {
                         const auto at = s.getEmail().find('@');
                         return at != string::npos && at > 0 &&
                                s.getEmail().find('.', at) != string::npos;
                     },
                     "email must look like name@domain.com")
            .addRule([](const Student& s) { return s.getYear() >= 1 && s.getYear() <= 4; },
                     "year must be from 1 to 4")
            .addRule([](const Student& s) { return s.getGpa() >= 0 && s.getGpa() <= 4; },
                     "GPA must be from 0 to 4")
            .addValidator(make_unique<UniqueEmailValidator>(studentRepo_));

        courses_
            .addRule([](const Course& c) { return !c.getTitle().empty(); },
                     "title cannot be empty")
            .addRule([](const Course& c) { return c.getCredits() >= 1 && c.getCredits() <= 10; },
                     "credits must be from 1 to 10")
            .addRule([](const Course& c) { return c.getCapacity() >= 1 && c.getCapacity() <= 300; },
                     "capacity must be from 1 to 300")
            .addRule([](const Course& c) { return c.enrolledCount() <= c.getCapacity(); },
                     "capacity cannot be less than the number of enrolled students");

        students_.subscribe(studentLog_).subscribe(studentStats_).subscribe(enrollment_);
        courses_.subscribe(courseLog_);
        students_.subscribe(make_shared<CallbackObserver<Student>>(
            [](EntityEvent event, const Student& s) {
                if (event == EntityEvent::Created && s.getGpa() >= 3.8) {
                    cout << "  * " << s.getName() << " qualifies for the honours list!\n";
                }
            }));

        exporters_.push_back(make_unique<TableExporter<Student>>());
        exporters_.push_back(make_unique<CsvExporter<Student>>());
    }

    ~UniversityApp() {
        cout << "University app closed: " << students_.count() << " students, "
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
    void listStudents() const { table_.write(students_.all(), cout); }
    void listCourses() const { courseTable_.write(courses_.all(), cout); }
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

    // Repositories must outlive the services that reference them.
    InMemoryRepository<Student> studentRepo_{"Student"};
    InMemoryRepository<Course> courseRepo_{"Course"};
    EntityService<Student> students_{studentRepo_};
    EntityService<Course> courses_{courseRepo_};

    shared_ptr<AuditLog<Student>> studentLog_;
    shared_ptr<AuditLog<Course>> courseLog_;
    shared_ptr<EventCounter<Student>> studentStats_;
    shared_ptr<EnrollmentService> enrollment_;

    TableExporter<Student> table_;
    TableExporter<Course> courseTable_;
    vector<unique_ptr<IExporter<Student>>> exporters_;
};

void UniversityApp::addStudent() {
    const string name = readLine("  Full name: ");
    const string email = readLine("  Email: ");
    cout << "  Faculty: 1) Computer Science  2) Mathematics  3) Physics  4) Economics\n";
    const Faculty faculty = facultyFromNumber(readNumber<int>("  Choose: "));
    const int year = readNumber<int>("  Year (1-4): ");
    const double gpa = readNumber<double>("  GPA (0-4): ");
    const auto student = students_.create(Student(name, email, faculty, year, gpa));
    cout << "  Saved as " << *student << "\n";
}

void UniversityApp::editStudent() {
    const int id = readNumber<int>("  Student #: ");
    cout << "  Editing " << *students_.get(id) << "\n";
    const int year = readNumber<int>("  New year (1-4): ");
    const double gpa = readNumber<double>("  New GPA (0-4): ");
    students_.update(id, [year, gpa](Student& s) {
        s.setYear(year);
        s.setGpa(gpa);
    });
    cout << "  Updated.\n";
}

void UniversityApp::removeStudent() {
    const int id = readNumber<int>("  Student #: ");
    students_.remove(id);
    cout << "  Removed (and dropped from all courses).\n";
}

void UniversityApp::addCourse() {
    const string title = readLine("  Title: ");
    const int credits = readNumber<int>("  Credits (1-10): ");
    const int capacity = readNumber<int>("  Capacity: ");
    const auto course = courses_.create(Course(title, credits, capacity));
    cout << "  Saved as " << *course << "\n";
}

void UniversityApp::enroll() {
    const int studentId = readNumber<int>("  Student #: ");
    const int courseId = readNumber<int>("  Course #: ");
    enrollment_->enroll(studentId, courseId);
    cout << "  Enrolled.\n";
}

void UniversityApp::drop() {
    const int studentId = readNumber<int>("  Student #: ");
    const int courseId = readNumber<int>("  Course #: ");
    enrollment_->drop(studentId, courseId);
    cout << "  Dropped.\n";
}

void UniversityApp::showStudentCourses() const {
    const int id = readNumber<int>("  Student #: ");
    cout << "  " << *students_.get(id) << " takes:\n";
    courseTable_.write(enrollment_->coursesOf(id), cout);
    cout << "  Total credits: " << enrollment_->totalCredits(id) << "/"
              << EnrollmentService::kMaxCreditsPerStudent << "\n";
}

void UniversityApp::search() const {
    cout << "  Search by: 1) part of name  2) faculty  3) minimum GPA\n";
    const int kind = readNumber<int>("  Choose: ");
    vector<shared_ptr<const Student>> found;

    if (kind == 1) {
        const string part = toLower(readLine("  Text: "));
        found = students_.find([&part](const Student& s) {
            return toLower(s.getName()).find(part) != string::npos;
        });
    } else if (kind == 2) {
        const Faculty faculty = facultyFromNumber(readNumber<int>("  Faculty (1-4): "));
        found = students_.find([faculty](const Student& s) { return s.getFaculty() == faculty; });
    } else if (kind == 3) {
        const double minGpa = readNumber<double>("  Minimum GPA: ");
        found = students_.find([minGpa](const Student& s) { return s.getGpa() >= minGpa; });
    } else {
        cout << "  No such option.\n";
        return;
    }
    cout << "  Found " << found.size() << ":\n";
    table_.write(found, cout);
}

void UniversityApp::topStudents() const {
    const auto list = students_.sorted([](const Student& a, const Student& b) {
        return a.getGpa() > b.getGpa();
    });
    table_.write(list, cout);
}

void UniversityApp::exportStudents() const {
    for (size_t i = 0; i < exporters_.size(); ++i) {
        cout << "  " << i + 1 << ") " << exporters_[i]->formatName() << "\n";
    }
    const int choice = readNumber<int>("  Format: ");
    if (choice < 1 || choice > static_cast<int>(exporters_.size())) {
        cout << "  No such format.\n";
        return;
    }
    const auto& exporter = *exporters_[choice - 1];
    exporter.write(students_.all(), cout);

    const string fileName = "students." + exporter.fileExtension();
    ofstream file(fileName);
    if (!file) {
        throw FrameworkException("cannot open " + fileName + " for writing");
    }
    exporter.write(students_.all(), file);
    cout << "  Also saved to " << fileName << "\n";
}

void UniversityApp::showLog() const {
    cout << "  Students: created " << studentStats_->count(EntityEvent::Created)
              << ", updated " << studentStats_->count(EntityEvent::Updated)
              << ", removed " << studentStats_->count(EntityEvent::Removed) << "\n";
    cout << "  Student log:\n";
    for (const auto& line : studentLog_->entries()) {
        cout << "    " << line << "\n";
    }
    cout << "  Course log:\n";
    for (const auto& line : courseLog_->entries()) {
        cout << "    " << line << "\n";
    }
}

void UniversityApp::run() {
    bool running = true;
    while (running) {
        cout << "\n------------- UNIVERSITY -------------\n"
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
                default: cout << "  No such option.\n";
            }
        } catch (const ValidationException& e) {
            cout << "  " << e.what() << "\n";
        } catch (const EntityNotFoundException& e) {
            cout << "  Not found: " << e.what() << "\n";
        } catch (const FrameworkException& e) {
            cout << "  Error: " << e.what() << "\n";
        } catch (const InputClosed&) {
            running = false;
        }
    }
}

void step(const string& title) { cout << "\n=== " << title << " ===\n"; }

template <typename Action>
void tryAction(Action action) {
    try {
        action();
        cout << "  Success.\n";
    } catch (const FrameworkException& e) {
        cout << "  Error: " << e.what() << "\n";
    }
}

void UniversityApp::runDemo() {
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
    cout << "  Before: GPA of student #2 = " << demo.students_.get(2)->getGpa() << "\n";
    tryAction([&] { demo.students_.update(2, [](Student& s) { s.setGpa(7.5); }); });
    cout << "  After:  GPA of student #2 = " << demo.students_.get(2)->getGpa() << "\n";
    tryAction([&] { demo.students_.update(2, [](Student& s) { s.setGpa(3.5); }); });

    step("5. Removing a student also removes them from courses (observer)");
    tryAction([&] { demo.students_.remove(1); });
    demo.listCourses();

    step("6. Search with lambdas and sorting");
    auto cs = demo.students_.find([](const Student& s) {
        return s.getFaculty() == Faculty::ComputerScience;
    });
    cout << "  Computer Science students: " << cs.size() << "\n";
    demo.topStudents();

    step("7. Same data, different exporters (polymorphism)");
    for (const auto& exporter : demo.exporters_) {
        cout << "  [" << exporter->formatName() << "]\n";
        exporter->write(demo.students_.all(), cout);
    }

    step("8. Statistics");
    demo.showLog();

    step("9. End of demo: the demo application is destroyed");
}

int main() {
    UniversityApp app(false);
    app.seedSampleData();
    app.run();
    cout << "Goodbye!\n";
    return 0;
}
