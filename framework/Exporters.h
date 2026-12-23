#pragma once

#include <algorithm>
#include <iomanip>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "Entity.h"

namespace fw {

using namespace std;

template <typename T>
class IExporter {
public:
    virtual ~IExporter() = default;
    virtual string formatName() const = 0;
    virtual string fileExtension() const = 0;
    virtual void write(const vector<shared_ptr<const T>>& items, ostream& out) const = 0;
};

template <typename T>
class TableExporter : public IExporter<T> {
public:
    string formatName() const override { return "Table"; }
    string fileExtension() const override { return "txt"; }

    void write(const vector<shared_ptr<const T>>& items, ostream& out) const override {
        if (items.empty()) {
            out << "  (no records)\n";
            return;
        }

        vector<vector<Field>> rows;
        for (const auto& item : items) {
            rows.push_back(item->fields());
        }

        const auto& header = rows.front();
        vector<size_t> widths;
        for (const auto& field : header) {
            widths.push_back(field.first.size());
        }
        for (const auto& row : rows) {
            for (size_t i = 0; i < row.size() && i < widths.size(); ++i) {
                widths[i] = max(widths[i], row[i].second.size());
            }
        }

        out << "  ";
        for (size_t i = 0; i < header.size(); ++i) {
            out << left << setw(static_cast<int>(widths[i]) + 2) << header[i].first;
        }
        out << "\n  ";
        for (size_t width : widths) {
            out << string(width, '-') << "  ";
        }
        out << "\n";
        for (const auto& row : rows) {
            out << "  ";
            for (size_t i = 0; i < row.size() && i < widths.size(); ++i) {
                out << left << setw(static_cast<int>(widths[i]) + 2) << row[i].second;
            }
            out << "\n";
        }
        out << right;
    }
};

template <typename T>
class CsvExporter : public IExporter<T> {
public:
    string formatName() const override { return "CSV"; }
    string fileExtension() const override { return "csv"; }

    void write(const vector<shared_ptr<const T>>& items, ostream& out) const override {
        if (items.empty()) {
            return;
        }
        writeRow(items.front()->fields(), out, true);
        for (const auto& item : items) {
            writeRow(item->fields(), out, false);
        }
    }

private:
    static string escape(const string& text) {
        if (text.find_first_of(",\"\n") == string::npos) {
            return text;
        }
        string result = "\"";
        for (char c : text) {
            if (c == '"') {
                result += '"';  // a quote is written twice inside quotes
            }
            result += c;
        }
        return result + "\"";
    }

    static void writeRow(const vector<Field>& fields, ostream& out, bool header) {
        for (size_t i = 0; i < fields.size(); ++i) {
            if (i > 0) {
                out << ",";
            }
            out << escape(header ? fields[i].first : fields[i].second);
        }
        out << "\n";
    }
};

}
