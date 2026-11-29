#pragma once

#include <algorithm>
#include <iomanip>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "Entity.h"

namespace fw {

// ---------------------------------------------------------------------------
// Exporter interface: writes a list of entities in some format.
// Every exporter can be used where IExporter is expected (Liskov Substitution).
// ---------------------------------------------------------------------------
template <typename T>
class IExporter {
public:
    virtual ~IExporter() = default;
    virtual std::string formatName() const = 0;
    virtual std::string fileExtension() const = 0;
    virtual void write(const std::vector<std::shared_ptr<T>>& items, std::ostream& out) const = 0;
};

// A text table with aligned columns.
template <typename T>
class TableExporter : public IExporter<T> {
public:
    std::string formatName() const override { return "Table"; }
    std::string fileExtension() const override { return "txt"; }

    void write(const std::vector<std::shared_ptr<T>>& items, std::ostream& out) const override {
        if (items.empty()) {
            out << "  (no records)\n";
            return;
        }

        std::vector<std::vector<Field>> rows;
        for (const auto& item : items) {
            rows.push_back(item->fields());
        }

        // Width of each column = the longest text in it.
        const auto& header = rows.front();
        std::vector<std::size_t> widths;
        for (const auto& field : header) {
            widths.push_back(field.first.size());
        }
        for (const auto& row : rows) {
            for (std::size_t i = 0; i < row.size() && i < widths.size(); ++i) {
                widths[i] = std::max(widths[i], row[i].second.size());
            }
        }

        out << "  ";
        for (std::size_t i = 0; i < header.size(); ++i) {
            out << std::left << std::setw(static_cast<int>(widths[i]) + 2) << header[i].first;
        }
        out << "\n  ";
        for (std::size_t width : widths) {
            out << std::string(width, '-') << "  ";
        }
        out << "\n";
        for (const auto& row : rows) {
            out << "  ";
            for (std::size_t i = 0; i < row.size() && i < widths.size(); ++i) {
                out << std::left << std::setw(static_cast<int>(widths[i]) + 2) << row[i].second;
            }
            out << "\n";
        }
        out << std::right;
    }
};

// CSV that can be opened in Excel.
template <typename T>
class CsvExporter : public IExporter<T> {
public:
    std::string formatName() const override { return "CSV"; }
    std::string fileExtension() const override { return "csv"; }

    void write(const std::vector<std::shared_ptr<T>>& items, std::ostream& out) const override {
        if (items.empty()) {
            return;
        }
        writeRow(items.front()->fields(), out, true);
        for (const auto& item : items) {
            writeRow(item->fields(), out, false);
        }
    }

private:
    static std::string escape(const std::string& text) {
        if (text.find_first_of(",\"\n") == std::string::npos) {
            return text;
        }
        std::string result = "\"";
        for (char c : text) {
            if (c == '"') {
                result += '"';  // a quote is written twice inside quotes
            }
            result += c;
        }
        return result + "\"";
    }

    static void writeRow(const std::vector<Field>& fields, std::ostream& out, bool header) {
        for (std::size_t i = 0; i < fields.size(); ++i) {
            if (i > 0) {
                out << ",";
            }
            out << escape(header ? fields[i].first : fields[i].second);
        }
        out << "\n";
    }
};

}  // namespace fw
